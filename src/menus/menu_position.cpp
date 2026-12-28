// MenuPosition implementation: handles edit, reverse, copy, and paste position actions.
#include "menu_position.h"
#include "../xiangqi/ChessBoardWidget.h"
#include "../xiangqi/PieceLoader.h"
#include "menu_utils.h"

#include <QAction>
#include <QApplication>
#include <QClipboard>
#include <QEvent>
#include <QGridLayout>
#include <QHBoxLayout>
#include <QIcon>
#include <QLabel>
#include <QMenu>
#include <QMenuBar>
#include <QMessageBox>
#include <QPainter>
#include <QPainterPath>
#include <QPushButton>
#include <QRadioButton>
#include <QToolBar>
#include <QVBoxLayout>

MenuPosition::MenuPosition(QMainWindow* mainWindow, ChessBoardWidget* chessBoard)
    : QObject(mainWindow), m_mainWindow(mainWindow), m_chessBoard(chessBoard)
{
    if (m_chessBoard)
        connect(m_chessBoard, &ChessBoardWidget::editPositionRequested, this,
                &MenuPosition::editPosition);
}

void MenuPosition::positionMenus()
{
    QMenu* menuPosition = new QMenu(tr("Position"), m_mainWindow);

    QAction* actEditPosition =
        menuPosition->addAction(QIcon(":/icons/edit.png"), tr("Edit Position"));
    actEditPosition->setShortcut(QKeySequence("Ctrl+E"));
    m_editPosAction = actEditPosition;

    QAction* actExchangeTurn =
        menuPosition->addAction(QIcon(":/icons/exchange_turn.png"), tr("Exchange Turn"));
    actExchangeTurn->setShortcut(Qt::Key_F4);
    m_exchangeTurnAction = actExchangeTurn;

    MenuUtils::addFullWidthSeparator(menuPosition, 2);

    QAction* actReverseBoard =
        menuPosition->addAction(QIcon(":/icons/reverse.png"), tr("Reverse Position"));
    actReverseBoard->setShortcut(QKeySequence("Ctrl+R"));
    m_reverseBoardAction = actReverseBoard;

    MenuUtils::addFullWidthSeparator(menuPosition, 2);

    QAction* actCopyPosition =
        menuPosition->addAction(QIcon(":/icons/copy.png"), tr("Copy Position"));
    actCopyPosition->setShortcut(QKeySequence("Ctrl+C"));
    m_copyPositionAction = actCopyPosition;

    QAction* actCopyMoves =
        menuPosition->addAction(QIcon(":/icons/copy_moves.png"), tr("Copy MoveList"));
    actCopyMoves->setShortcut(QKeySequence("Ctrl+Shift+C"));
    m_copyMovesAction = actCopyMoves;

    QAction* actPastePosition =
        menuPosition->addAction(QIcon(":/icons/paste.png"), tr("Paste Position / MoveList"));
    actPastePosition->setShortcut(QKeySequence("Ctrl+V"));
    m_pastePositionAction = actPastePosition;

    m_mainWindow->menuBar()->addMenu(menuPosition);

    connect(actEditPosition, &QAction::triggered, this, &MenuPosition::editPosition);
    connect(actExchangeTurn, &QAction::triggered, this, &MenuPosition::exchangeTurn);
    connect(actReverseBoard, &QAction::triggered, this, &MenuPosition::reverseBoard);
    connect(actCopyPosition, &QAction::triggered, this, &MenuPosition::copyPosition);
    connect(actCopyMoves, &QAction::triggered, this, &MenuPosition::copyMoveList);
    connect(actPastePosition, &QAction::triggered, this, &MenuPosition::pastePosition);
}

void MenuPosition::addPositionActionsToToolBar(QToolBar* toolbar)
{
    if (!toolbar || !m_editPosAction)
        return;

    toolbar->addAction(m_editPosAction);
    toolbar->addAction(m_reverseBoardAction);
    toolbar->addAction(m_copyPositionAction);
    toolbar->addAction(m_copyMovesAction);
    toolbar->addAction(m_pastePositionAction);
}

void MenuPosition::setEditMode(bool editing)
{
    m_isEditing = editing;
    if (m_editPosAction)
    {
        m_editPosAction->setText(editing ? tr("Complete Edit") : tr("Edit Position"));
    }
    if (m_exchangeTurnAction)
    {
        m_exchangeTurnAction->setEnabled(!editing);
    }
    if (m_chessBoard)
    {
        m_chessBoard->setEditMode(editing);
    }
    if (m_editPosPanel)
    {
        if (editing && m_chessBoard)
        {
            m_editPosPanel->setFixedHeight(m_chessBoard->height());
            updateEditPaletteSizes();
        }
        m_editPosPanel->setVisible(editing);
    }
}

void MenuPosition::updateEditPaletteSizes()
{
    if (!m_chessBoard || m_editPieceButtons.isEmpty())
        return;

    // Use the exact rendered piece size from ChessBoardWidget, capped only if the panel
    // is too short to fit all 8 rows plus the control buttons.
    // Match the board's rendered pieces while keeping all palette rows visible.
    const int boardPieceSize = m_chessBoard->getPieceSize();
    const int maxForHeight = qMax(18, (m_chessBoard->height() - 120) / 8 - 6);
    const int pieceSize =
        (boardPieceSize > 0) ? qMin(boardPieceSize, maxForHeight) : qBound(18, maxForHeight, 44);

    for (QPushButton* btn : std::as_const(m_editPieceButtons))
    {
        btn->setFixedSize(pieceSize, pieceSize);
        btn->setIconSize(QSize(pieceSize, pieceSize));
    }
}

bool MenuPosition::eventFilter(QObject* watched, QEvent* event)
{
    if (watched == m_chessBoard && event->type() == QEvent::Resize && m_editPosPanel && m_isEditing)
    {
        m_editPosPanel->setFixedHeight(m_chessBoard->height());
        updateEditPaletteSizes();
    }
    return QObject::eventFilter(watched, event);
}

void MenuPosition::editPosition()
{
    if (!m_mainWindow || !m_chessBoard)
        return;

    if (m_isEditing)
    {
        setEditMode(false);
        return;
    }

    if (!m_editPosPanel)
    {
        QWidget* parentContainer = m_chessBoard->parentWidget();
        m_editPosPanel = new QWidget(parentContainer);
        m_editPosPanel->setObjectName("EditPositionPanel");
        m_editPosPanel->setMinimumWidth(0);
        m_editPosPanel->setStyleSheet("QWidget#EditPositionPanel { background-color: #ffffff; "
                                      "border-left: 1.5px solid #9ACD32; }");

        QVBoxLayout* mainLayout = new QVBoxLayout(m_editPosPanel);
        mainLayout->setContentsMargins(12, 12, 12, 12);
        mainLayout->setSpacing(10);

        mainLayout->addStretch();

        // Styled card container for the piece palette grid (shown when Empty Position is clicked)
        QWidget* paletteWidget = new QWidget(m_editPosPanel);
        paletteWidget->setObjectName("EditPaletteCard");
        paletteWidget->setStyleSheet("QWidget#EditPaletteCard { background-color: #fafdf4; "
                                     "border: 1.5px solid #9ACD32; border-radius: 8px; }");
        QGridLayout* paletteGrid = new QGridLayout(paletteWidget);
        paletteGrid->setContentsMargins(12, 12, 12, 12);
        paletteGrid->setSpacing(8);

        auto makePieceButton = [this, paletteWidget](PieceType type, bool isRed) -> QPushButton*
        {
            QPushButton* btn = new QPushButton(paletteWidget);
            btn->setFixedSize(40, 40);
            btn->setFlat(true);
            btn->setStyleSheet("QPushButton { border: none; background: transparent; padding: 0; "
                               "border-radius: 20px; }"
                               "QPushButton:hover { background-color: rgba(154, 205, 50, 0.25); }");
            btn->setCursor(Qt::PointingHandCursor);
            QPixmap pm =
                PieceLoader::loadPiecePixmap(type, isRed, ChessBoardWidget::BoardSize::Medium);
            if (!pm.isNull())
            {
                // Clip the piece pixmap to a circle so no square background shows on white panel.
                const int d = qMin(pm.width(), pm.height());
                QPixmap roundPm(d, d);
                roundPm.fill(Qt::transparent);
                QPainter painter(&roundPm);
                painter.setRenderHint(QPainter::Antialiasing);
                QPainterPath path;
                path.addEllipse(0, 0, d, d);
                painter.setClipPath(path);
                painter.drawPixmap(0, 0, d, d, pm);
                painter.end();

                btn->setIcon(QIcon(roundPm));
                btn->setIconSize(QSize(38, 38));
            }
            connect(btn, &QPushButton::clicked, this,
                    [this, type, isRed]()
                    {
                        if (m_chessBoard)
                        {
                            m_chessBoard->setPendingEditPiece(Piece{type, isRed});
                        }
                    });
            m_editPieceButtons.append(btn);
            return btn;
        };

        const QList<PieceType> pairTypes = {PieceType::Rook, PieceType::Knight, PieceType::Cannon,
                                            PieceType::Bishop, PieceType::Advisor};
        int r = 0;
        for (PieceType t : pairTypes)
        {
            paletteGrid->addWidget(makePieceButton(t, false), r, 0);
            paletteGrid->addWidget(makePieceButton(t, false), r, 1);
            paletteGrid->addWidget(makePieceButton(t, true), r, 2);
            paletteGrid->addWidget(makePieceButton(t, true), r, 3);
            ++r;
        }
        // Pawns: 5 Black (left 2 cols) and 5 Red (right 2 cols)
        for (int i = 0; i < 2; ++i)
        {
            paletteGrid->addWidget(makePieceButton(PieceType::Pawn, false), r, 0);
            paletteGrid->addWidget(makePieceButton(PieceType::Pawn, false), r, 1);
            paletteGrid->addWidget(makePieceButton(PieceType::Pawn, true), r, 2);
            paletteGrid->addWidget(makePieceButton(PieceType::Pawn, true), r, 3);
            ++r;
        }
        paletteGrid->addWidget(makePieceButton(PieceType::Pawn, false), r, 0);
        paletteGrid->addWidget(makePieceButton(PieceType::Pawn, true), r, 2);

        paletteWidget->setVisible(false);
        mainLayout->addWidget(paletteWidget, 0, Qt::AlignHCenter);

        mainLayout->addStretch();

        // Buttons grid: Empty Position / Init Position on row 0, Complete Edit under Empty Position
        QGridLayout* btnGrid = new QGridLayout();
        btnGrid->setSpacing(8);
        QPushButton* emptyPosBtn = new QPushButton(tr("Empty Position"), m_editPosPanel);
        QPushButton* initPosBtn = new QPushButton(tr("Init Position"), m_editPosPanel);
        QPushButton* completeEditBtn = new QPushButton(tr("Complete Edit"), m_editPosPanel);

        const QString secondaryBtnStyle =
            QStringLiteral("QPushButton { border: 2px solid #20b2aa; border-radius: 5px; "
                           "background-color: #f4fbfa; padding: 4px 10px; color: #1f2933; }"
                           "QPushButton:hover { background-color: #dff4f1; }"
                           "QPushButton:pressed { background-color: #c8ebe6; }");
        const QString primaryBtnStyle = QStringLiteral(
            "QPushButton { border: 2px solid #2196f3; border-radius: 5px; "
            "background-color: #eef6fd; padding: 4px 10px; font-weight: bold; color: #0d47a1; }"
            "QPushButton:hover { background-color: #d8ecfc; }"
            "QPushButton:pressed { background-color: #bddff9; }");

        emptyPosBtn->setStyleSheet(secondaryBtnStyle);
        initPosBtn->setStyleSheet(secondaryBtnStyle);
        completeEditBtn->setStyleSheet(primaryBtnStyle);

        for (QPushButton* button : {emptyPosBtn, initPosBtn, completeEditBtn})
        {
            button->setMinimumHeight(34);
            button->setCursor(Qt::PointingHandCursor);
            button->setMinimumWidth(button->sizeHint().width() + 6);
        }
        btnGrid->addWidget(emptyPosBtn, 0, 0);
        btnGrid->addWidget(initPosBtn, 0, 1);
        btnGrid->addWidget(completeEditBtn, 1, 0);
        mainLayout->addLayout(btnGrid);

        // Turn radio buttons row: Black Turn / Red Turn
        QHBoxLayout* turnRow = new QHBoxLayout();
        turnRow->setSpacing(20);
        QRadioButton* blackTurnRadio = new QRadioButton(tr("Black Turn"), m_editPosPanel);
        QRadioButton* redTurnRadio = new QRadioButton(tr("Red Turn"), m_editPosPanel);
        redTurnRadio->setChecked(true);
        turnRow->addWidget(blackTurnRadio);
        turnRow->addWidget(redTurnRadio);
        turnRow->addStretch();
        mainLayout->addLayout(turnRow);

        connect(initPosBtn, &QPushButton::clicked, this,
                [this, paletteWidget]()
                {
                    paletteWidget->setVisible(false);
                    if (m_chessBoard)
                    {
                        m_chessBoard->resetBoard();
                    }
                });

        connect(emptyPosBtn, &QPushButton::clicked, this,
                [this, paletteWidget]()
                {
                    paletteWidget->setVisible(true);
                    if (m_chessBoard)
                    {
                        m_chessBoard->clearToKingsOnly();
                    }
                });

        connect(completeEditBtn, &QPushButton::clicked, this, [this]() { setEditMode(false); });

        // Attach the Edit Position panel directly to the right edge of the chessboard
        // so it moves and scales flush with the board.
        if (parentContainer)
        {
            if (auto* vLayout = qobject_cast<QVBoxLayout*>(parentContainer->layout()))
            {
                const int idx = vLayout->indexOf(m_chessBoard);
                if (idx >= 0)
                {
                    vLayout->removeWidget(m_chessBoard);
                    QHBoxLayout* boardRow = new QHBoxLayout();
                    boardRow->setContentsMargins(0, 0, 0, 0);
                    boardRow->setSpacing(0);
                    boardRow->addWidget(m_chessBoard, 0, Qt::AlignTop | Qt::AlignLeft);
                    boardRow->addWidget(m_editPosPanel, 0, Qt::AlignTop | Qt::AlignLeft);
                    boardRow->addStretch(1);
                    vLayout->insertLayout(idx, boardRow);
                }
            }
        }

        m_chessBoard->installEventFilter(this);
        connect(m_chessBoard, &ChessBoardWidget::boardSizeChanged, this,
                [this]()
                {
                    if (m_editPosPanel && m_isEditing)
                    {
                        m_editPosPanel->setFixedHeight(m_chessBoard->height());
                        updateEditPaletteSizes();
                    }
                });
    }

    setEditMode(true);
}

void MenuPosition::exchangeTurn()
{
    if (!m_chessBoard)
        return;

    m_chessBoard->exchangeTurn();
    const QString side = m_chessBoard->isRedSideToMove() ? tr("Red") : tr("Black");
    QMessageBox::information(m_mainWindow, tr("Exchange Turn"),
                             tr("Turn changed. Now it is %1's turn.").arg(side));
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
