// BackgroundWidget implementation: renders background images (Normal/Stretch/Tile) and persists
// settings.
#include "BackgroundWidget.h"
#include <QCoreApplication>
#include <QDebug>
#include <QDir>
#include <QFileInfo>
#include <QMenu>
#include <QPainter>
#include <QSettings>

BackgroundWidget::BackgroundWidget(QWidget* parent) : QWidget(parent)
{
    baseImagePath = QCoreApplication::applicationDirPath() + "/img";

    // Prefer a local bg5.jpg next to the executable; fall back to the embedded resource.
    QString bgFolder = baseImagePath + "/bg/";
    QString defaultBgPath = bgFolder + "bg5.jpg";
    if (!QFileInfo::exists(defaultBgPath))
    {
        defaultBgPath = ":/img/bg/bg5.jpg";
    }

    // Populate the cycle list before loadSettings() so saved paths can resolve their index.
    initBackgroundImages(bgFolder);

    setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Expanding);

    // Create checkable action to toggle the clock widget from the background context menu.
    showClockAction = new QAction(tr("Show Clock"), this);
    showClockAction->setCheckable(true);
    connect(showClockAction, &QAction::toggled, this, &BackgroundWidget::showClockToggled);

    changeBackgroundAction =
        new QAction(QIcon(":/icons/change_background_icon.png"), tr("Change Background"), this);
    connect(changeBackgroundAction, &QAction::triggered, this, &BackgroundWidget::changeBackground);

    toggleBackgroundAction = new QAction(tr("Show Background"), this);
    toggleBackgroundAction->setCheckable(true);
    connect(toggleBackgroundAction, &QAction::triggered, this, &BackgroundWidget::toggleBackground);

    // Build mutually exclusive Background Mode submenu (Normal / Stretch / Tile).
    backgroundModeMenu = new QMenu(tr("Background Mode"), this);
    backgroundModeGroup = new QActionGroup(this);
    backgroundModeGroup->setExclusive(true);

    modeNormalAction = backgroundModeMenu->addAction(tr("Normal"));
    modeNormalAction->setCheckable(true);
    modeStretchAction = backgroundModeMenu->addAction(tr("Stretch"));
    modeStretchAction->setCheckable(true);
    modeTileAction = backgroundModeMenu->addAction(tr("Tile"));
    modeTileAction->setCheckable(true);

    backgroundModeGroup->addAction(modeNormalAction);
    backgroundModeGroup->addAction(modeStretchAction);
    backgroundModeGroup->addAction(modeTileAction);

    connect(modeNormalAction, &QAction::triggered, this,
            [this]() { setBackgroundMode(BackgroundMode::Normal); });
    connect(modeStretchAction, &QAction::triggered, this,
            [this]() { setBackgroundMode(BackgroundMode::Stretch); });
    connect(modeTileAction, &QAction::triggered, this,
            [this]() { setBackgroundMode(BackgroundMode::Tile); });

    // Load saved background settings (image, visibility, mode)
    loadSettings();

    if (backgroundImage.isNull())
    {
        currentBackgroundPath = defaultBgPath;
        backgroundImage = QPixmap(defaultBgPath);
        if (backgroundImage.isNull())
        {
            qWarning() << "Failed to load background image at" << defaultBgPath;
        }
    }

    setContextMenuPolicy(Qt::CustomContextMenu);
    connect(this, &QWidget::customContextMenuRequested, this, &BackgroundWidget::showContextMenu);

    update();
}

void BackgroundWidget::showContextMenu(const QPoint& pos)
{
    QMenu contextMenu(tr("Background Menu"), this);

    contextMenu.addAction(showClockAction);

    toggleBackgroundAction->setChecked(isBackgroundVisible);
    contextMenu.addAction(toggleBackgroundAction);

    contextMenu.addAction(changeBackgroundAction);

    modeNormalAction->setChecked(backgroundMode == BackgroundMode::Normal);
    modeStretchAction->setChecked(backgroundMode == BackgroundMode::Stretch);
    modeTileAction->setChecked(backgroundMode == BackgroundMode::Tile);
    contextMenu.addMenu(backgroundModeMenu);

    // display menu
    contextMenu.exec(mapToGlobal(pos));
}

void BackgroundWidget::setBackgroundMode(BackgroundMode mode)
{
    backgroundMode = mode;
    if (modeNormalAction)
        modeNormalAction->setChecked(mode == BackgroundMode::Normal);
    if (modeStretchAction)
        modeStretchAction->setChecked(mode == BackgroundMode::Stretch);
    if (modeTileAction)
        modeTileAction->setChecked(mode == BackgroundMode::Tile);
    saveSettings();
    update();
    emit backgroundModeChanged(mode);
}

void BackgroundWidget::setBackgroundVisible(bool visible)
{
    isBackgroundVisible = visible;
    if (toggleBackgroundAction)
        toggleBackgroundAction->setChecked(visible);
    saveSettings();
    update();
    emit backgroundToggled(visible);
}

void BackgroundWidget::loadSettings()
{
    QSettings settings("XiangqiApp", "Preferences");

    // Restore visibility and clamp persisted mode index to valid enum range [0..2].
    isBackgroundVisible = settings.value("background/visible", true).toBool();
    int modeVal =
        settings.value("background/mode", static_cast<int>(BackgroundMode::Stretch)).toInt();
    if (modeVal < 0 || modeVal > 2)
    {
        modeVal = static_cast<int>(BackgroundMode::Stretch);
    }
    backgroundMode = static_cast<BackgroundMode>(modeVal);

    // Reload the previously selected background image and advance the cycle index past it.
    QString savedPath = settings.value("background/path").toString();
    if (!savedPath.isEmpty())
    {
        QPixmap pm(savedPath);
        if (!pm.isNull())
        {
            backgroundImage = pm;
            currentBackgroundPath = savedPath;
            int idx = backgroundImages.indexOf(savedPath);
            if (idx >= 0)
            {
                currentBackgroundIndex = (idx + 1) % backgroundImages.size();
            }
        }
    }

    // Sync menu checkmarks with restored state.
    if (toggleBackgroundAction)
        toggleBackgroundAction->setChecked(isBackgroundVisible);
    if (modeNormalAction)
        modeNormalAction->setChecked(backgroundMode == BackgroundMode::Normal);
    if (modeStretchAction)
        modeStretchAction->setChecked(backgroundMode == BackgroundMode::Stretch);
    if (modeTileAction)
        modeTileAction->setChecked(backgroundMode == BackgroundMode::Tile);
}

void BackgroundWidget::saveSettings() const
{
    QSettings settings("XiangqiApp", "Preferences");
    settings.setValue("background/visible", isBackgroundVisible);
    settings.setValue("background/mode", static_cast<int>(backgroundMode));
    if (!currentBackgroundPath.isEmpty())
    {
        settings.setValue("background/path", currentBackgroundPath);
    }
}

void BackgroundWidget::changeBackground()
{
    if (backgroundImages.isEmpty())
        return;

    QString imagePath = backgroundImages[currentBackgroundIndex];

    if (!backgroundImage.load(imagePath))
    {
        qWarning() << "Failed to load background image:" << imagePath;
    }
    else
    {
        currentBackgroundPath = imagePath;
        saveSettings();
    }

    update(); // Trigger repaint

    currentBackgroundIndex = (currentBackgroundIndex + 1) % backgroundImages.size();
}

void BackgroundWidget::paintEvent(QPaintEvent* event)
{
    Q_UNUSED(event);
    QPainter painter(this);

    if (!isBackgroundVisible || backgroundImage.isNull())
        return;

    switch (backgroundMode)
    {
    case BackgroundMode::Normal:
        // Draw at original pixel size anchored to top-left corner.
        painter.drawPixmap(0, 0, backgroundImage);
        break;

    case BackgroundMode::Stretch:
    {
        // Scale image to fill the entire widget bounds.
        QPixmap scaled =
            backgroundImage.scaled(size(), Qt::IgnoreAspectRatio, Qt::SmoothTransformation);
        painter.drawPixmap(0, 0, scaled);
        break;
    }

    case BackgroundMode::Tile:
        // Repeat the image seamlessly across the widget rectangle.
        painter.drawTiledPixmap(rect(), backgroundImage);
        break;
    }
}

void BackgroundWidget::initBackgroundImages(const QString& folderPath)
{
    QDir dir(folderPath);
    QStringList filters = {"*.png",  "*.jpg",  "*.jpeg", "*.bmp",  "*.gif",
                           "*.webp", "*.tiff", "*.svg",  "*.heic", "*.heif"};
    backgroundImages = dir.entryList(filters, QDir::Files);

    for (int i = 0; i < backgroundImages.size(); ++i)
        backgroundImages[i] = dir.filePath(backgroundImages[i]); // convert to full path

    // Fallback to embedded Qt resources if local img/bg folder is missing
    if (backgroundImages.isEmpty())
    {
        QDir resDir(":/img/bg");
        const QStringList resFiles = resDir.entryList(filters, QDir::Files);
        for (const QString& f : resFiles)
        {
            backgroundImages.append(resDir.filePath(f));
        }
    }

    currentBackgroundIndex = 0;
}

void BackgroundWidget::toggleBackground()
{
    setBackgroundVisible(!isBackgroundVisible);
}