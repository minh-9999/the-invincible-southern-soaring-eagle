// MenuMove implementation: handles move navigation, auto-playback timer, and undo.
#include "menu_move.h"
#include "../xiangqi/ChessBoardWidget.h"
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
    m_undoAction = new QAction(QIcon(":/icons/undo.png"), tr("Undo"), this);
    m_redoAction = new QAction(QIcon(":/icons/redo.png"), tr("Redo"), this);
    m_undoAction->setShortcut(QKeySequence("Ctrl+U"));
    m_redoAction->setShortcut(QKeySequence("Ctrl+Shift+U"));
    m_undoAction->setEnabled(chessBoard && chessBoard->canUndoWork());
    m_redoAction->setEnabled(chessBoard && chessBoard->canRedoWork());
    connect(m_undoAction, &QAction::triggered, this, &MenuMove::undo);
    connect(m_redoAction, &QAction::triggered, this, &MenuMove::redo);
    if (chessBoard)
        connect(chessBoard, &ChessBoardWidget::workHistoryChanged, this,
                [this](bool canUndo, bool canRedo)
                {
                    m_undoAction->setEnabled(canUndo);
                    m_redoAction->setEnabled(canRedo);
                });
}

void MenuMove::moveMenus()
{
    QMenu* menuMove = new QMenu(tr("Move"), m_mainWindow);

    QAction* actFirst = menuMove->addAction(QIcon(":/icons/first.png"), tr("Go to First"));
    actFirst->setShortcut(QKeySequence("Ctrl+Up"));

    QAction* actLast = menuMove->addAction(QIcon(":/icons/last.png"), tr("Go to Last"));
    actLast->setShortcut(QKeySequence("Ctrl+Down"));

    MenuUtils::addFullWidthSeparator(menuMove, 2);

    QAction* actPrev = menuMove->addAction(QIcon(":/icons/prev.png"), tr("Step Back"));
    actPrev->setShortcut(QKeySequence("Ctrl+Left"));

    QAction* actNext = menuMove->addAction(QIcon(":/icons/next.png"), tr("Step Forward"));
    actNext->setShortcut(QKeySequence("Ctrl+Right"));

    MenuUtils::addFullWidthSeparator(menuMove, 2);

    QAction* actTogglePlay = menuMove->addAction(QIcon(":/icons/play.png"), tr("Play / Stop"));
    actTogglePlay->setShortcut(QKeySequence("Ctrl+P"));

    menuMove->addAction(m_undoAction);
    menuMove->addAction(m_redoAction);

    m_mainWindow->menuBar()->addMenu(menuMove);

    connect(actFirst, &QAction::triggered, this, &MenuMove::goToFirst);
    connect(actLast, &QAction::triggered, this, &MenuMove::goToLast);
    connect(actPrev, &QAction::triggered, this, &MenuMove::stepBack);
    connect(actNext, &QAction::triggered, this, &MenuMove::stepForward);
    connect(actTogglePlay, &QAction::triggered, this, &MenuMove::togglePlayback);
}

void MenuMove::addMoveActionsToToolBar(QToolBar* toolbar, QWidget* parent)
{
    QAction* actFirst = new QAction(QIcon(":/icons/first.png"), tr("Go to First"), parent);
    toolbar->addAction(actFirst);

    QAction* actLast = new QAction(QIcon(":/icons/last.png"), tr("Go to Last"), parent);
    toolbar->addAction(actLast);

    QAction* actPrev = new QAction(QIcon(":/icons/prev.png"), tr("Step Back"), parent);
    toolbar->addAction(actPrev);

    QAction* actNext = new QAction(QIcon(":/icons/next.png"), tr("Step Forward"), parent);
    toolbar->addAction(actNext);

    QAction* actTogglePlay = new QAction(QIcon(":/icons/play.png"), tr("Play / Stop"), parent);
    toolbar->addAction(actTogglePlay);

    toolbar->addAction(m_undoAction);
    toolbar->addAction(m_redoAction);

    connect(actFirst, &QAction::triggered, this, &MenuMove::goToFirst);
    connect(actLast, &QAction::triggered, this, &MenuMove::goToLast);
    connect(actPrev, &QAction::triggered, this, &MenuMove::stepBack);
    connect(actNext, &QAction::triggered, this, &MenuMove::stepForward);
    connect(actTogglePlay, &QAction::triggered, this, &MenuMove::togglePlayback);
}

void MenuMove::goToFirst()
{
    if (m_chessBoard)
        m_chessBoard->goToMoveIndex(0);
}

void MenuMove::goToLast()
{
    if (m_chessBoard)
        m_chessBoard->goToMoveIndex(m_chessBoard->gameMoveCount());
}

void MenuMove::stepBack()
{
    if (!m_chessBoard)
        return;

    const int currentIndex = m_chessBoard->currentGameMoveIndex();
    if (currentIndex <= 0)
        return;

    m_chessBoard->goToMoveIndex(currentIndex - 1);
    if (m_chessBoard->currentGameMoveIndex() < currentIndex)
        emit m_chessBoard->soundRequested("undo");
}

void MenuMove::stepForward()
{
    if (m_chessBoard)
        m_chessBoard->stepForward();
}

void MenuMove::togglePlayback()
{
    if (!m_playbackTimer)
        return;

    // Playback toggles a timer; each timeout advances the history cursor.
    if (m_playbackTimer->isActive())
        m_playbackTimer->stop();
    else
        m_playbackTimer->start(800);
}

void MenuMove::undo()
{
    if (m_chessBoard && m_chessBoard->undoWork())
        emit m_chessBoard->soundRequested("undo");
}

void MenuMove::redo()
{
    if (m_chessBoard && m_chessBoard->redoWork())
        emit m_chessBoard->soundRequested("undo");
}
