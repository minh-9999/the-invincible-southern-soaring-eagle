// MenuMove implementation: handles move navigation, auto-playback timer, and undo.
#include "menu_move.h"
#include "../chess/ChessBoardWidget.h"
#include "menu_utils.h"

#include <QAction>
#include <QIcon>
#include <QKeySequence>
#include <QMenu>
#include <QMenuBar>
#include <QToolBar>

MenuMove::MenuMove(QMainWindow* mainWindow, ChessBoardWidget* chessBoard)
    : QObject(mainWindow), m_mainWindow(mainWindow), m_chessBoard(chessBoard)
{
    // Initialize playback timer owned by this controller and advance one move per tick.
    m_playbackTimer = new QTimer(this);
    connect(m_playbackTimer, &QTimer::timeout, this, &MenuMove::stepForward);
}

void MenuMove::moveMenus()
{
    QMenu* menuMove = new QMenu(tr("Move"), m_mainWindow);

    QAction* actFirst = menuMove->addAction(QIcon(":/icons/first_icon.png"), tr("Go to First"));
    actFirst->setShortcut(QKeySequence("Ctrl+Up"));

    QAction* actLast = menuMove->addAction(QIcon(":/icons/last_icon.png"), tr("Go to Last"));
    actLast->setShortcut(QKeySequence("Ctrl+Down"));

    MenuUtils::addFullWidthSeparator(menuMove, 2);

    QAction* actPrev = menuMove->addAction(QIcon(":/icons/prev_icon.png"), tr("Step Back"));
    actPrev->setShortcut(QKeySequence("Ctrl+Left"));

    QAction* actNext = menuMove->addAction(QIcon(":/icons/next_icon.png"), tr("Step Forward"));
    actNext->setShortcut(QKeySequence("Ctrl+Right"));

    MenuUtils::addFullWidthSeparator(menuMove, 2);

    QAction* actTogglePlay = menuMove->addAction(QIcon(":/icons/play_icon.png"), tr("Play / Stop"));
    actTogglePlay->setShortcut(QKeySequence("Ctrl+P"));

    QAction* actUndo = menuMove->addAction(QIcon(":/icons/undo_icon.png"), tr("Undo Move"));
    actUndo->setShortcut(QKeySequence("Ctrl+U"));

    m_mainWindow->menuBar()->addMenu(menuMove);

    connect(actFirst, &QAction::triggered, this, &MenuMove::goToFirst);
    connect(actLast, &QAction::triggered, this, &MenuMove::goToLast);
    connect(actPrev, &QAction::triggered, this, &MenuMove::stepBack);
    connect(actNext, &QAction::triggered, this, &MenuMove::stepForward);
    connect(actTogglePlay, &QAction::triggered, this, &MenuMove::togglePlayback);
    connect(actUndo, &QAction::triggered, this, &MenuMove::undoMove);
}

void MenuMove::addMoveActionsToToolBar(QToolBar* toolbar, QWidget* parent)
{
    QAction* actFirst = new QAction(QIcon(":/icons/first_icon.png"), tr("Go to First"), parent);
    toolbar->addAction(actFirst);

    QAction* actLast = new QAction(QIcon(":/icons/last_icon.png"), tr("Go to Last"), parent);
    toolbar->addAction(actLast);

    toolbar->addSeparator();

    QAction* actPrev = new QAction(QIcon(":/icons/prev_icon.png"), tr("Step Back"), parent);
    toolbar->addAction(actPrev);

    QAction* actNext = new QAction(QIcon(":/icons/next_icon.png"), tr("Step Forward"), parent);
    toolbar->addAction(actNext);

    toolbar->addSeparator();

    QAction* actTogglePlay = new QAction(QIcon(":/icons/play_icon.png"), tr("Play / Stop"), parent);
    toolbar->addAction(actTogglePlay);

    QAction* actUndo = new QAction(QIcon(":/icons/undo_icon.png"), tr("Undo Move"), parent);
    toolbar->addAction(actUndo);

    connect(actFirst, &QAction::triggered, this, &MenuMove::goToFirst);
    connect(actLast, &QAction::triggered, this, &MenuMove::goToLast);
    connect(actPrev, &QAction::triggered, this, &MenuMove::stepBack);
    connect(actNext, &QAction::triggered, this, &MenuMove::stepForward);
    connect(actTogglePlay, &QAction::triggered, this, &MenuMove::togglePlayback);
    connect(actUndo, &QAction::triggered, this, &MenuMove::undoMove);
}

void MenuMove::goToFirst()
{
    m_game.goToFirst();
    updateBoardUI();
}

void MenuMove::goToLast()
{
    m_game.goToLast();
    updateBoardUI();
}

void MenuMove::stepBack()
{
    m_game.stepBack();
    updateBoardUI();
}

void MenuMove::stepForward()
{
    m_game.stepForward();
    updateBoardUI();
}

void MenuMove::togglePlayback()
{
    if (!m_playbackTimer)
        return;

    if (m_playbackTimer->isActive())
        m_playbackTimer->stop();
    else
        m_playbackTimer->start(800);
}

void MenuMove::undoMove()
{
    m_game.undoLastMove();
    updateBoardUI();
    if (m_chessBoard)
    {
        emit m_chessBoard->soundRequested("undo");
    }
}

void MenuMove::updateBoardUI()
{
    if (!m_chessBoard)
        return;

    // Reset to initial setup and replay moves sequentially up to the active history index.
    m_chessBoard->resetBoard();

    const QVector<Move>& moves = m_game.getMoveList();
    int limit = m_game.currentIndex();

    for (int i = 0; i < limit; ++i)
    {
        m_chessBoard->applyMove(moves[i]);
    }

    m_chessBoard->update();
}
