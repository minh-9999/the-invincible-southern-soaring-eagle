// MenuSettings implementation: manages preferences, clock visibility, and preloaded sound effects.
#include "menu_settings.h"
#include "../chess/BackgroundWidget.h"
#include "../chess/ChessBoardWidget.h"
#include "menu_utils.h"

#include <QDir>
#include <QFileDialog>
#include <QInputDialog>
#include <QMenuBar>

#include <QCoreApplication>
#include <QDebug>
#include <QMessageBox>
#include <QSettings>
#include <QTimer>

MenuSettings::MenuSettings(ChessBoardWidget* chessBoard, BackgroundWidget* backgroundWidget,
                           ClockWidget* clock)
    : QObject(), m_chessBoard(chessBoard), m_backgroundWidget(backgroundWidget)
{
    QSettings settings("XiangqiApp", "Preferences");
    enableSound = settings.value("settings/enableSound", true).toBool();
    showClock = settings.value("settings/showClock", false).toBool();
    winTop = settings.value("settings/winTop", false).toBool();

    if (clock)
    {
        clockWidget = clock;
        clockWidget->setVisible(showClock);
    }
    else
    {
        QMessageBox::warning(nullptr, tr("Warning"),
                             tr("Warning: ClockWidget is null in MenuSettings!"));
    }

    if (m_backgroundWidget && m_backgroundWidget->showClockAction)
    {
        m_backgroundWidget->showClockAction->setChecked(showClock);
        connect(m_backgroundWidget, &BackgroundWidget::showClockToggled, this,
                &MenuSettings::setShowClock);
    }

    if (enableSound)
    {
        loadSounds();
    }
}

void MenuSettings::settingsMenus(QMainWindow* window, ChessBoardWidget* boardWidget,
                                 BackgroundWidget* backgroundWidget)
{
    QMenu* menuSettings = new QMenu("Settings", window);

    // Reuse toggle actions from boardWidget (arrows, coordinates)
    menuSettings->addAction(boardWidget->toggleArrowAct);
    menuSettings->addAction(boardWidget->toggleCoordinateAct);

    QAction* toggleSoundAct = menuSettings->addAction(tr("Enable Sound"));
    toggleSoundAct->setCheckable(true);
    toggleSoundAct->setChecked(enableSound);

    QAction* toggleClockAct = menuSettings->addAction(tr("Show Clock"));
    toggleClockAct->setCheckable(true);
    toggleClockAct->setChecked(showClock);

    QAction* toggleWinTopAct = menuSettings->addAction(tr("Window Topmost"));
    toggleWinTopAct->setCheckable(true);
    toggleWinTopAct->setChecked(winTop);

    // menuSettings->addSeparator();
    MenuUtils::addFullWidthSeparator(menuSettings, 2);

    // Reuse piece size submenu from boardWidget
    menuSettings->addMenu(boardWidget->pieceSizeMenu);

    // menuSettings->addSeparator();
    MenuUtils::addFullWidthSeparator(menuSettings, 2);

    // Reuse background toggle, change, and mode submenu from BackgroundWidget
    menuSettings->addAction(backgroundWidget->toggleBackgroundAction);
    menuSettings->addAction(backgroundWidget->changeBackgroundAction);
    if (backgroundWidget->backgroundModeMenu)
    {
        menuSettings->addMenu(backgroundWidget->backgroundModeMenu);
    }

    // Reuse custom theme menu from ChessBoardWidget
    menuSettings->addMenu(boardWidget->customThemeMenu);

    boardWidget->PieceSetMenu();
    menuSettings->addMenu(boardWidget->m_pieceSetMenu);

    QAction* otherSettings =
        menuSettings->addAction(QIcon(":/icons/other_settings_icon.png"), tr("Other Settings"));
    otherSettings->setShortcut(QKeySequence("Ctrl+R"));

    window->menuBar()->addMenu(menuSettings);

    connect(toggleSoundAct, &QAction::toggled, this, &MenuSettings::setEnableSound);
    connect(toggleClockAct, &QAction::toggled, this, &MenuSettings::setShowClock);
    if (backgroundWidget->showClockAction)
    {
        connect(backgroundWidget, &BackgroundWidget::showClockToggled, toggleClockAct,
                [toggleClockAct](bool checked)
                {
                    if (toggleClockAct->isChecked() != checked)
                    {
                        toggleClockAct->setChecked(checked);
                    }
                });
    }
    connect(toggleWinTopAct, &QAction::toggled, this, &MenuSettings::setWindowTopmost);
    connect(otherSettings, &QAction::triggered, this, &MenuSettings::showOtherSettings);
}

void MenuSettings::setupClockGeometry()
{
    if (!clockWidget)
        return;

    // ClockWidget is managed by MainWindow's QVBoxLayout with fixed compact size
    // so it never stretches to fill remaining space when board size changes.
    clockWidget->setFixedSize(clockWidget->sizeHint());
}

void MenuSettings::loadSounds()
{
    qDeleteAll(soundEffects);
    soundEffects.clear();
    qDeleteAll(mediaPlayers);
    mediaPlayers.clear();

    const QString soundDirPath = QCoreApplication::applicationDirPath() + "/sound";
    const QDir soundDir(soundDirPath);

    // Load from local sound/ directory first (allows user customization),
    // falling back to embedded Qt resources (qrc:/sound/*.wav).
    const QStringList knownSounds = {"begin", "pick", "move",   "eat",
                                     "check", "end",  "engine", "undo"};

    QMap<QString, QUrl> sources;
    for (const QString& name : knownSounds)
    {
        const QString fileName = name + ".wav";
        const QString localPath = soundDir.filePath(fileName);
        if (QFile::exists(localPath))
        {
            sources[name] = QUrl::fromLocalFile(localPath);
        }
        else
        {
            sources[name] = QUrl(QStringLiteral("qrc:/sound/") + fileName);
        }
    }

    // Also include any extra .wav files dropped into the local sound/ folder
    if (soundDir.exists())
    {
        const QStringList extraFiles = soundDir.entryList(QStringList() << "*.wav", QDir::Files);
        for (const QString& fileName : extraFiles)
        {
            const QString name = fileName.section('.', 0, 0);
            if (!sources.contains(name))
            {
                sources[name] = QUrl::fromLocalFile(soundDir.filePath(fileName));
            }
        }
    }

    for (auto it = sources.cbegin(); it != sources.cend(); ++it)
    {
        const QString& soundName = it.key();
        const QUrl& url = it.value();

        QSoundEffect* effect = new QSoundEffect(this);
        effect->setSource(url);
        effect->setVolume(0.9f);

        if (effect->status() == QSoundEffect::Error)
        {
            qWarning() << "[Sound] QSoundEffect cannot decode" << soundName
                       << ", fallback to QMediaPlayer";
            delete effect;

            QMediaPlayer* mPlayer = new QMediaPlayer(this);
            mPlayer->setSource(url);
            mediaPlayers[soundName] = mPlayer;
        }
        else
        {
            soundEffects[soundName] = effect;
            qDebug() << "[Sound] Loaded:" << soundName << "from" << url;
        }
    }
}

void MenuSettings::setEnableSound(bool enabled)
{
    enableSound = enabled;
    QSettings("XiangqiApp", "Preferences").setValue("settings/enableSound", enabled);

    if (!enabled)
    {
        qDeleteAll(soundEffects);
        soundEffects.clear();
        qDeleteAll(mediaPlayers);
        mediaPlayers.clear();
        return;
    }

    loadSounds();
    playSound("begin");
}

void MenuSettings::playSound(const QString& soundName)
{
    if (!enableSound)
        return;

    if (soundEffects.contains(soundName))
    {
        QSoundEffect* effect = soundEffects[soundName];
        if (effect->isPlaying())
        {
            effect->stop();
        }
        effect->play();
        qDebug() << "[Sound] Played (QSoundEffect):" << soundName;
    }
    else if (mediaPlayers.contains(soundName))
    {
        QMediaPlayer* player = mediaPlayers[soundName];
        player->setPosition(0);
        player->play();
        qDebug() << "[Sound] Played (QMediaPlayer):" << soundName;
    }
    else
    {
        qWarning() << "[Sound] Not found:" << soundName;
    }
}

void MenuSettings::setShowClock(bool enabled)
{
    showClock = enabled;
    QSettings("XiangqiApp", "Preferences").setValue("settings/showClock", enabled);
    qDebug() << "[Settings] Clock" << (enabled ? "shown" : "hidden");

    if (clockWidget)
    {
        enabled ? clockWidget->show() : clockWidget->hide();
    }
    if (m_backgroundWidget && m_backgroundWidget->showClockAction &&
        m_backgroundWidget->showClockAction->isChecked() != enabled)
    {
        m_backgroundWidget->showClockAction->setChecked(enabled);
    }
}

void MenuSettings::setWindowTopmost(bool enabled)
{
    winTop = enabled;
    QSettings("XiangqiApp", "Preferences").setValue("settings/winTop", enabled);
    QMessageBox::information(nullptr, tr("Window Topmost"),
                             tr("Window topmost %1").arg(enabled ? tr("enabled") : tr("disabled")));

    auto mainWindow = qobject_cast<QMainWindow*>(parent());
    if (!mainWindow)
        return;

    Qt::WindowFlags flags = mainWindow->windowFlags();
    if (enabled)
        flags |= Qt::WindowStaysOnTopHint;
    else
        flags &= ~Qt::WindowStaysOnTopHint;

    mainWindow->setWindowFlags(flags);
    mainWindow->show(); // Call back required to apply
}

void MenuSettings::showOtherSettings()
{
    qDebug() << "[Settings] Showing other settings dialog...";
    // TODO: Open the advanced settings dialog, if available.
}

void MenuSettings::onLoadCustomBoard()
{
    if (!m_chessBoard)
        return;

    QString dir = QCoreApplication::applicationDirPath();
    QString fileName =
        QFileDialog::getOpenFileName(nullptr, tr("Select Custom Board Image"), dir,
                                     tr("Images (*.png *.jpg *.jpeg *.bmp);;All Files (*)"));

    if (!fileName.isEmpty())
    {
        m_chessBoard->loadCustomBoard(fileName);
    }
}

void MenuSettings::onLoadCustomPieces()
{
    if (!m_chessBoard)
        return;

    QString dir = QCoreApplication::applicationDirPath();
    QString folderPath = QFileDialog::getExistingDirectory(
        nullptr, tr("Select Custom Pieces Directory"), dir,
        QFileDialog::ShowDirsOnly | QFileDialog::DontResolveSymlinks);

    if (!folderPath.isEmpty())
    {
        m_chessBoard->loadCustomPieces(folderPath);
    }
}

void MenuSettings::onResetCustomTheme()
{
    if (!m_chessBoard)
        return;
    m_chessBoard->resetCustomTheme();
}
