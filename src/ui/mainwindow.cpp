// MainWindow implementation: assembles the central background, board, clock, menus, and toolbars.
#include "mainwindow.h"
#include "./ui_mainwindow.h"

#include "../menus/menu_book.h"
#include "../menus/menu_connection.h"
#include "../menus/menu_file.h"
#include "../menus/menu_help.h"
#include "../menus/menu_language.h"
#include "../menus/menu_move.h"
#include "../menus/menu_position.h"
#include "../menus/menu_settings.h"
#include "../menus/menu_view.h"
#include "../widgets/CustomToolBar.h"
#include "../widgets/clockwidget.h"

#include <QDebug>
#include <QToolButton>
#include <QVBoxLayout>

MainWindow::MainWindow(QWidget* parent) : QMainWindow(parent), ui(new Ui::MainWindow)
{
    ui->setupUi(this);
    setWindowTitle("  The Invincible Southern Soaring Eagle  ");

    background = new BackgroundWidget(this);
    setCentralWidget(background);

    chessBoard = new ChessBoardWidget(background);
    chessBoard->setSizePolicy(QSizePolicy::Preferred, QSizePolicy::Preferred);

    QVBoxLayout* layout = new QVBoxLayout(background);
    layout->setContentsMargins(0, 0, 0, 0);
    layout->addWidget(chessBoard, 0, Qt::AlignTop | Qt::AlignLeft);

    // Use Fixed size policy + trailing stretch so the clock stays compact under any board size.
    clockWidget = new ClockWidget(background);
    clockWidget->setSizePolicy(QSizePolicy::Fixed, QSizePolicy::Fixed);
    layout->addWidget(clockWidget, 0, Qt::AlignTop | Qt::AlignLeft);
    // Put unused vertical space below the board and clock.
    layout->addStretch(1);

    // Initialize domain-specific menu controllers.
    menuFile = new MenuFile(this, chessBoard);
    menuFile->fileMenus();
    connect(menuFile, &MenuFile::newGameStarted, this, &MainWindow::playBeginSound);

    menuPosition = new MenuPosition(this, chessBoard);
    menuPosition->positionMenus();

    menuMove = new MenuMove(this, chessBoard);
    menuMove->moveMenus();

    menuEngine = new MenuEngine(chessBoard);
    menuEngine->engineMenus(this);

    MenuBook* bookMenu = new MenuBook(this);
    bookMenu->bookMenus(this);

    MenuConnection* connMenu = new MenuConnection(this);
    connMenu->connectionMenus(this);

    menuSettings = new MenuSettings(chessBoard, background, clockWidget);
    menuSettings->settingsMenus(this, chessBoard, background);
    menuSettings->setupClockGeometry();

    connect(chessBoard, &ChessBoardWidget::boardChanged, chessBoard,
            &ChessBoardWidget::onBoardChanged);

    connect(
        background, &BackgroundWidget::backgroundToggled, chessBoard, [](bool visible)
        { qDebug() << "[MainWindow] Background visibility:" << (visible ? "visible" : "hidden"); });

    connect(chessBoard, &ChessBoardWidget::pieceSetChanged, chessBoard,
            &ChessBoardWidget::loadPieceSet);

    // Forward all sound requests (pick, move, eat, check, end, engine, undo) to MenuSettings.
    connect(chessBoard, &ChessBoardWidget::soundRequested, menuSettings, &MenuSettings::playSound);

    MenuView* menuView = new MenuView(this, chessBoard);
    menuView->viewMenus(this);
    connect(bookMenu, &MenuBook::bookEnabledChanged, menuView, &MenuView::setBookEnabled);

    menuHelp = new MenuHelp(this);
    menuHelp->helpMenus();

    menuLanguage = new LanguageMenu(this);
    menuLanguage->languageMenus(this);

    // Separate toolbar rows with thin horizontal rules and keep icon dividers compact.
    setStyleSheet(R"(
        QToolBar {
            background-color: #eeeeee;
            border: none;
            border-top: 1px solid #8a8a8a;
            border-bottom: 1px solid #8a8a8a;
            spacing: 2px;
            padding: 0px 2px;
        }
        QToolBar::separator:horizontal {
            width: 3px;
            margin: 0px 3px;
            background: #999999;
        }
        QToolBar::separator:vertical {
            height: 1px;
            margin: 3px 5px;
            background: #b8b8b8;
        }
        QToolBar QToolButton {
            border: 1px solid transparent;
            padding: 2px;
        }
        QToolBar QToolButton:hover {
            border-color: #a8bfd5;
            background: #dcebf8;
        }
        QToolBar QToolButton:checked {
            border-color: #90b4d4;
            background: #d4e7f7;
        }
    )");

    // Toolbars
    CustomToolBar* mainToolBar =
        new CustomToolBar(this, chessBoard, menuPosition, menuMove, menuEngine);
    addToolBar(Qt::TopToolBarArea, mainToolBar);

    addToolBarBreak(Qt::TopToolBarArea);
    auto* connectionToolBar = new QToolBar(tr("Connection"), this);
    connectionToolBar->setObjectName("connectionToolBar");
    connMenu->populateToolBar(connectionToolBar);
    QTimer::singleShot(
        0, connectionToolBar,
        [connectionToolBar]()
        {
            for (QAction* action : connectionToolBar->actions())
            {
                if (QWidget* widget = connectionToolBar->widgetForAction(action))
                {
                    if (auto* button = qobject_cast<QToolButton*>(widget))
                        button->setStyleSheet(QStringLiteral(
                            "QToolButton { background:#f1f8fb; border:1px solid #d5e1e8; "
                            "border-radius:4px; margin:2px; }"
                            "QToolButton:hover { background:#ffffff; border-color:#9aa8b8; }"
                            "QToolButton:pressed { background:#e7edf4; }"));
                }
            }
        });
    addToolBar(Qt::TopToolBarArea, connectionToolBar);

    menuView->bindToolBar(mainToolBar, connectionToolBar);

    playBeginSound();
}

MainWindow::~MainWindow()
{
    delete ui;
}

void MainWindow::resizeEvent(QResizeEvent* event)
{
    QMainWindow::resizeEvent(event);

    if (menuSettings)
    {
        menuSettings->setupClockGeometry();
    }
}

void MainWindow::playBeginSound()
{
    if (menuSettings)
    {
        menuSettings->playSound("begin");
    }
}

void MainWindow::openAssociatedFile(const QString& fileName)
{
    if (menuFile)
        menuFile->openFile(fileName);
}

void MainWindow::loadLanguage(const QString& langCode)
{
    if (menuLanguage)
    {
        menuLanguage->loadLanguage(langCode);
    }
}
