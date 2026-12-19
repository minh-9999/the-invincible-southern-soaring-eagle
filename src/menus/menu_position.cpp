// MenuPosition implementation: handles edit, reverse, copy, and paste position actions.
#include "menu_position.h"
#include "../chess/ChessBoardWidget.h"
#include "menu_utils.h"

#include <QAction>
#include <QApplication>
#include <QClipboard>
#include <QIcon>
#include <QMenu>
#include <QMenuBar>
#include <QMessageBox>
#include <QToolBar>

MenuPosition::MenuPosition(QMainWindow* mainWindow, ChessBoardWidget* chessBoard)
    : QObject(mainWindow), m_mainWindow(mainWindow), m_chessBoard(chessBoard)
{
}

void MenuPosition::positionMenus()
{
    QMenu* menuPosition = new QMenu(tr("Position"), m_mainWindow);

    QAction* actEditPosition =
        menuPosition->addAction(QIcon(":/icons/edit_icon.png"), tr("Edit Position"));
    actEditPosition->setShortcut(QKeySequence("Ctrl+E"));

    MenuUtils::addFullWidthSeparator(menuPosition, 2);

    QAction* actReverseBoard =
        menuPosition->addAction(QIcon(":/icons/reverse_icon.png"), tr("Reverse Position"));
    actReverseBoard->setShortcut(QKeySequence("Ctrl+R"));

    MenuUtils::addFullWidthSeparator(menuPosition, 2);

    QAction* actCopyPosition =
        menuPosition->addAction(QIcon(":/icons/copy_icon.png"), tr("Copy Position"));
    actCopyPosition->setShortcut(QKeySequence("Ctrl+C"));

    QAction* actCopyMoves =
        menuPosition->addAction(QIcon(":/icons/copy_moves_icon.png"), tr("Copy MoveList"));
    actCopyMoves->setShortcut(QKeySequence("Ctrl+Shift+C"));

    QAction* actPastePosition =
        menuPosition->addAction(QIcon(":/icons/paste_icon.png"), tr("Paste Position/MoveList"));
    actPastePosition->setShortcut(QKeySequence("Ctrl+V"));

    m_mainWindow->menuBar()->addMenu(menuPosition);

    connect(actEditPosition, &QAction::triggered, this, &MenuPosition::editPosition);
    connect(actReverseBoard, &QAction::triggered, this, &MenuPosition::reverseBoard);
    connect(actCopyPosition, &QAction::triggered, this, &MenuPosition::copyPosition);
    connect(actCopyMoves, &QAction::triggered, this, &MenuPosition::copyMoveList);
    connect(actPastePosition, &QAction::triggered, this, &MenuPosition::pastePosition);
}

void MenuPosition::addPositionActionsToToolBar(QToolBar* toolbar, QWidget* parent)
{
    QAction* actEditPosition =
        new QAction(QIcon(":/icons/edit_icon.png"), tr("Edit Position"), parent);
    toolbar->addAction(actEditPosition);
    toolbar->addSeparator();

    QAction* actReverseBoard =
        new QAction(QIcon(":/icons/reverse_icon.png"), tr("Reverse Position"), parent);
    toolbar->addAction(actReverseBoard);
    toolbar->addSeparator();

    QAction* actCopyPosition =
        new QAction(QIcon(":/icons/copy_icon.png"), tr("Copy Position"), parent);
    toolbar->addAction(actCopyPosition);

    QAction* actCopyMoves =
        new QAction(QIcon(":/icons/copy_moves_icon.png"), tr("Copy MoveList"), parent);
    toolbar->addAction(actCopyMoves);

    QAction* actPastePosition =
        new QAction(QIcon(":/icons/paste_icon.png"), tr("Paste Position/MoveList"), parent);
    toolbar->addAction(actPastePosition);

    connect(actEditPosition, &QAction::triggered, this, &MenuPosition::editPosition);
    connect(actReverseBoard, &QAction::triggered, this, &MenuPosition::reverseBoard);
    connect(actCopyPosition, &QAction::triggered, this, &MenuPosition::copyPosition);
    connect(actCopyMoves, &QAction::triggered, this, &MenuPosition::copyMoveList);
    connect(actPastePosition, &QAction::triggered, this, &MenuPosition::pastePosition);
}

void MenuPosition::editPosition()
{
    QMessageBox::information(m_mainWindow, tr("Edit Position"), tr("Edit chess position."));
}

void MenuPosition::reverseBoard()
{
    if (!m_chessBoard)
        return;
    m_chessBoard->reverseBoard();
    QMessageBox::information(m_mainWindow, tr("Reverse Position"),
                             tr("The chess position has been rotated."));
}

void MenuPosition::copyPosition()
{
    if (!m_chessBoard)
        return;
    QString positionData = m_chessBoard->getPositionData();
    QClipboard* clipboard = QApplication::clipboard();
    clipboard->setText(positionData);
    QMessageBox::information(m_mainWindow, tr("Copy Position"), tr("Chess position copied."));
}

void MenuPosition::copyMoveList()
{
    if (!m_chessBoard)
        return;
    QString moveList = m_chessBoard->getMoveList();
    QClipboard* clipboard = QApplication::clipboard();
    clipboard->setText(moveList);
    QMessageBox::information(m_mainWindow, tr("Copy MoveList"), tr("List of moves copied."));
}

void MenuPosition::pastePosition()
{
    if (!m_chessBoard)
        return;
    QClipboard* clipboard = QApplication::clipboard();
    QString clipboardData = clipboard->text();

    if (m_chessBoard->isValidPositionData(clipboardData))
    {
        m_chessBoard->setPositionData(clipboardData);
        QMessageBox::information(m_mainWindow, tr("Paste Position"),
                                 tr("Chess position has been pasted."));
    }
    else if (m_chessBoard->isValidMoveList(clipboardData))
    {
        m_chessBoard->setMoveList(clipboardData);
        QMessageBox::information(m_mainWindow, tr("Paste MoveList"),
                                 tr("The list of moves has been pasted."));
    }
    else
    {
        QMessageBox::warning(m_mainWindow, tr("Invalid Data"), tr("Invalid paste data."));
    }
}
