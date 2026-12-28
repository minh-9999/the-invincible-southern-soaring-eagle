// MenuSettings implementation: manages preferences, clock visibility, and preloaded sound effects.
#include "menu_settings.h"
#include "../widgets/BackgroundWidget.h"
#include "../xiangqi/ChessBoardWidget.h"
#include "menu_utils.h"

#include <QDir>
#include <QFileDialog>
#include <QInputDialog>
#include <QMenuBar>

#include <QActionGroup>
#include <QApplication>
#include <QCoreApplication>
#include <QDebug>
#include <QDialog>
#include <QDialogButtonBox>
#include <QFormLayout>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QKeySequenceEdit>
#include <QLabel>
#include <QMessageBox>
#include <QProcess>
#include <QPushButton>
#include <QScrollArea>
#include <QSet>
#include <QSettings>
#include <QSplitter>
#include <QTableWidget>
#include <QTimer>
#include <QVBoxLayout>
#include <functional>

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

// Collect each menu action once, including actions shared with toolbars.
static QList<QAction*> shortcutActions(QMenuBar* bar)
{
    QList<QAction*> result;
    QSet<QAction*> seen;
    std::function<void(QAction*)> visit = [&](QAction* action)
    {
        if (!action || seen.contains(action))
            return;
        seen.insert(action);
        if (action->menu())
        {
            for (QAction* child : action->menu()->actions())
                visit(child);
        }
        else if (!action->shortcut().isEmpty() || action->property("shortcutId").isValid())
        {
            result.append(action);
        }
    };
    for (QAction* action : bar->actions())
        visit(action);
    return result;
}

static void restoreShortcuts(QMenuBar* bar)
{
    QSettings settings("XiangqiApp", "Preferences");
    for (QAction* action : shortcutActions(bar))
    {
        if (!action->property("shortcutId").isValid())
            action->setProperty("shortcutId",
                                action->shortcut().toString(QKeySequence::PortableText));
        const QString id = action->property("shortcutId").toString();
        action->setShortcut(QKeySequence::fromString(settings.value("hotkeys/" + id, id).toString(),
                                                     QKeySequence::PortableText));
    }
}

static void editShortcuts(QMainWindow* window)
{
    QDialog dialog(window);
    dialog.setWindowTitle(QObject::tr("HotKeys"));
    dialog.setWindowFlags(Qt::Dialog | Qt::WindowCloseButtonHint);
    dialog.resize(620, 420);

    auto* root = new QHBoxLayout(&dialog);
    root->setContentsMargins(20, 10, 20, 10);

    auto* splitter = new QSplitter(Qt::Horizontal, &dialog);
    splitter->setChildrenCollapsible(false);

    // Left: 3-column Action / HotKey / Global HotKey table with icons
    const auto actions = shortcutActions(window->menuBar());
    auto* table = new QTableWidget(actions.size(), 3, splitter);
    table->setHorizontalHeaderLabels(
        {QObject::tr("Action"), QObject::tr("HotKey"), QObject::tr("Global HotKey")});
    table->verticalHeader()->setVisible(false);
    table->setShowGrid(false);
    table->setSelectionBehavior(QAbstractItemView::SelectRows);
    table->setSelectionMode(QAbstractItemView::SingleSelection);
    table->setEditTriggers(QAbstractItemView::NoEditTriggers);
    table->setIconSize(QSize(18, 18));
    table->setStyleSheet(QStringLiteral("QTableWidget::item { padding-left: 8px; } "
                                        "QHeaderView::section { padding-left: 8px; }"));
    table->horizontalHeader()->setDefaultAlignment(Qt::AlignLeft | Qt::AlignVCenter);
    table->horizontalHeader()->setSectionResizeMode(0, QHeaderView::Interactive);
    table->horizontalHeader()->setSectionResizeMode(1, QHeaderView::Interactive);
    table->horizontalHeader()->setSectionResizeMode(2, QHeaderView::Interactive);
    table->setColumnWidth(0, 200);
    table->setColumnWidth(1, 110);
    table->setColumnWidth(2, 110);

    QSettings settings(QStringLiteral("XiangqiApp"), QStringLiteral("Preferences"));
    for (int i = 0; i < actions.size(); ++i)
    {
        QAction* action = actions[i];
        QString label = action->text();
        label.remove(QLatin1Char('&'));

        auto* actionItem = new QTableWidgetItem(label);
        if (!action->icon().isNull())
            actionItem->setIcon(action->icon());
        table->setItem(i, 0, actionItem);

        const QString keyText = action->shortcut().toString(QKeySequence::NativeText);
        table->setItem(i, 1, new QTableWidgetItem(keyText));

        const QString id = action->property("shortcutId").toString();
        const QString globalText = settings.value(QStringLiteral("globalHotkeys/") + id).toString();
        table->setItem(i, 2, new QTableWidgetItem(globalText));
        table->setRowHeight(i, 24);
    }
    splitter->addWidget(table);

    // Right: plain container so the green card wraps tightly to its contents
    // instead of stretching vertically with the table inside QSplitter.
    auto* rightContainer = new QWidget(splitter);
    rightContainer->setMinimumWidth(200);
    auto* rightContainerLayout = new QVBoxLayout(rightContainer);
    rightContainerLayout->setContentsMargins(16, 0, 0, 0);
    rightContainerLayout->setSpacing(0);

    auto* rightPanel = new QWidget(rightContainer);
    rightPanel->setObjectName(QStringLiteral("HotKeysRightCard"));
    rightPanel->setStyleSheet(
        QStringLiteral("QWidget#HotKeysRightCard { background-color: #fafdf4; "
                       "border: 1.5px solid #9ACD32; border-radius: 8px; }"));
    auto* rightLayout = new QVBoxLayout(rightPanel);
    rightLayout->setContentsMargins(18, 18, 18, 18);
    rightLayout->setSpacing(8);

    const QString primaryBtnStyle = QStringLiteral(
        "QPushButton { border: 2px solid #2196f3; border-radius: 5px; "
        "background-color: #eef6fd; padding: 4px 10px; font-weight: bold; color: #0d47a1; }"
        "QPushButton:hover { background-color: #d8ecfc; }"
        "QPushButton:pressed { background-color: #bddff9; }");
    const QString secondaryBtnStyle =
        QStringLiteral("QPushButton { border: 2px solid #20b2aa; border-radius: 5px; "
                       "background-color: #f4fbfa; padding: 4px 10px; color: #1f2933; }"
                       "QPushButton:hover { background-color: #dff4f1; }"
                       "QPushButton:pressed { background-color: #c8ebe6; }");

    auto* hotKeyLabel = new QLabel(QObject::tr("HotKey:"), rightPanel);
    auto* hotKeyEdit = new QKeySequenceEdit(rightPanel);
    auto* hotKeyBtnRow = new QHBoxLayout;
    hotKeyBtnRow->setSpacing(8);
    auto* applyHotKeyBtn = new QPushButton(QObject::tr("Apply"), rightPanel);
    auto* defaultHotKeyBtn = new QPushButton(QObject::tr("Default"), rightPanel);
    applyHotKeyBtn->setStyleSheet(primaryBtnStyle);
    defaultHotKeyBtn->setStyleSheet(secondaryBtnStyle);
    hotKeyBtnRow->addWidget(applyHotKeyBtn);
    hotKeyBtnRow->addWidget(defaultHotKeyBtn);

    auto* globalLabel = new QLabel(QObject::tr("Global HotKey:"), rightPanel);
    auto* globalEdit = new QKeySequenceEdit(rightPanel);
    auto* globalBtnRow = new QHBoxLayout;
    globalBtnRow->setSpacing(8);
    auto* applyGlobalBtn = new QPushButton(QObject::tr("Apply"), rightPanel);
    auto* defaultGlobalBtn = new QPushButton(QObject::tr("Default"), rightPanel);
    applyGlobalBtn->setStyleSheet(primaryBtnStyle);
    defaultGlobalBtn->setStyleSheet(secondaryBtnStyle);
    globalBtnRow->addWidget(applyGlobalBtn);
    globalBtnRow->addWidget(defaultGlobalBtn);

    auto* allDefaultBtn = new QPushButton(QObject::tr("All Default"), rightPanel);
    allDefaultBtn->setFixedWidth(108);
    allDefaultBtn->setStyleSheet(secondaryBtnStyle);

    for (QPushButton* btn :
         {applyHotKeyBtn, defaultHotKeyBtn, applyGlobalBtn, defaultGlobalBtn, allDefaultBtn})
    {
        btn->setMinimumHeight(32);
        btn->setCursor(Qt::PointingHandCursor);
    }

    rightLayout->addWidget(hotKeyLabel);
    rightLayout->addWidget(hotKeyEdit);
    rightLayout->addSpacing(6);
    rightLayout->addLayout(hotKeyBtnRow);
    rightLayout->addSpacing(18);
    rightLayout->addWidget(globalLabel);
    rightLayout->addWidget(globalEdit);
    rightLayout->addSpacing(6);
    rightLayout->addLayout(globalBtnRow);
    rightLayout->addSpacing(24);
    rightLayout->addWidget(allDefaultBtn, 0, Qt::AlignLeft);
    rightContainerLayout->addWidget(rightPanel, 0, Qt::AlignTop);
    rightContainerLayout->addStretch(1);
    splitter->addWidget(rightContainer);
    splitter->setStretchFactor(0, 1);
    splitter->setStretchFactor(1, 0);
    root->addWidget(splitter);

    const auto syncEditors = [table, &actions, hotKeyEdit, globalEdit]()
    {
        const int row = table->currentRow();
        if (row < 0 || row >= actions.size())
            return;
        hotKeyEdit->setKeySequence(actions[row]->shortcut());
        const QString gText = table->item(row, 2) ? table->item(row, 2)->text() : QString();
        globalEdit->setKeySequence(QKeySequence::fromString(gText, QKeySequence::NativeText));
    };
    QObject::connect(table, &QTableWidget::currentCellChanged, &dialog,
                     [syncEditors](int, int, int, int) { syncEditors(); });

    QObject::connect(
        applyHotKeyBtn, &QPushButton::clicked, &dialog,
        [&]()
        {
            const int row = table->currentRow();
            if (row < 0 || row >= actions.size())
                return;
            const QKeySequence seq = hotKeyEdit->keySequence();
            const QString portable = seq.toString(QKeySequence::PortableText);
            if (!portable.isEmpty())
            {
                for (int i = 0; i < actions.size(); ++i)
                {
                    if (i != row &&
                        actions[i]->shortcut().toString(QKeySequence::PortableText) == portable)
                    {
                        QMessageBox::warning(&dialog, QObject::tr("HotKeys"),
                                             QObject::tr("Duplicate shortcut: %1")
                                                 .arg(seq.toString(QKeySequence::NativeText)));
                        return;
                    }
                }
            }
            actions[row]->setShortcut(seq);
            table->item(row, 1)->setText(seq.toString(QKeySequence::NativeText));
            QSettings s(QStringLiteral("XiangqiApp"), QStringLiteral("Preferences"));
            s.setValue(QStringLiteral("hotkeys/") + actions[row]->property("shortcutId").toString(),
                       portable);
        });

    QObject::connect(defaultHotKeyBtn, &QPushButton::clicked, &dialog,
                     [&]()
                     {
                         const int row = table->currentRow();
                         if (row < 0 || row >= actions.size())
                             return;
                         const QString id = actions[row]->property("shortcutId").toString();
                         const QKeySequence defSeq =
                             QKeySequence::fromString(id, QKeySequence::PortableText);
                         actions[row]->setShortcut(defSeq);
                         hotKeyEdit->setKeySequence(defSeq);
                         table->item(row, 1)->setText(defSeq.toString(QKeySequence::NativeText));
                         QSettings s(QStringLiteral("XiangqiApp"), QStringLiteral("Preferences"));
                         s.setValue(QStringLiteral("hotkeys/") + id, id);
                     });

    QObject::connect(applyGlobalBtn, &QPushButton::clicked, &dialog,
                     [&]()
                     {
                         const int row = table->currentRow();
                         if (row < 0 || row >= actions.size())
                             return;
                         const QString text =
                             globalEdit->keySequence().toString(QKeySequence::NativeText);
                         table->item(row, 2)->setText(text);
                         QSettings s(QStringLiteral("XiangqiApp"), QStringLiteral("Preferences"));
                         s.setValue(QStringLiteral("globalHotkeys/") +
                                        actions[row]->property("shortcutId").toString(),
                                    text);
                     });

    QObject::connect(defaultGlobalBtn, &QPushButton::clicked, &dialog,
                     [&]()
                     {
                         const int row = table->currentRow();
                         if (row < 0 || row >= actions.size())
                             return;
                         globalEdit->clear();
                         table->item(row, 2)->setText(QString());
                         QSettings s(QStringLiteral("XiangqiApp"), QStringLiteral("Preferences"));
                         s.remove(QStringLiteral("globalHotkeys/") +
                                  actions[row]->property("shortcutId").toString());
                     });

    QObject::connect(allDefaultBtn, &QPushButton::clicked, &dialog,
                     [&]()
                     {
                         QSettings s(QStringLiteral("XiangqiApp"), QStringLiteral("Preferences"));
                         for (int i = 0; i < actions.size(); ++i)
                         {
                             const QString id = actions[i]->property("shortcutId").toString();
                             const QKeySequence defSeq =
                                 QKeySequence::fromString(id, QKeySequence::PortableText);
                             actions[i]->setShortcut(defSeq);
                             table->item(i, 1)->setText(defSeq.toString(QKeySequence::NativeText));
                             table->item(i, 2)->setText(QString());
                             s.setValue(QStringLiteral("hotkeys/") + id, id);
                             s.remove(QStringLiteral("globalHotkeys/") + id);
                         }
                         syncEditors();
                     });

    if (!actions.isEmpty())
    {
        table->selectRow(0);
        syncEditors();
    }

    dialog.exec();
}

void MenuSettings::settingsMenus(QMainWindow* window, ChessBoardWidget* boardWidget,
                                 BackgroundWidget* backgroundWidget)
{
    QMenu* menuSettings = new QMenu("Settings", window);
    menuSettings->setStyleSheet(QStringLiteral("QMenu::item { padding: 5px 32px 5px 8px; }"));

    // Reuse toggle actions from boardWidget (arrows, coordinates)
    menuSettings->addAction(boardWidget->toggleArrowAct);
    menuSettings->addAction(boardWidget->toggleCoordinateAct);

    QAction* toggleSoundAct = menuSettings->addAction(tr("Enable Sound"));
    toggleSoundAct->setCheckable(true);
    toggleSoundAct->setChecked(enableSound);

    QSettings preferences("XiangqiApp", "Preferences");
    QAction* speech = menuSettings->addAction(tr("Text Speech"));
    speech->setCheckable(true);
    speech->setChecked(preferences.value("settings/textSpeech", false).toBool());
    connect(speech, &QAction::toggled, this, [](bool enabled)
            { QSettings("XiangqiApp", "Preferences").setValue("settings/textSpeech", enabled); });
    connect(boardWidget, &ChessBoardWidget::moveAnnounced, this,
            [this, speech](const QString& text)
            {
                if (!speech->isChecked())
                    return;
#ifdef Q_OS_WIN
                // Pass text on stdin so move text is never interpreted as a command.
                auto* process = new QProcess(this);
                connect(process, &QProcess::started, process,
                        [process, text]()
                        {
                            process->write(text.toUtf8());
                            process->closeWriteChannel();
                        });
                connect(process, &QProcess::finished, process, &QObject::deleteLater);
                connect(process, &QProcess::errorOccurred, process,
                        [process](QProcess::ProcessError error)
                        {
                            if (error == QProcess::FailedToStart)
                                process->deleteLater();
                        });
                process->start("powershell.exe",
                               {"-NoProfile", "-NonInteractive", "-Command",
                                "[Console]::InputEncoding=[System.Text.Encoding]::UTF8; "
                                "Add-Type -AssemblyName System.Speech; "
                                "$s=New-Object System.Speech.Synthesis.SpeechSynthesizer; "
                                "$s.Speak([Console]::In.ReadToEnd()); $s.Dispose()"});
#endif
            });

    QAction* toggleClockAct = menuSettings->addAction(tr("Show Clock"));
    toggleClockAct->setCheckable(true);
    toggleClockAct->setChecked(showClock);

    QAction* toggleWinTopAct = menuSettings->addAction(tr("Window Topmost"));
    toggleWinTopAct->setCheckable(true);
    toggleWinTopAct->setChecked(winTop);

    MenuUtils::addFullWidthSeparator(menuSettings, 2);

    auto* shadow = menuSettings->addAction(tr("Piece Shadow"));
    shadow->setCheckable(true);
    shadow->setChecked(boardWidget->showPieceShadow);
    connect(shadow, &QAction::toggled, boardWidget, &ChessBoardWidget::setPieceShadow);
    auto* turnLight = boardWidget->actShowTurnLight;
    menuSettings->addAction(turnLight);
    menuSettings->addAction(boardWidget->actShowNumber);

    MenuUtils::addFullWidthSeparator(menuSettings, 2);
    auto* fontMenu = menuSettings->addMenu(tr("Font Size"));
    auto* fontGroup = new QActionGroup(fontMenu);
    const int currentOffset = preferences.value("settings/fontOffset", 0).toInt();
    const QStringList sizes = {tr("Small"), tr("Normal"), tr("Large"), tr("Extra Large")};
    const QList<int> offsets = {-2, 0, 2, 4};
    for (int i = 0; i < sizes.size(); ++i)
    {
        const int offset = offsets[i];
        auto* action = fontMenu->addAction(sizes[i]);
        action->setCheckable(true);
        fontGroup->addAction(action);
        action->setChecked(offset == currentOffset);
        connect(action, &QAction::triggered, this,
                [offset]()
                {
                    QSettings settings("XiangqiApp", "Preferences");
                    const int previous = settings.value("settings/fontOffset", 0).toInt();
                    QFont font = QApplication::font();
                    if (font.pointSize() > 0)
                        font.setPointSize(qMax(6, font.pointSize() + offset - previous));
                    else if (font.pixelSize() > 0)
                        font.setPixelSize(qMax(8, font.pixelSize() + offset - previous));
                    QApplication::setFont(font);
                    settings.setValue("settings/fontOffset", offset);
                });
    }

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
    boardWidget->PieceSetMenu();
    menuSettings->addMenu(boardWidget->customThemeMenu);

    menuSettings->addMenu(boardWidget->changeBoardMenu);

    auto* hotkeys = menuSettings->addAction(tr("HotKeys..."));
    connect(hotkeys, &QAction::triggered, window, [window]() { editShortcuts(window); });
    // Other menus may be created after Settings, so restore shortcuts once construction finishes.
    QTimer::singleShot(0, window, [window]() { restoreShortcuts(window->menuBar()); });

    QAction* otherSettings =
        menuSettings->addAction(QIcon(":/icons/other_settings.png"), tr("Other Settings ..."));
    otherSettings->setShortcut(QKeySequence("Ctrl+Alt+R"));

    // Default shortcuts for actions without an existing binding.
    boardWidget->toggleArrowAct->setShortcut(QKeySequence("Ctrl+Alt+A"));
    boardWidget->toggleCoordinateAct->setShortcut(QKeySequence("Ctrl+Alt+G"));
    toggleSoundAct->setShortcut(QKeySequence("Ctrl+Alt+S"));
    speech->setShortcut(QKeySequence("Ctrl+Alt+V"));
    toggleClockAct->setShortcut(QKeySequence("Ctrl+Alt+C"));
    toggleWinTopAct->setShortcut(QKeySequence("Ctrl+Alt+W"));
    shadow->setShortcut(QKeySequence("Ctrl+Alt+D"));
    turnLight->setShortcut(QKeySequence("Ctrl+Alt+L"));
    backgroundWidget->toggleBackgroundAction->setShortcut(QKeySequence("Ctrl+Alt+B"));
    backgroundWidget->changeBackgroundAction->setShortcut(QKeySequence("Ctrl+Alt+I"));
    hotkeys->setShortcut(QKeySequence("Ctrl+Alt+H"));

    backgroundWidget->setContextMenuActionGroups(
        {toggleSoundAct, speech, toggleWinTopAct, turnLight}, {});

    menuSettings->ensurePolished();
    menuSettings->setMinimumWidth(menuSettings->sizeHint().width() + 40);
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

    // Load sound effects from local sound/ directory next to the executable.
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
            // qDebug() << "[Sound] Loaded:" << soundName << "from" << url;
        }
    }
}

void MenuSettings::setEnableSound(bool enabled)
{
    enableSound = enabled;
    QSettings("XiangqiApp", "Preferences").setValue("settings/enableSound", enabled);

    // Release loaded sound objects when sound is disabled; reload them on re-enable.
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
        // qDebug() << "[Sound] Played (QSoundEffect):" << soundName;
    }
    else if (mediaPlayers.contains(soundName))
    {
        QMediaPlayer* player = mediaPlayers[soundName];
        player->setPosition(0);
        player->play();
        // qDebug() << "[Sound] Played (QMediaPlayer):" << soundName;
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
