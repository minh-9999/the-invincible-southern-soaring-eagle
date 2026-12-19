// MainWindow implementation: assembles the central background, board, clock, menus, and toolbars.
#include "mainwindow.h"
#include "./ui_mainwindow.h"

#include "../chess/CustomToolBar.h"
#include "../chess/CustomToolBar_2.h"
#include "../chess/clockwidget.h"
#include "../menus/menu_book.h"
#include "../menus/menu_connection.h"
#include "../menus/menu_file.h"
#include "../menus/menu_help.h"
#include "../menus/menu_language.h"
#include "../menus/menu_move.h"
#include "../menus/menu_position.h"
#include "../menus/menu_settings.h"
#include "../menus/menu_view.h"

#include <QDebug>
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

    MenuView* menuView = new MenuView(this);
    menuView->viewMenus(this);

    menuHelp = new MenuHelp(this);
    menuHelp->helpMenus();

    menuLanguage = new LanguageMenu(this);
    menuLanguage->languageMenus(this);

    setStyleSheet(R"(QToolBar { background-color: #f0f0f0; border-top: 1px solid gray;
                        border-bottom: 1px solid gray; padding: 4px;})");

    // Toolbars
    CustomToolBar* mainToolBar = new CustomToolBar(this, chessBoard, menuPosition, menuMove);
    addToolBar(Qt::TopToolBarArea, mainToolBar);

    addToolBarBreak(Qt::TopToolBarArea);

    CustomToolBar_2* connectionToolBar = new CustomToolBar_2(mainToolBar, this);
    addToolBar(Qt::TopToolBarArea, connectionToolBar);

    menuView->bindToolBars(mainToolBar, connectionToolBar);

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

void MainWindow::loadLanguage(const QString& langCode)
{
    if (menuLanguage)
    {
        menuLanguage->loadLanguage(langCode);
    }
}
