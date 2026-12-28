// ChessBoardWidget implementation: board rendering, grid detection, piece loading, input handling,
// and rule checks.
#include "ChessBoardWidget.h"
#include "BoardAssetManager.h"
#include "BoardMenus.h"

#include "../dialogs/CblLibraryDialog.h"
#include "BoardGameIO.h"
#include "BoardMoveLogic.h"
#include "BoardRenderer.h"

#include "BoardBookMoveDialog.h"
#include "BoardMenus.h"
#include "BoardMoveLogic.h"
#include "BoardPositionData.h"
#include "PieceLoader.h"

#include <QMenu>
#include <QMouseEvent>
#include <QPainter>
#include <QPixmap>
#include <QSignalBlocker>

#include <QActionGroup>
#include <QApplication>
#include <QCheckBox>
#include <QClipboard>
#include <QComboBox>
#include <QCoreApplication>
#include <QDateTime>
#include <QDialog>
#include <QDialogButtonBox>
#include <QFile>
#include <QFileDialog>
#include <QFileInfo>
#include <QFormLayout>
#include <QGroupBox>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QInputDialog>
#include <QLabel>
#include <QLineEdit>
#include <QMessageBox>
#include <QPushButton>
#include <QRegularExpression>
#include <QSettings>
#include <QTableWidget>
#include <QTextStream>
#include <QVBoxLayout>
#include <algorithm>

ChessBoardWidget::ChessBoardWidget(QWidget* parent, BoardSize size)
    : QWidget(parent), boardSize(size)
{
    baseImagePath = QCoreApplication::applicationDirPath() + "/img";
    loadBoardCategories();
    board.resize(10, QVector<Piece>(9));
    setBoardSize(size);

    loadPieceImages();

    setContextMenuPolicy(Qt::CustomContextMenu);
    connect(this, &QWidget::customContextMenuRequested, this, &ChessBoardWidget::showContextMenu);

    updateSizeFromBoard();
    resetBoard();

    pieceSizeMenu = new QMenu(tr("Board Size"), this);
    pieceSizeMenu->setIcon(QIcon(":/icons/size.png"));

    QActionGroup* boardSizeGroup = new QActionGroup(this);
    boardSizeGroup->setExclusive(true);

    smallPieceAct = pieceSizeMenu->addAction(tr("Small"));
    smallPieceAct->setCheckable(true);
    mediumPieceAct = pieceSizeMenu->addAction(tr("Medium"));
    mediumPieceAct->setCheckable(true);
    largePieceAct = pieceSizeMenu->addAction(tr("Large"));
    largePieceAct->setCheckable(true);

    boardSizeGroup->addAction(smallPieceAct);
    boardSizeGroup->addAction(mediumPieceAct);
    boardSizeGroup->addAction(largePieceAct);

    // Connect actions
    connect(smallPieceAct, &QAction::triggered, this, [this]() { setBoardSize(BoardSize::Small); });
    connect(mediumPieceAct, &QAction::triggered, this,
            [this]() { setBoardSize(BoardSize::Medium); });
    connect(largePieceAct, &QAction::triggered, this, [this]() { setBoardSize(BoardSize::Large); });

    // Immediately show checkmark for current board size on startup
    smallPieceAct->setChecked(boardSize == BoardSize::Small);
    mediumPieceAct->setChecked(boardSize == BoardSize::Medium);
    largePieceAct->setChecked(boardSize == BoardSize::Large);

    actCopyPosition = new QAction(QIcon(":/icons/copy.png"), tr("Copy Position"), this);
    actCopyPosition->setShortcut(QKeySequence(QStringLiteral("Ctrl+C")));
    actCopyPosition->setShortcutContext(Qt::WidgetShortcut);
    connect(actCopyPosition, &QAction::triggered, this, &ChessBoardWidget::onCopyPosition);

    actCopyMoveList = new QAction(QIcon(":/icons/copy_moves.png"), tr("Copy Move List"), this);
    actCopyMoveList->setShortcut(QKeySequence(QStringLiteral("Ctrl+Shift+C")));
    actCopyMoveList->setShortcutContext(Qt::WidgetShortcut);
    connect(actCopyMoveList, &QAction::triggered, this, &ChessBoardWidget::onCopyMoveList);

    actPastePosition =
        new QAction(QIcon(":/icons/paste.png"), tr("Paste Position / MoveList"), this);
    actPastePosition->setShortcut(QKeySequence(QStringLiteral("Ctrl+V")));
    actPastePosition->setShortcutContext(Qt::WidgetShortcut);
    connect(actPastePosition, &QAction::triggered, this, &ChessBoardWidget::onPastePosition);

    actAnalyzeMode = new QAction(QIcon(":/icons/analyze.png"), tr("Analyze Mode"), this);
    actAnalyzeMode->setCheckable(true);
    actAnalyzeMode->setShortcut(QKeySequence("Ctrl+A"));
    connect(actAnalyzeMode, &QAction::triggered, this, &ChessBoardWidget::requestAnalyzeMode);

    actChangeMove = new QAction(QIcon(":/icons/change_moves.png"), tr("Change Move"), this);
    actChangeMove->setShortcut(QKeySequence("Ctrl+J"));
    addAction(actChangeMove);
    connect(actChangeMove, &QAction::triggered, this, &ChessBoardWidget::requestChangeMove);

    actMoveNow = new QAction(QIcon(":/icons/moves_now.png"), tr("Move Now"), this);
    actMoveNow->setShortcut(QKeySequence("Ctrl+M"));
    addAction(actMoveNow);
    connect(actMoveNow, &QAction::triggered, this, &ChessBoardWidget::requestMoveNow);

    actEditPosition = new QAction(QIcon(":/icons/edit.png"), tr("Edit Position"), this);
    actEditPosition->setShortcut(QKeySequence(QStringLiteral("Ctrl+E")));
    actEditPosition->setShortcutContext(Qt::WidgetShortcut);
    connect(actEditPosition, &QAction::triggered, this, &ChessBoardWidget::editPositionRequested);

    // for showContextMenu function
    toggleArrowAct = new QAction(tr("Show Move Arrow"), this);
    toggleArrowAct->setCheckable(true);
    toggleArrowAct->setChecked(showArrow);
    connect(toggleArrowAct, &QAction::toggled, this, &ChessBoardWidget::onToggleArrow);

    // for showContextMenu function
    toggleCoordinateAct = new QAction(tr("Show Coordinate"), this);
    toggleCoordinateAct->setCheckable(true);
    toggleCoordinateAct->setChecked(showCoordinate);
    connect(toggleCoordinateAct, &QAction::toggled, this, &ChessBoardWidget::onToggleCoordinate);

    customThemeMenu = new QMenu(tr("Board & Piece Themes"), this);
    customThemeMenu->setIcon(QIcon(":/icons/custom.png"));

    //
    actLoadCustomBoard =
        new QAction(QIcon(":/icons/custom_board.png"), tr("Load Custom Board..."), this);
    customThemeMenu->addAction(actLoadCustomBoard);
    connect(actLoadCustomBoard, &QAction::triggered, this,
            [this]()
            {
                QString dir = QCoreApplication::applicationDirPath();
                QString fileName = QFileDialog::getOpenFileName(
                    this, tr("Select Custom Board Image Directory"), dir,
                    tr("Images (*.png *.jpg *.jpeg *.bmp);;All Files (*)"));
                if (!fileName.isEmpty())
                {
                    loadCustomBoard(fileName); // Load the selected custom board image
                }
            });

    //
    actLoadCustomPieces =
        new QAction(QIcon(":/icons/custom_piece.png"), tr("Load Custom Pieces..."), this);
    customThemeMenu->addAction(actLoadCustomPieces);
    connect(actLoadCustomPieces, &QAction::triggered, this,
            [this]()
            {
                QString dir = QCoreApplication::applicationDirPath();
                QString folderPath = QFileDialog::getExistingDirectory(
                    this, tr("Select Custom Pieces Directory"), dir,
                    QFileDialog::ShowDirsOnly | QFileDialog::DontResolveSymlinks);
                if (!folderPath.isEmpty())
                {
                    loadCustomPieces(folderPath); // Load the selected custom piece folder
                }
            });

    customThemeMenu->addSeparator();

    actResetCustomTheme =
        new QAction(QIcon(":/icons/reset.png"), tr("Reset to Default Theme"), this);
    customThemeMenu->addAction(actResetCustomTheme);
    connect(actResetCustomTheme, &QAction::triggered, this, &ChessBoardWidget::resetCustomTheme);

    m_pieceSetMenu = new QMenu(tr("Piece Sets"), this);
    m_pieceSetMenu->setIcon(QIcon(":/icons/pieces.png"));
    customThemeMenu->addMenu(m_pieceSetMenu);

    changeBoardMenu = new QMenu(tr("Change Board"), this);
    changeBoardMenu->setIcon(QIcon(":/icons/custom_board.png"));
    // The menu action opens the same board picker from Settings or the board context menu.
    changeBoardMenu->menuAction()->setShortcut(QKeySequence("Ctrl+Shift+B"));
    connect(changeBoardMenu, &QMenu::aboutToShow, changeBoardMenu,
            [this]()
            {
                BoardChangeMenuBuilder::populate(
                    changeBoardMenu, boardCategories, currentBoardFilePath, this,
                    [this](QString boardPath, QString piecePath, bool changePieces)
                    { applyBoardTheme(boardPath, piecePath, changePieces); });
            });

    // Restore previously saved board size, custom board/pieces, and display toggles
    loadBoardPreferences();

    actShowTurnLight = new QAction(tr("Show Turn Light"), this);
    actShowTurnLight->setCheckable(true);
    actShowTurnLight->setChecked(showTurnLight);
    actShowTurnLight->setShortcut(QKeySequence("Ctrl+Alt+L"));
    connect(actShowTurnLight, &QAction::toggled, this, &ChessBoardWidget::setTurnLight);

    actShowNumber = new QAction(tr("Show Number"), this);
    actShowNumber->setCheckable(true);
    actShowNumber->setChecked(showNumber);
    connect(actShowNumber, &QAction::toggled, this, &ChessBoardWidget::setShowNumber);
    workHistoryReady = true;
}

ChessBoardWidget::WorkState ChessBoardWidget::captureWorkState() const
{
    WorkState state;
    state.board = board;
    state.startingBoard = startingBoard;
    state.redTurn = isRedTurn;
    state.startingRedToMove = startingRedToMove;
    state.reversed = isBoardReversed;
    state.moveIndex = currentMoveIndex;
    state.moves = moves;
    state.gameMoves = gameMoves;
    state.comments = gameMoveComments;
    state.rootComment = gameRootComment;
    state.nodes = gameMoveTreeNodes;
    state.activePath = activeMoveTreePath;
    state.cblPath = loadedCblFilePath;
    state.cblIndex = loadedCblGameIndex;
    state.mxqMetadata = mxqMetadataFields;
    state.moveHistory = moveHistory;
    return state;
}

void ChessBoardWidget::recordWorkChange(const WorkState& before)
{
    if (!workHistoryReady)
        return;
    workUndo.append({before, captureWorkState()});
    if (workUndo.size() > 100)
        workUndo.removeFirst();
    workRedo.clear();
    emit workHistoryChanged(canUndoWork(), canRedoWork());
}

void ChessBoardWidget::restoreWorkState(const WorkState& state)
{
    board = state.board;
    startingBoard = state.startingBoard;
    isRedTurn = state.redTurn;
    startingRedToMove = state.startingRedToMove;
    isBoardReversed = state.reversed;
    currentMoveIndex = state.moveIndex;
    moves = state.moves;
    gameMoves = state.gameMoves;
    gameMoveComments = state.comments;
    gameRootComment = state.rootComment;
    gameMoveTreeNodes = state.nodes;
    activeMoveTreePath = state.activePath;
    loadedCblFilePath = state.cblPath;
    loadedCblGameIndex = state.cblIndex;
    mxqMetadataFields = state.mxqMetadata;
    moveHistory = state.moveHistory;
    selectedCell = QPoint(-1, -1);
    validMoves.clear();
    emit moveListChanged();
    emit moveIndexChanged(currentMoveIndex);
    emit positionEdited();
    update();
}

bool ChessBoardWidget::undoWork()
{
    if (workUndo.isEmpty())
        return false;
    WorkChange change = workUndo.takeLast();
    workRedo.append(change);
    restoreWorkState(change.before);
    emit workHistoryChanged(canUndoWork(), canRedoWork());
    return true;
}

bool ChessBoardWidget::redoWork()
{
    if (workRedo.isEmpty())
        return false;
    WorkChange change = workRedo.takeLast();
    workUndo.append(change);
    restoreWorkState(change.after);
    emit workHistoryChanged(canUndoWork(), canRedoWork());
    return true;
}

void ChessBoardWidget::loadBoardCategories()
{
    BoardAssetManager::discover(boardCategories, pieceCategories);
}

void ChessBoardWidget::createBoardSelectionMenu()
{
    BoardSelectionMenuBuilder::populate(
        boardSelectionMenu, boardCategories, this,
        [this](const QString& category, const QString& image)
        { loadBoardFromCategory(category, image); }, [this] { resetCustomTheme(); });
}

void ChessBoardWidget::loadBoardFromCategory(const QString& category, const QString& imageName)
{
    if (!boardCategories.contains(category))
    {
        qWarning() << "Category not found:" << category;
        return;
    }

    QString categoryPath = boardCategories[category];
    QString imagePath;

    // Check if imageName contains a subdirectory
    if (imageName.contains("/"))
    {
        QStringList parts = imageName.split("/");
        QString subDir = parts[0];
        QString fileName = parts[1];
        imagePath = QDir(categoryPath).filePath(subDir + "/" + fileName);
    }
    else
    {
        imagePath = QDir(categoryPath).filePath(imageName);
    }

    QFileInfo fileInfo(imagePath);
    if (!fileInfo.exists())
    {
        qWarning() << "Board image not found:" << imagePath;
        return;
    }

    QPixmap newBoard(imagePath);
    if (newBoard.isNull())
    {
        qWarning() << "Failed to load board image:" << imagePath;
        return;
    }

    boardImage = newBoard;
    customBoardPath = imagePath;
    currentBoardCategory = category;
    currentBoardImage = imageName;
    currentBoardFilePath = imagePath;

    // Resize widget to match board image if needed
    setFixedSize(boardImage.size());
    updateGeometry();

    // Detect existing grid lines or compute default layout to draw lines underneath pieces
    calculateBoardMetricsFromImage(boardImage);

    update();
    emit boardChanged(category, imagePath);
    saveBoardPreferences();

    qDebug() << "Loaded board from category:" << category << "image:" << imageName
             << "hasGrid:" << currentGridInfo.hasGrid
             << "needsDrawGrid:" << currentGridInfo.needsDrawGrid;
}

void ChessBoardWidget::applyBoardTheme(const QString& imagePath, const QString& pieceDirectory,
                                       bool changePieces)
{
    if (imagePath.isEmpty())
    {
        // The default board follows the selected board size and its bundled pieces.
        customBoardPath.clear();
        currentBoardFilePath.clear();
        currentBoardCategory.clear();
        currentBoardImage.clear();
        if (changePieces)
            customPieceDir.clear();
        setBoardSize(boardSize);
        return;
    }

    if (!QFileInfo::exists(imagePath))
        return;

    customBoardPath = imagePath;
    currentBoardFilePath = imagePath;
    currentBoardCategory = QFileInfo(imagePath).dir().dirName();
    currentBoardImage = QFileInfo(imagePath).fileName();
    if (changePieces)
        customPieceDir = pieceDirectory;

    // setBoardSize refreshes the board, paired pieces, metrics and saved preference.
    setBoardSize(boardSize);
}

void ChessBoardWidget::setBoardCategory(const QString& category)
{
    const QString image = BoardAssetManager::firstImage(boardCategories.value(category));
    if (image.isEmpty())
    {
        qWarning() << "Category not found or empty:" << category;
        return;
    }
    currentBoardCategory = category;
    loadBoardFromCategory(category, image);
}

void ChessBoardWidget::clearToKingsOnly()
{
    const WorkState before = captureWorkState();
    BoardPositionData::kingsOnly(board);
    selectedCell = QPoint(-1, -1);
    validMoves.clear();
    recordWorkChange(before);
    emit positionEdited();
    update();
}

void ChessBoardWidget::setEditMode(bool enabled)
{
    isEditMode = enabled;
    BoardPositionData::resetSelection(pendingEditPiece);
    selectedCell = QPoint(-1, -1);
    validMoves.clear();
    update();
}

void ChessBoardWidget::setPendingEditPiece(const Piece& piece)
{
    pendingEditPiece = piece;
    update();
}

void ChessBoardWidget::resetBoard()
{
    const WorkState before = captureWorkState();
    // Reset the pieces to their original positions (playing traditional Chinese chess)
    setupInitialPosition();

    moves.clear();
    gameMoves.clear();
    gameMoveComments.clear();
    moveHistory.clear();
    loadedCblFilePath.clear();
    loadedCblGameIndex = -1;

    currentMoveIndex = 0;
    recordWorkChange(before);
    emit moveListChanged();
    emit positionEdited();
    update();
}

void ChessBoardWidget::loadBoardImage(BoardSize size)
{
    boardImage = BoardAssetManager::loadBoard(size, customBoardPath, baseImagePath);
}

void ChessBoardWidget::PieceSetMenu()
{
    BoardPieceSetMenu::populate(
        m_pieceSetMenu, getBoardCategories(), this,
        [this](const QString& path) { onLoadPieceSet(path); }, [this] { onLoadPieceSet(); },
        [this] { onLoadPieceSetFromCategory(); }, [this] { PieceSetMenu(); });
}

void ChessBoardWidget::paintEvent(QPaintEvent* event)
{
    /*
    qDebug() << "ChessBoardWidget paint begin: boardRows:" << board.size()
             << "currentMoveIndex:" << currentMoveIndex << "moveCount:" << moves.size()
             << "visible:" << isVisible() << "geometry:" << geometry()
             << "boardImage:" << boardImage.size() << "boardImageNull:" << boardImage.isNull();
    */

    QPainter painter(this);
    BoardRenderer::draw(
        painter, boardImage, currentGridInfo, board, piecePixmaps, selectedCell, validMoves,
        calculatedCellWidth, calculatedCellHeight, calculatedPieceSize, showPieceShadow,
        showTurnLight, showNumber, isRedTurn,
        [&]()
        {
            QVector<EngineAnalysisArrow> arrows;
            for (auto it = engineAnalysisArrows.cbegin(); it != engineAnalysisArrows.cend(); ++it)
                arrows += it.value();
            return arrows;
        }(),
        [this](int row, int col) { return cellToPixel(row, col); });

    // qDebug() << "ChessBoardWidget paint end";
}

void ChessBoardWidget::loadPieceImages()
{
    piecePixmaps = BoardAssetManager::loadPieces(customPieceDir, baseImagePath, pieceSize);
}

void ChessBoardWidget::mousePressEvent(QMouseEvent* event)
{
    const QPoint cell = BoardSelection::cellAt(
        event->position().toPoint(), currentGridInfo, calculatedCellWidth, calculatedCellHeight,
        calculatedLeftMargin, calculatedTopMargin, isBoardReversed);
    int col = cell.x();
    int row = cell.y();

    if (row >= 0 && row < 10 && col >= 0 && col < 9)
    {
        if (isEditMode)
        {
            const WorkState before = captureWorkState();
            const auto result = BoardPositionData::click(board, pendingEditPiece, row, col,
                                                         event->button() == Qt::RightButton);
            if (!result.error.isEmpty())
                QMessageBox::warning(this, tr("Invalid Position"), result.error);
            if (!result.sound.isEmpty())
                emit soundRequested(result.sound);
            if (result.changed)
            {
                recordWorkChange(before);
                emit positionEdited();
                update();
            }
            return;
        }

        const QPoint clickedCell(col, row);
        const auto action =
            BoardSelection::decide(board, selectedCell, validMoves, clickedCell, isRedTurn);
        if (action == BoardClickAction::Select)
        {
            selectedCell = clickedCell;
            validMoves = BoardMoveValidation(board).getValidMovesForPiece(row, col);
            emit soundRequested("pick");
        }
        else if (action == BoardClickAction::Deselect)
        {
            selectedCell = QPoint(-1, -1);
            validMoves.clear();
        }
        else if (action == BoardClickAction::WrongTurn)
        {
            const QPoint from = validMoves.contains(clickedCell) ? selectedCell : clickedCell;
            const QString name = board[from.y()][from.x()].toString();
            const QString desc = BoardSelection::moveDescription(from, clickedCell);
            emit invalidMoveAttempted(name, desc);
        }
        else if (action == BoardClickAction::Move)
        {
            int fromRow = selectedCell.y();
            int fromCol = selectedCell.x();
            int toRow = row;
            int toCol = col;

            const Piece& movingPiece = board[fromRow][fromCol];

            // Check turn: can only move pieces of the current player
            if (movingPiece.isRed != isRedTurn)
            {
                // Invalid move - wrong turn
                QString pieceName = movingPiece.toString();
                QString moveDesc = QString("from (%1,%2) to (%3,%4)")
                                       .arg(fromRow)
                                       .arg(fromCol)
                                       .arg(toRow)
                                       .arg(toCol);
                emit invalidMoveAttempted(pieceName, moveDesc);
                qDebug() << "[ChessBoardWidget] Invalid move attempted (wrong turn):" << pieceName;
                return;
            }

            if (BoardMoveValidation(board).isValidMove(movingPiece, fromRow, fromCol, toRow, toCol))
            {
                if (event->modifiers() & Qt::ControlModifier)
                    BoardBookMoveDialog::show(this, movingPiece, fromRow, fromCol, toRow, toCol);

                const WorkState before = captureWorkState();
                // 1. Record move coordinates
                currentMoveStart = QPoint(fromCol, fromRow);
                currentMoveEnd = QPoint(toCol, toRow);

                // If the user moved after stepping back, discard the old continuation.
                if (currentMoveIndex < moves.size())
                {
                    moves.resize(currentMoveIndex);
                    gameMoves.resize(currentMoveIndex);
                    gameMoveComments.resize(currentMoveIndex);
                    if (activeMoveTreePath.size() > currentMoveIndex)
                        activeMoveTreePath.resize(currentMoveIndex);
                }
                if (moveHistory.size() > currentMoveIndex)
                    moveHistory.resize(currentMoveIndex);

                // 2. Save move history BEFORE updating the board matrix (to capture original
                // pieces)
                saveMoveToHistory();

                const auto outcome =
                    BoardMoveExecution::apply(board, isRedTurn, fromRow, fromCol, toRow, toCol);
                gameMoves.append(QString(QChar('a' + fromCol)) + QString(QChar('9' - fromRow)) +
                                 QString(QChar('a' + toCol)) + QString(QChar('9' - toRow)));
                moves.append(gameMoves.constLast());
                gameMoveComments.append(QString());
                ++currentMoveIndex;
                recordWorkChange(before);
                emit soundRequested(outcome.sound);

                emit moveAnnounced(tr("%1, column %2 row %3 to column %4 row %5")
                                       .arg(outcome.pieceName)
                                       .arg(fromCol + 1)
                                       .arg(fromRow + 1)
                                       .arg(toCol + 1)
                                       .arg(toRow + 1));
                emit movePerformed();

                qDebug() << "[ChessBoardWidget] Move executed:" << fromRow << "," << fromCol << "->"
                         << toRow << "," << toCol;
            }
            else
            {
                // Invalid move - show error
                QString pieceName = movingPiece.toString();
                QString moveDesc = QString("from (%1,%2) to (%3,%4)")
                                       .arg(fromRow)
                                       .arg(fromCol)
                                       .arg(toRow)
                                       .arg(toCol);
                emit invalidMoveAttempted(pieceName, moveDesc);
                qDebug() << "[ChessBoardWidget] Invalid move attempted:" << moveDesc;
            }

            selectedCell = QPoint(-1, -1);
            validMoves.clear();
        }

        update();
    }
}

QPoint ChessBoardWidget::cellToPixel(int row, int col) const
{
    return BoardSelection::cellCenter(currentGridInfo, row, col, calculatedCellWidth,
                                      calculatedCellHeight, calculatedLeftMargin,
                                      calculatedTopMargin, isBoardReversed);
}

QRect ChessBoardWidget::getBoardDisplayRect() const
{
    QPoint boardOffset(20, 20);
    QSize boardSize(width() - boardOffset.x(), height() - boardOffset.y());

    QPixmap scaledBoard =
        boardImage.scaled(boardSize, Qt::KeepAspectRatio, Qt::SmoothTransformation);

    return QRect(boardOffset, scaledBoard.size());
}

void ChessBoardWidget::updateSizeFromBoard()
{
    int baseWidth = boardImage.width();
    int baseHeight = boardImage.height();

    // qDebug() << "\n Updating widget size to:  " << baseWidth << "x" << baseHeight;

    setFixedSize(baseWidth, baseHeight);
    updateGeometry();
}

void ChessBoardWidget::setBoardSize(BoardSize size)
{
    // 1. Update board size state
    boardSize = size;

    if (smallPieceAct)
        smallPieceAct->setChecked(size == BoardSize::Small);
    if (mediumPieceAct)
        mediumPieceAct->setChecked(size == BoardSize::Medium);
    if (largePieceAct)
        largePieceAct->setChecked(size == BoardSize::Large);

    const auto assets =
        BoardAssetManager::load(size, customBoardPath, customPieceDir, baseImagePath);
    pieceSize = assets.pieceSize;
    boardImage = assets.board;
    piecePixmaps = assets.pieces;

    // 3. Load the new board image and resize the widget
    updateSizeFromBoard();

    // 4. Recalculate grid metrics and piece size
    if (customBoardPath.isEmpty())
    {
        calculateBoardMetrics(); // Use preset measurements for built-in boards
    }
    else
    {
        calculateBoardMetricsFromImage(boardImage); // Auto-detect grid for custom boards
    }

    // 6. Trigger widget repaint and notify listeners (e.g. Edit Position panel)
    emit boardSizeChanged();
    update();

    // 7. Persist selected board size
    saveBoardPreferences();
}

void ChessBoardWidget::loadCustomBoard(const QString& path)
{
    customBoardPath = path;
    currentBoardFilePath = path;
    setBoardSize(boardSize); // Reloads the board, analyzes grid lines, and resizes
    saveBoardPreferences();
}

void ChessBoardWidget::loadCustomPieces(const QString& dirPath)
{
    customPieceDir = dirPath;
    loadPieceImages(); // Reloads pieces into cache
    update();
    saveBoardPreferences();
}

void ChessBoardWidget::resetCustomTheme()
{
    customBoardPath.clear();
    customPieceDir.clear();
    currentBoardFilePath.clear();
    currentBoardCategory.clear();
    currentBoardImage.clear();
    setBoardSize(boardSize);
    loadPieceImages();
    update();
    saveBoardPreferences();
}

void ChessBoardWidget::loadBoardPreferences()
{
    const auto preferences = BoardPreferencesStore::load(static_cast<int>(boardSize));
    int savedSize = static_cast<int>(boardSize);
    BoardPreferencesStore::apply(preferences, savedSize, customBoardPath, currentBoardFilePath,
                                 customPieceDir, showTurnLight, showNumber, showArrow,
                                 showCoordinate, toggleArrowAct, toggleCoordinateAct);
    currentBoardCategory = preferences.boardCategory;
    currentBoardImage = preferences.boardImage;
    if (savedSize >= static_cast<int>(BoardSize::Mini) &&
        savedSize <= static_cast<int>(BoardSize::Large))
        setBoardSize(static_cast<BoardSize>(savedSize));
}

void ChessBoardWidget::setPieceShadow(bool enabled)
{
    showPieceShadow = enabled;
    saveBoardPreferences();
    update();
}

void ChessBoardWidget::setTurnLight(bool enabled)
{
    showTurnLight = enabled;
    if (actShowTurnLight && actShowTurnLight->isChecked() != enabled)
    {
        const QSignalBlocker blocker(actShowTurnLight);
        actShowTurnLight->setChecked(enabled);
    }
    saveBoardPreferences();
    update();
}

void ChessBoardWidget::setShowNumber(bool enabled)
{
    showNumber = enabled;
    if (actShowNumber && actShowNumber->isChecked() != enabled)
    {
        const QSignalBlocker blocker(actShowNumber);
        actShowNumber->setChecked(enabled);
    }
    saveBoardPreferences();
    update();
}

void ChessBoardWidget::saveBoardPreferences() const
{
    BoardPreferencesStore::save({static_cast<int>(boardSize), customBoardPath, customPieceDir,
                                 currentBoardCategory, currentBoardImage, showTurnLight, showNumber,
                                 showArrow, showCoordinate});
}

QSize ChessBoardWidget::sizeHint() const
{
    if (boardImage.isNull())
        return QSize(400, 400); // fallback

    QSize sz = boardImage.size(); // or calculated by boardSize
    // qDebug() << "[sizeHint] returning: " << sz;
    return sz;
}

void ChessBoardWidget::analyzeBoardGrid()
{
    if (boardImage.isNull())
    {
        return;
    }

    currentGridInfo = BoardAssetManager::metricsFromImage(boardImage, currentBoardFilePath);

    calculatedLeftMargin = qRound(currentGridInfo.leftMargin);
    calculatedTopMargin = qRound(currentGridInfo.topMargin);
    calculatedCellWidth = qRound(currentGridInfo.cellWidth);
    calculatedCellHeight = qRound(currentGridInfo.cellHeight);
    calculatedPieceSize = currentGridInfo.recommendedPieceSize;

    qDebug() << "[ChessBoardWidget] analyzeBoardGrid:"
             << "hasGrid=" << currentGridInfo.hasGrid
             << "needsDrawGrid=" << currentGridInfo.needsDrawGrid
             << "confidence=" << currentGridInfo.confidence << "origin=("
             << currentGridInfo.leftMargin << "," << currentGridInfo.topMargin << ")"
             << "cell=(" << currentGridInfo.cellWidth << "x" << currentGridInfo.cellHeight << ")"
             << "pieceSize=" << calculatedPieceSize;
}

void ChessBoardWidget::calculateBoardMetrics()
{
    currentGridInfo = BoardAssetManager::builtinMetrics(boardSize);
    calculatedLeftMargin = qRound(currentGridInfo.leftMargin);
    calculatedTopMargin = qRound(currentGridInfo.topMargin);
    calculatedCellWidth = qRound(currentGridInfo.cellWidth);
    calculatedCellHeight = qRound(currentGridInfo.cellHeight);
    calculatedPieceSize = currentGridInfo.recommendedPieceSize;
}

// ----------------------------------------------------

bool ChessBoardWidget::loadFromFile(const QString& fileName)
{
    const WorkState before = captureWorkState();
    const QString suffix = QFileInfo(fileName).suffix().toLower();
    auto showGame = [this, &fileName, &suffix, &before](const CbrGameData& game)
    {
        if (suffix != QStringLiteral("cbl"))
        {
            loadedCblFilePath.clear();
            loadedCblGameIndex = -1;
        }
        const bool loaded = displayGameData(game, fileName);
        if (loaded)
            recordWorkChange(before);
        return loaded;
    };

    if (suffix == "cbr")
    {
        CbrGameData game;
        QString error;
        if (!BoardGameText::loadCbr(fileName, game, &error))
        {
            QMessageBox::warning(this, tr("Could Not Open CBR File"), error);
            return false;
        }

        return showGame(game);
    }

    if (suffix == "che")
    {
        CbrGameData game;
        QString error;
        if (!BoardGameText::loadChe(fileName, game, &error))
        {
            QMessageBox::warning(this, tr("Could Not Open CHE File"), error);
            return false;
        }
        return showGame(game);
    }

    if (suffix == "pfc")
    {
        CbrGameData game;
        QString error;
        if (!BoardGameText::loadPfc(fileName, game, &error))
        {
            QMessageBox::warning(this, tr("Could Not Open PFC File"), error);
            return false;
        }
        return showGame(game);
    }

    if (suffix == "cbl")
    {
        QVector<CbrGameData> games;
        QString error;
        if (!BoardGameText::loadCbl(fileName, games, &error))
        {
            QMessageBox::warning(this, tr("Could Not Open CBL Library"), error);
            return false;
        }
        CblLibraryDialog browser(fileName, games, this);
        if (browser.exec() != QDialog::Accepted)
            return false;
        const int gameIndex = browser.selectedGameIndex();
        if (gameIndex < 0 || gameIndex >= games.size())
        {
            qWarning() << "CBL browser returned an invalid game selection:" << gameIndex
                       << "games:" << games.size() << "file:" << fileName;
            return false;
        }
        loadedCblFilePath = fileName;
        loadedCblGameIndex = gameIndex;
        return showGame(games.at(gameIndex));
    }

    if (suffix == "mxq")
    {
        CbrGameData game;
        QString error;
        if (!BoardGameText::loadMxq(fileName, game, &error))
        {
            QMessageBox::warning(this, tr("Could Not Open MXQ File"), error);
            return false;
        }
        return showGame(game);
    }

    if (suffix == "xqf")
    {
        CbrGameData game;
        QString error;
        if (!BoardGameText::loadXqf(fileName, game, &error))
        {
            QMessageBox::warning(this, tr("Could Not Open XQF File"), error);
            return false;
        }
        return showGame(game);
    }

    if (suffix == "pgn")
    {
        QVector<CbrGameData> games;
        QString error;
        if (!BoardGameText::loadPgnGames(fileName, games, &error))
        {
            QMessageBox::warning(this, tr("Could Not Open PGN File"), error);
            return false;
        }
        if (games.size() == 1)
            return showGame(games.first());

        QStringList titles;
        titles.reserve(games.size());
        for (int index = 0; index < games.size(); ++index)
        {
            const CbrGameData& game = games.at(index);
            const QString title = game.title.isEmpty() ? tr("Game %1").arg(index + 1) : game.title;
            titles.append(tr("%1. %2 — %3 vs %4")
                              .arg(index + 1)
                              .arg(title, game.redPlayer, game.blackPlayer));
        }
        bool accepted = false;
        const QString selection = QInputDialog::getItem(this, tr("Choose a PGN Game"), tr("Game"),
                                                        titles, 0, false, &accepted);
        if (!accepted)
            return false;
        const int gameIndex = titles.indexOf(selection);
        if (gameIndex < 0 || gameIndex >= games.size())
        {
            qWarning() << "PGN game picker returned an invalid selection:" << selection
                       << "games:" << games.size() << "file:" << fileName;
            return false;
        }
        return showGame(games.at(gameIndex));
    }

    if (BoardGameText::loadMoves(fileName, moves))
    {
        loadedCblFilePath.clear();
        loadedCblGameIndex = -1;
        currentMoveIndex = 0;
        recordWorkChange(before);
        update();
        return true;
    }
    return false;
}

bool ChessBoardWidget::displayGameData(const CbrGameData& game, const QString& fileName)
{
    if (game.startingBoard.size() != 10 ||
        std::any_of(game.startingBoard.cbegin(), game.startingBoard.cend(),
                    [](const QVector<Piece>& row) { return row.size() != 9; }))
    {
        qWarning() << "Cannot display game with invalid board dimensions:" << game.title
                   << "rows:" << game.startingBoard.size();
        return false;
    }
    qDebug() << "Game display begin:" << fileName << "title:" << game.title
             << "boardRows:" << game.startingBoard.size()
             << "moveCount:" << game.mainLineMoves.size();
    board = game.startingBoard;
    startingBoard = game.startingBoard;
    startingRedToMove = game.redToMove;
    moves = game.mainLineMoves;
    gameMoves.clear();
    for (const QString& move : moves)
        gameMoves.append(move);
    gameMoveComments = game.mainLineComments;
    while (gameMoveComments.size() < gameMoves.size())
        gameMoveComments.append(QString());
    gameRootComment = game.rootCommentParsedAsMoves ? QString() : game.rootComment;
    gameMoveTreeNodes = game.moveTreeNodes;
    if (gameMoveTreeNodes.isEmpty())
    {
        gameMoveTreeNodes.append(CbrGameData::MoveNode{});
        int parent = 0;
        for (int index = 0; index < game.mainLineMoves.size(); ++index)
        {
            const int child = gameMoveTreeNodes.size();
            const QString comment =
                index < game.mainLineComments.size() ? game.mainLineComments.at(index) : QString();
            gameMoveTreeNodes.append(
                CbrGameData::MoveNode{game.mainLineMoves.at(index), comment, {}});
            gameMoveTreeNodes[parent].children.append(child);
            parent = child;
        }
    }
    activeMoveTreePath.clear();
    int mainLineNode = 0;
    while (mainLineNode >= 0 && mainLineNode < gameMoveTreeNodes.size() &&
           !gameMoveTreeNodes.at(mainLineNode).children.isEmpty())
    {
        mainLineNode = gameMoveTreeNodes.at(mainLineNode).children.first();
        if (mainLineNode <= 0 || mainLineNode >= gameMoveTreeNodes.size())
            break;
        activeMoveTreePath.append(mainLineNode);
    }
    mxqMetadataFields = game.mxqMetadataFields;
    currentMoveIndex = 0;
    isRedTurn = game.redToMove;
    selectedCell = QPoint(-1, -1);
    validMoves.clear();
    moveHistory.clear();
    qDebug() << "Game state assigned; scheduling repaint:" << fileName
             << "boardRows:" << board.size() << "moves:" << moves.size()
             << "gameMoves:" << gameMoves.size();
    emit moveListChanged();
    goToMoveIndex(moves.size());
    return true;
}

bool ChessBoardWidget::returnToCblExplorer()
{
    if (loadedCblFilePath.isEmpty())
        return false;

    QVector<CbrGameData> games;
    QString error;
    if (!BoardGameText::loadCbl(loadedCblFilePath, games, &error))
    {
        QMessageBox::warning(this, tr("Could Not Reopen CBL Library"), error);
        return false;
    }
    if (games.isEmpty())
        return false;

    CblLibraryDialog browser(loadedCblFilePath, games, this,
                             qBound(0, loadedCblGameIndex, games.size() - 1), activeMoveTreePath);
    if (browser.exec() != QDialog::Accepted)
        return false;

    const int gameIndex = browser.selectedGameIndex();
    if (gameIndex < 0 || gameIndex >= games.size())
        return false;

    const QVector<int> selectedPath = browser.selectedMoveTreePath();
    const WorkState before = captureWorkState();
    loadedCblGameIndex = gameIndex;
    const CbrGameData selectedGame = games.at(gameIndex);
    if (!displayGameData(selectedGame, loadedCblFilePath))
        return false;
    if (!selectedPath.isEmpty())
        selectMoveTreePath(selectedPath);
    recordWorkChange(before);
    return true;
}

BoardGameExportData ChessBoardWidget::exportGameData() const
{
    BoardGameExportData game;
    game.startingBoard = board;
    game.moves = gameMoves;
    game.redToMove = isRedTurn;
    game.mxqMetadataFields = mxqMetadataFields;

    // History stores the board contents from before each move, so walk backward
    // to recover the actual starting position used by the exported move list.
    for (auto it = moveHistory.crbegin(); it != moveHistory.crend(); ++it)
    {
        if (it->start.y() < 0 || it->start.y() >= game.startingBoard.size() || it->end.y() < 0 ||
            it->end.y() >= game.startingBoard.size() || it->start.x() < 0 ||
            it->start.x() >= game.startingBoard[it->start.y()].size() || it->end.x() < 0 ||
            it->end.x() >= game.startingBoard[it->end.y()].size())
            continue;
        game.startingBoard[it->start.y()][it->start.x()] = it->movedPiece;
        game.startingBoard[it->end.y()][it->end.x()] = it->capturedPiece;
    }
    if (moveHistory.size() % 2 != 0)
        game.redToMove = !game.redToMove;
    return game;
}

bool ChessBoardWidget::saveAsPGN(const QString& fileName, QString* errorOut) const
{
    return BoardGameText::savePgn(fileName, exportGameData(), errorOut);
}

bool ChessBoardWidget::saveAsPFC(const QString& fileName, QString* errorOut) const
{
    return BoardGameText::savePfc(fileName, exportGameData(), errorOut);
}

bool ChessBoardWidget::saveAsCBR(const QString& fileName, QString* errorOut) const
{
    return BoardGameText::saveCbr(fileName, exportGameData(), errorOut);
}

bool ChessBoardWidget::saveAsXQF(const QString& fileName, QString* errorOut) const
{
    return BoardGameText::saveXqf(fileName, exportGameData(), errorOut);
}

bool ChessBoardWidget::saveAsMXQ(const QString& fileName, QString* errorOut) const
{
    return BoardGameText::saveMxq(fileName, exportGameData(), errorOut);
}

void ChessBoardWidget::reverseBoard()
{
    const WorkState before = captureWorkState();
    // Toggle view orientation instead of mutating board[][] so move rules,
    // FEN export, and edit-mode palace/river checks always remain valid.
    isBoardReversed = !isBoardReversed;
    selectedCell = QPoint(-1, -1);
    validMoves.clear();
    recordWorkChange(before);
    update();
}

void ChessBoardWidget::exchangeTurn()
{
    const WorkState before = captureWorkState();
    BoardSelection::toggleTurn(isRedTurn);
    selectedCell = QPoint(-1, -1);
    validMoves.clear();
    recordWorkChange(before);
    emit positionEdited();
    update();
}

void ChessBoardWidget::setupInitialPosition()
{
    BoardPositionData::initialPosition(board, isRedTurn);
    startingBoard = board;
    startingRedToMove = isRedTurn;
    gameRootComment.clear();
    gameMoveTreeNodes.clear();
    activeMoveTreePath.clear();
    mxqMetadataFields.clear();
    selectedCell = QPoint(-1, -1);
    validMoves.clear();
    update();
}

void ChessBoardWidget::stepForward()
{
    if (currentMoveIndex >= moves.size())
    {
        // qDebug() << "No more moves.";
        return;
    }

    if (currentMoveIndex < 0 || currentMoveIndex >= moves.size())
    {
        qWarning() << "Refusing out-of-range move access:" << currentMoveIndex
                   << "moveCount:" << moves.size();
        return;
    }
    QString moveText = moves.at(currentMoveIndex);
    // qDebug() << "Move:" << moveText;

    // CBR records store ICCS coordinates: file a-i and rank 0-9.
    static const QRegularExpression coordinateMove(R"(^([a-i])([0-9])([a-i])([0-9])$)");
    const QRegularExpressionMatch match = coordinateMove.match(moveText);
    if (match.hasMatch())
    {
        const int fromCol = match.captured(1).at(0).unicode() - QLatin1Char('a').unicode();
        const int fromRow = 9 - match.captured(2).at(0).digitValue();
        const int toCol = match.captured(3).at(0).unicode() - QLatin1Char('a').unicode();
        const int toRow = 9 - match.captured(4).at(0).digitValue();
        if (fromRow >= 0 && fromRow < 10 && toRow >= 0 && toRow < 10 && fromCol >= 0 &&
            fromCol < 9 && toCol >= 0 && toCol < 9)
        {
            BoardMoveExecution::appendHistory(moveHistory, board, QPoint(fromCol, fromRow),
                                              QPoint(toCol, toRow));
            const BoardMoveOutcome outcome =
                BoardMoveExecution::apply(board, isRedTurn, fromRow, fromCol, toRow, toCol);
            emit soundRequested(outcome.sound);
            ++currentMoveIndex;
        }
    }

    update();
    emit moveIndexChanged(currentMoveIndex);
}

bool ChessBoardWidget::isValidPiece(const QString& piece)
{
    return BoardPositionData::isValidPiece(piece);
}

void ChessBoardWidget::setPieceSize(PieceSize size)
{
    pieceSize = size; // Update the size of the piece

    loadPieceImages();
    update(); // Update the board interface
}

// Get the piece symbol in the cell (row, col)
QString ChessBoardWidget::getPieceSymbol(int row, int col)
{
    return board[row][col].toString(); // Return the piece symbol
}

// Swap pieces between two cells
void ChessBoardWidget::swapPieces(int row1, int col1, int row2, int col2)
{
    if (row1 < 0 || row1 >= 10 || row2 < 0 || row2 >= 10 || col1 < 0 || col1 >= 9 || col2 < 0 ||
        col2 >= 9 || (row1 == row2 && col1 == col2))
        return;
    const WorkState before = captureWorkState();
    BoardSelection::swapPieces(board, row1, col1, row2, col2);
    recordWorkChange(before);
}

const Piece* ChessBoardWidget::getPieceAt(int x, int y) const
{
    return &board[x][y];
}

void ChessBoardWidget::requestAnalyzeMode()
{
    analyzeModeEnabled = actAnalyzeMode && actAnalyzeMode->isChecked();
    qDebug() << "Engine analysis mode:" << (analyzeModeEnabled ? "enabled" : "disabled");
    emit analysisModeChanged(analyzeModeEnabled);
}

// Move change request function
void ChessBoardWidget::requestChangeMove()
{
    // Move change logic
    qDebug() << "Changing move...";

    // Check move validity and notify listeners
    emit moveChanged();
}

// Function to request an immediate move
void ChessBoardWidget::requestMoveNow()
{
    // Logic to execute an immediate move
    qDebug() << "Executing an immediate move...";
    // Update the board state and notify listeners
    emit movePerformed();
}

// Function to request the position of the chess piece
void ChessBoardWidget::requestEditPosition()
{
    // Logic to edit the chess position
    qDebug() << "Editing the chess position...";
    // Allow the player to change piece positions and notify listeners
    emit positionEdited();
}

void ChessBoardWidget::onCopyPosition()
{
    const QString positionData = getPositionData();
    if (QClipboard* clipboard = QApplication::clipboard())
    {
        clipboard->setText(positionData);
    }
    emit copyPositionRequested();
}

void ChessBoardWidget::onCopyMoveList()
{
    const QString moveList = getMoveList();
    if (QClipboard* clipboard = QApplication::clipboard())
    {
        clipboard->setText(moveList);
    }
    emit copyMoveListRequested();
}

void ChessBoardWidget::onPastePosition()
{
    QClipboard* clipboard = QApplication::clipboard();
    if (!clipboard)
        return;

    const QString text = clipboard->text();
    if (isValidPositionData(text))
    {
        setPositionData(text);
    }
    else if (isValidMoveList(text))
    {
        setMoveList(text);
    }
    emit pastePositionRequested();
}

void ChessBoardWidget::onAnalysisCompleted()
{
    qDebug() << "Move analysis completed!";
    // Update UI if needed
}

void ChessBoardWidget::onMoveChanged()
{
    qDebug() << "[ChessBoardWidget] Move has been changed!";

    // Can add logic to re-mark current move
    highlightCurrentMove();

    update();
}

void ChessBoardWidget::onMovePerformed()
{
    qDebug() << "[ChessBoardWidget] Move has been performed!";

    // Can update last move or log again
    saveMoveToHistory();

    update();
}

void ChessBoardWidget::onPositionEdited()
{
    qDebug() << "[ChessBoardWidget] Board position has been edited!";

    // When user manually adjusts chess position, need to reset states
    clearMoveHistory();   // clear history because it is no longer correct
    validateBoardState(); // check valid board if needed

    update();
}

void ChessBoardWidget::onToggleArrow(bool checked)
{
    showArrow = checked;
    saveBoardPreferences();
    update();
}

void ChessBoardWidget::onToggleCoordinate(bool checked)
{
    showCoordinate = checked;
    saveBoardPreferences();
    update();
}

void ChessBoardWidget::onLoadCustomBoardRequested()
{
    const QString fileName = BoardAssetManager::pickBoardImage(this);
    if (!fileName.isEmpty())
    {
        loadCustomBoard(fileName); // Load the selected custom board image
    }
}

void ChessBoardWidget::onLoadCustomPiecesRequested()
{
    const QString folderPath = BoardAssetManager::pickPiecesFolder(this);
    if (!folderPath.isEmpty())
    {
        loadCustomPieces(folderPath); // Load the selected custom piece folder
    }
}

void ChessBoardWidget::highlightCurrentMove()
{
    // Suppose you have variables currentMoveStart and currentMoveEnd (QPoint)
    if (!currentMoveStart.isNull() && !currentMoveEnd.isNull())
    {
        qDebug() << "[ChessBoardWidget] Highlighting move from" << currentMoveStart << "to"
                 << currentMoveEnd;
    }
    else
    {
        qDebug() << "[ChessBoardWidget] No move to highlight.";
    }
}

void ChessBoardWidget::saveMoveToHistory()
{
    BoardMoveExecution::appendHistory(moveHistory, board, currentMoveStart, currentMoveEnd);
}

void ChessBoardWidget::clearMoveHistory()
{
    BoardMoveExecution::clearHistory(moveHistory);
}

void ChessBoardWidget::validateBoardState()
{
    if (!BoardPositionData::hasOneKingPerSide(board))
        QMessageBox::warning(this, tr("Invalid Board"),
                             tr("Board must contain exactly one red king and one black king."));
}

void ChessBoardWidget::onBoardChanged(const QString& category, const QString& imagePath)
{
    qDebug() << "[ChessBoardWidget] Board changed: category=" << category
             << "imagePath=" << imagePath;

    if (imagePath.isEmpty())
    {
        // Reset to default board
        currentBoardFilePath.clear();
        customBoardPath.clear();
        loadBoardImage(boardSize);
        updateSizeFromBoard();
        calculateBoardMetrics();
        update();
    }
    else
    {
        // Load custom board image
        QPixmap newBoard(imagePath);
        if (!newBoard.isNull())
        {
            boardImage = newBoard;
            currentBoardFilePath = imagePath;
            updateSizeFromBoard();
            calculateBoardMetricsFromImage(boardImage);
            update();
        }
    }
}

void ChessBoardWidget::loadPieceSet(const QString& pieceSetPath)
{
    qDebug() << "[ChessBoardWidget] Loading piece set from:" << pieceSetPath;
    customPieceDir = pieceSetPath;
    PieceLoader::setPieceSetPrefix(pieceSetPath);

    loadPieceImages();
    update();
    saveBoardPreferences();
}

void ChessBoardWidget::calculateBoardMetricsFromImage(const QPixmap& boardImage)
{
    if (boardImage.isNull())
    {
        return;
    }

    currentGridInfo = BoardAssetManager::metricsFromImage(boardImage, currentBoardFilePath);

    calculatedLeftMargin = qRound(currentGridInfo.leftMargin);
    calculatedTopMargin = qRound(currentGridInfo.topMargin);
    calculatedCellWidth = qRound(currentGridInfo.cellWidth);
    calculatedCellHeight = qRound(currentGridInfo.cellHeight);
    calculatedPieceSize = currentGridInfo.recommendedPieceSize;

    qDebug() << "[ChessBoardWidget] Calculated metrics for custom board:"
             << "hasGrid=" << currentGridInfo.hasGrid
             << "needsDrawGrid=" << currentGridInfo.needsDrawGrid
             << "confidence=" << currentGridInfo.confidence << "margins("
             << currentGridInfo.leftMargin << "," << currentGridInfo.topMargin << ")"
             << "cell(" << currentGridInfo.cellWidth << "x" << currentGridInfo.cellHeight << ")"
             << "pieceSize" << calculatedPieceSize;
}

// Move validation for Chinese Chess pieces
void ChessBoardWidget::onLoadCustomBoard()
{
    QString dir = QCoreApplication::applicationDirPath();
    QString fileName =
        QFileDialog::getOpenFileName(nullptr, tr("Select Custom Board Image"), dir,
                                     tr("Images (*.png *.jpg *.jpeg *.bmp);;All Files (*)"));

    if (!fileName.isEmpty())
        loadCustomBoard(fileName);
}

void ChessBoardWidget::onLoadCustomPieces()
{
    QString dir = QCoreApplication::applicationDirPath();
    QString folderPath = QFileDialog::getExistingDirectory(
        nullptr, tr("Select Custom Pieces Directory"), dir,
        QFileDialog::ShowDirsOnly | QFileDialog::DontResolveSymlinks);

    if (!folderPath.isEmpty())
        loadCustomPieces(folderPath);
}

void ChessBoardWidget::onResetCustomTheme()
{
    resetCustomTheme();
}

void ChessBoardWidget::onLoadPieceSet()
{
    QString dir = QCoreApplication::applicationDirPath() + "/Background cho quan co";
    QString folderPath = QFileDialog::getExistingDirectory(
        nullptr, tr("Select Piece Set Directory"), dir,
        QFileDialog::ShowDirsOnly | QFileDialog::DontResolveSymlinks);

    if (!folderPath.isEmpty())
        loadPieceSet(folderPath);
}

void ChessBoardWidget::onLoadPieceSet(const QString& pieceSetPath)
{
    loadPieceSet(pieceSetPath);
}

void ChessBoardWidget::onLoadPieceSetFromCategory()
{
    const QMap<QString, QString>& categories = getBoardCategories();
    QStringList items;
    for (auto it = categories.begin(); it != categories.end(); ++it)
    {
        if (it.key().startsWith("Pieces/"))
        {
            items << it.key().mid(7); // Display name without "Pieces/" prefix
        }
    }

    bool ok;
    QString item = QInputDialog::getItem(nullptr, tr("Select Piece Set"), tr("Choose a category:"),
                                         items, 0, false, &ok);

    if (ok && !item.isEmpty())
    {
        // Look up the full folder path from the selected display name
        QString fullCategoryName = "Pieces/" + item;
        if (categories.contains(fullCategoryName))
        {
            onLoadPieceSet(categories.value(fullCategoryName));
        }
    }
}

// Widget adapters keep selection and repaint state in the view.
QString ChessBoardWidget::getPositionData()
{
    return BoardPositionData::getPositionData(board, isRedTurn, moveHistory.size());
}

void ChessBoardWidget::setPositionData(const QString& data)
{
    const WorkState before = captureWorkState();
    if (!BoardPositionData::setPositionData(data, board, isRedTurn))
        return;

    selectedCell = QPoint(-1, -1);
    validMoves.clear();
    recordWorkChange(before);
    emit positionEdited();
    update();
}

QString ChessBoardWidget::getMoveList()
{
    return BoardPositionData::getMoveList(gameMoves);
}

QStringList ChessBoardWidget::getMoveComments() const
{
    return gameMoveComments;
}

QString ChessBoardWidget::getRootComment() const
{
    return gameRootComment;
}

const QVector<CbrGameData::MoveNode>& ChessBoardWidget::getMoveTreeNodes() const
{
    return gameMoveTreeNodes;
}

QVector<int> ChessBoardWidget::getActiveMoveTreePath() const
{
    return activeMoveTreePath;
}

bool ChessBoardWidget::selectMoveTreePath(const QVector<int>& nodePath)
{
    if (gameMoveTreeNodes.isEmpty())
        return false;

    QVector<QString> selectedMoves;
    QStringList selectedComments;
    selectedMoves.reserve(nodePath.size());
    selectedComments.reserve(nodePath.size());
    int parent = 0;
    for (const int nodeIndex : nodePath)
    {
        if (nodeIndex <= 0 || nodeIndex >= gameMoveTreeNodes.size() ||
            !gameMoveTreeNodes.at(parent).children.contains(nodeIndex))
            return false;
        const CbrGameData::MoveNode& node = gameMoveTreeNodes.at(nodeIndex);
        selectedMoves.append(node.move);
        selectedComments.append(node.comment);
        parent = nodeIndex;
    }

    activeMoveTreePath = nodePath;
    moves = selectedMoves;
    gameMoves.clear();
    for (const QString& move : moves)
        gameMoves.append(move);
    gameMoveComments = selectedComments;
    qDebug() << "Move-tree line selected:" << "plies:" << selectedMoves.size()
             << "node path:" << nodePath;
    emit moveListChanged();
    goToMoveIndex(moves.size());
    return true;
}

static QString formatAnalysisMove(const QVector<QVector<Piece>>& position, const QString& move,
                                  MoveNotation mode = MoveNotation::Chinese,
                                  bool traditional = false)
{
    static const QRegularExpression coordinateMove(R"(^([a-i])([0-9])([a-i])([0-9])$)");
    static const QStringList chineseNumbers = {
        QStringLiteral("一"), QStringLiteral("二"), QStringLiteral("三"),
        QStringLiteral("四"), QStringLiteral("五"), QStringLiteral("六"),
        QStringLiteral("七"), QStringLiteral("八"), QStringLiteral("九")};
    const auto numberForSide = [](int number, bool red)
    {
        return red && number >= 1 && number <= chineseNumbers.size() ? chineseNumbers.at(number - 1)
                                                                     : QString::number(number);
    };
    const auto pieceName = [](const Piece& piece)
    {
        switch (piece.type)
        {
        case PieceType::King:
            return piece.isRed ? QStringLiteral("帅") : QStringLiteral("将");
        case PieceType::Advisor:
            return piece.isRed ? QStringLiteral("仕") : QStringLiteral("士");
        case PieceType::Bishop:
            return piece.isRed ? QStringLiteral("相") : QStringLiteral("象");
        case PieceType::Knight:
            return QStringLiteral("马");
        case PieceType::Rook:
            return QStringLiteral("车");
        case PieceType::Cannon:
            return QStringLiteral("炮");
        case PieceType::Pawn:
            return piece.isRed ? QStringLiteral("兵") : QStringLiteral("卒");
        default:
            return QString();
        }
    };

    const auto match = coordinateMove.match(move);
    if (!match.hasMatch() || position.size() != 10)
        return move;
    const int fromCol = match.captured(1).at(0).unicode() - QLatin1Char('a').unicode();
    const int fromRow = 9 - match.captured(2).at(0).digitValue();
    const int toCol = match.captured(3).at(0).unicode() - QLatin1Char('a').unicode();
    const int toRow = 9 - match.captured(4).at(0).digitValue();
    if (fromRow < 0 || fromRow >= 10 || toRow < 0 || toRow >= 10 || fromCol < 0 || fromCol >= 9 ||
        toCol < 0 || toCol >= 9)
        return move;
    for (const auto& row : position)
        if (row.size() != 9)
            return move;
    if (mode == MoveNotation::Coordinate)
        return move.left(2) + QLatin1Char('-') + move.mid(2, 2);
    const Piece movingPiece = position.at(fromRow).at(fromCol);
    QString notation;
    const int fromFile = movingPiece.isRed ? 9 - fromCol : fromCol + 1;
    const int toFile = movingPiece.isRed ? 9 - toCol : toCol + 1;
    QVector<int> sameFileRows;
    for (int row = 0; row < 10; ++row)
    {
        const Piece& candidate = position.at(row).at(fromCol);
        if (candidate.type == movingPiece.type && candidate.isRed == movingPiece.isRed)
            sameFileRows.append(row);
    }
    std::sort(sameFileRows.begin(), sameFileRows.end());
    if (!movingPiece.isRed)
        std::reverse(sameFileRows.begin(), sameFileRows.end());
    const int samePieceIndex = sameFileRows.indexOf(fromRow);
    if (sameFileRows.size() > 1 && samePieceIndex >= 0)
    {
        const QString prefix = samePieceIndex == 0                         ? QStringLiteral("前")
                               : samePieceIndex == sameFileRows.size() - 1 ? QStringLiteral("后")
                                                                           : QStringLiteral("中");
        notation = prefix + pieceName(movingPiece);
    }
    else
    {
        notation = pieceName(movingPiece) + numberForSide(fromFile, movingPiece.isRed);
    }

    QString action;
    int destination = 0;
    const bool diagonalPiece = movingPiece.type == PieceType::Knight ||
                               movingPiece.type == PieceType::Bishop ||
                               movingPiece.type == PieceType::Advisor;
    if (fromRow == toRow)
    {
        action = QStringLiteral("平");
        destination = toFile;
    }
    else
    {
        const bool advances = movingPiece.isRed ? toRow < fromRow : toRow > fromRow;
        action = advances ? QStringLiteral("进") : QStringLiteral("退");
        destination = diagonalPiece ? toFile : qAbs(toRow - fromRow);
    }
    if (mode == MoveNotation::Wxf)
    {
        QString letter;
        switch (movingPiece.type)
        {
        case PieceType::King:
            letter = QStringLiteral("K");
            break;
        case PieceType::Advisor:
            letter = QStringLiteral("A");
            break;
        case PieceType::Bishop:
            letter = QStringLiteral("E");
            break;
        case PieceType::Knight:
            letter = QStringLiteral("H");
            break;
        case PieceType::Rook:
            letter = QStringLiteral("R");
            break;
        case PieceType::Cannon:
            letter = QStringLiteral("C");
            break;
        case PieceType::Pawn:
            letter = QStringLiteral("P");
            break;
        default:
            return move;
        }
        if (sameFileRows.size() > 1 && samePieceIndex >= 0)
            notation = (samePieceIndex == 0                         ? QStringLiteral("+")
                        : samePieceIndex == sameFileRows.size() - 1 ? QStringLiteral("-")
                                                                    : QStringLiteral("=")) +
                       letter;
        else
            notation = letter + QString::number(fromFile);
        const QChar symbol = fromRow == toRow ? QLatin1Char('=')
                             : (movingPiece.isRed ? toRow < fromRow : toRow > fromRow)
                                 ? QLatin1Char('+')
                                 : QLatin1Char('-');
        return notation + symbol + QString::number(destination);
    }
    notation += action + numberForSide(destination, movingPiece.isRed);
    if (traditional)
    {
        notation.replace(QStringLiteral("帅"), QStringLiteral("帥"));
        notation.replace(QStringLiteral("将"), QStringLiteral("將"));
        notation.replace(QStringLiteral("马"), QStringLiteral("馬"));
        notation.replace(QStringLiteral("车"), QStringLiteral("車"));
        notation.replace(QStringLiteral("后"), QStringLiteral("後"));
        notation.replace(QStringLiteral("进"), QStringLiteral("進"));
    }
    return notation;
}

QString ChessBoardWidget::analysisMoveNotation(const QString& move, MoveNotation notation) const
{
    return formatAnalysisMove(board, move, notation, true);
}

QStringList ChessBoardWidget::analysisLineNotation(const QStringList& moves,
                                                   MoveNotation notation) const
{
    QVector<QVector<Piece>> position = board;
    QStringList result;
    static const QRegularExpression coordinateMove(R"(^([a-i])([0-9])([a-i])([0-9])$)");
    for (const QString& move : moves)
    {
        result.append(formatAnalysisMove(position, move, notation, true));
        const auto match = coordinateMove.match(move);
        if (!match.hasMatch() || position.size() != 10)
            break;
        const int fromCol = match.captured(1).at(0).unicode() - QLatin1Char('a').unicode();
        const int fromRow = 9 - match.captured(2).at(0).digitValue();
        const int toCol = match.captured(3).at(0).unicode() - QLatin1Char('a').unicode();
        const int toRow = 9 - match.captured(4).at(0).digitValue();
        if (position.at(fromRow).size() != 9 || position.at(toRow).size() != 9)
            break;
        BoardSelection::applyMove(position, fromRow, fromCol, toRow, toCol);
    }
    return result;
}

QString ChessBoardWidget::moveNotationAt(int moveIndex) const
{
    if (moveIndex < 0 || moveIndex >= moves.size() || startingBoard.size() != 10)
        return moveIndex >= 0 && moveIndex < moves.size() ? moves.at(moveIndex) : QString();
    QVector<QVector<Piece>> position = startingBoard;
    for (int index = 0; index < moveIndex; ++index)
    {
        const auto match = QRegularExpression(QStringLiteral("^([a-i])([0-9])([a-i])([0-9])$"))
                               .match(moves.at(index));
        if (!match.hasMatch())
            return moves.at(moveIndex);
        const int fromCol = match.captured(1).at(0).unicode() - QLatin1Char('a').unicode();
        const int fromRow = 9 - match.captured(2).at(0).digitValue();
        const int toCol = match.captured(3).at(0).unicode() - QLatin1Char('a').unicode();
        const int toRow = 9 - match.captured(4).at(0).digitValue();
        BoardSelection::applyMove(position, fromRow, fromCol, toRow, toCol);
    }
    return formatAnalysisMove(position, moves.at(moveIndex));
}

void ChessBoardWidget::goToMoveIndex(int moveIndex)
{
    if (moveIndex < 0 || moveIndex > moves.size())
    {
        qWarning() << "Refusing invalid game move index:" << moveIndex
                   << "moveCount:" << moves.size();
        return;
    }
    if (startingBoard.size() != 10)
    {
        qWarning() << "Cannot navigate game without a saved starting board:"
                   << startingBoard.size();
        return;
    }

    board = startingBoard;
    isRedTurn = startingRedToMove;
    moveHistory.clear();
    static const QRegularExpression coordinateMove(R"(^([a-i])([0-9])([a-i])([0-9])$)");
    for (int index = 0; index < moveIndex; ++index)
    {
        const QString move = moves.at(index);
        const QRegularExpressionMatch match = coordinateMove.match(move);
        if (!match.hasMatch())
        {
            qWarning() << "Cannot replay malformed game move:" << index << move;
            break;
        }
        const int fromCol = match.captured(1).at(0).unicode() - QLatin1Char('a').unicode();
        const int fromRow = 9 - match.captured(2).at(0).digitValue();
        const int toCol = match.captured(3).at(0).unicode() - QLatin1Char('a').unicode();
        const int toRow = 9 - match.captured(4).at(0).digitValue();
        if (fromRow < 0 || fromRow >= 10 || toRow < 0 || toRow >= 10 || fromCol < 0 ||
            fromCol >= 9 || toCol < 0 || toCol >= 9)
        {
            qWarning() << "Cannot replay out-of-board game move:" << index << move;
            break;
        }
        const Piece& sourcePiece = board[fromRow][fromCol];
        if (sourcePiece.isEmpty())
        {
            qWarning() << "XQF/game replay source square is empty:" << "index:" << index + 1
                       << "move:" << move << "fromRow:" << fromRow << "fromCol:" << fromCol
                       << "sideToMove:" << (isRedTurn ? "red" : "black");
        }
        else if (sourcePiece.isRed != isRedTurn)
        {
            qWarning() << "XQF/game replay side mismatch:" << "index:" << index + 1
                       << "move:" << move << "pieceIsRed:" << sourcePiece.isRed
                       << "sideToMoveIsRed:" << isRedTurn;
        }
        BoardMoveExecution::appendHistory(moveHistory, board, QPoint(fromCol, fromRow),
                                          QPoint(toCol, toRow));
        BoardSelection::applyMove(board, fromRow, fromCol, toRow, toCol);
        BoardSelection::toggleTurn(isRedTurn);
    }
    currentMoveIndex = moveHistory.size();
    selectedCell = QPoint(-1, -1);
    validMoves.clear();
    emit moveIndexChanged(currentMoveIndex);
    update();
}

void ChessBoardWidget::setEngineAnalysisLine(const QString& engineId, const QStringList& pvMoves,
                                             const QColor& color)
{
    setEngineAnalysisLines(engineId, {{1, pvMoves}}, color);
}

void ChessBoardWidget::setEngineAnalysisLines(const QString& engineId,
                                              const QMap<int, QStringList>& principalVariations,
                                              const QColor& color)
{
    if (engineId.isEmpty() || !color.isValid() || principalVariations.isEmpty())
    {
        clearEngineAnalysisLine(engineId);
        return;
    }

    static const QRegularExpression iccsMove(R"(^([a-i])([0-9])([a-i])([0-9])$)");
    QVector<EngineAnalysisArrow> arrows;
    const BoardMoveValidation validation(board);
    for (auto it = principalVariations.cbegin(); it != principalVariations.cend(); ++it)
    {
        if (it.key() < 1 || it.value().isEmpty())
            continue;
        const QRegularExpressionMatch match = iccsMove.match(it.value().constFirst().trimmed());
        if (!match.hasMatch())
            continue;

        // Engine ICCS ranks count upward from Red's home edge, while board rows
        // count downward from Black's edge.
        const int fromCol = match.captured(1).at(0).unicode() - QLatin1Char('a').unicode();
        const int fromRow = 9 - match.captured(2).toInt();
        const int toCol = match.captured(3).at(0).unicode() - QLatin1Char('a').unicode();
        const int toRow = 9 - match.captured(4).toInt();
        if (fromRow < 0 || fromRow >= 10 || toRow < 0 || toRow >= 10 || fromCol < 0 ||
            fromCol >= 9 || toCol < 0 || toCol >= 9)
            continue;

        const Piece& piece = board.at(fromRow).at(fromCol);
        if (piece.isEmpty() || piece.isRed != isRedTurn ||
            !validation.isValidMove(piece, fromRow, fromCol, toRow, toCol))
            continue;

        QColor lineColor = color;
        lineColor.setAlpha(qMax(90, 220 - (it.key() - 1) * 24));
        arrows.append({QPoint(fromCol, fromRow), QPoint(toCol, toRow), lineColor, it.key() - 1});
    }

    if (arrows.isEmpty())
        engineAnalysisArrows.remove(engineId);
    else
        engineAnalysisArrows.insert(engineId, arrows);
    update();
}

void ChessBoardWidget::clearEngineAnalysisLine(const QString& engineId)
{
    if (engineAnalysisArrows.remove(engineId) > 0)
        update();
}

void ChessBoardWidget::setMoveList(const QString& moveList)
{
    const WorkState before = captureWorkState();
    BoardPositionData::setMoveList(moveList, gameMoves, moves);
    gameMoveComments = QStringList(gameMoves.size(), QString());
    gameRootComment.clear();
    gameMoveTreeNodes.clear();
    gameMoveTreeNodes.append(CbrGameData::MoveNode{});
    int parent = 0;
    for (int index = 0; index < moves.size(); ++index)
    {
        const int child = gameMoveTreeNodes.size();
        gameMoveTreeNodes.append(CbrGameData::MoveNode{moves.at(index), QString(), {}});
        gameMoveTreeNodes[parent].children.append(child);
        parent = child;
    }
    activeMoveTreePath.clear();
    for (int nodeIndex = 1; nodeIndex < gameMoveTreeNodes.size(); ++nodeIndex)
        activeMoveTreePath.append(nodeIndex);
    currentMoveIndex = 0;
    recordWorkChange(before);
    emit moveListChanged();
    update();
}

bool ChessBoardWidget::isValidPositionData(const QString& data)
{
    return BoardPositionData::isValidPositionData(data);
}

bool ChessBoardWidget::isValidMoveList(const QString& data)
{
    return BoardPositionData::isValidMoveList(data);
}

// The widget supplies its shared actions and handles the turn change.
void ChessBoardWidget::showContextMenu(const QPoint& pos)
{
    toggleArrowAct->setChecked(showArrow);
    toggleCoordinateAct->setChecked(showCoordinate);
    const BoardContextMenuActions actions{
        pieceSizeMenu,   toggleArrowAct,  toggleCoordinateAct, actShowTurnLight, actShowNumber,
        actCopyPosition, actCopyMoveList, actPastePosition,    actAnalyzeMode,   actChangeMove,
        actMoveNow,      actEditPosition, customThemeMenu,     changeBoardMenu};
    BoardContextMenu::show(this, mapToGlobal(pos), actions, isEditMode, [this] { exchangeTurn(); });
}
