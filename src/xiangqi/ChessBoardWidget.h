#include "MoveNotation.h"
#ifndef CHESSBOARDWIDGET_H
#define CHESSBOARDWIDGET_H

#include "../board/BoardGameIO.h"
#include "../board/BoardMoveRecord.h"
#include "../board/EngineAnalysisArrow.h"
#include "BoardGridDetector.h"
#include "Piece.h"
#include "menus/menu_engine.h"
#include <QWidget>

/**
 * @brief Interactive Xiangqi (Chinese Chess) board widget.
 *
 * Handles board image loading, automatic 9x10 grid detection/drawing via
 * BoardGridDetector, custom piece set loading, move validation, turn management,
 * sound effect signaling, and QSettings persistence.
 */
class ChessBoardWidget : public QWidget
{
    Q_OBJECT

public:
    enum class BoardSize
    {
        Mini,
        Small,
        Medium,
        Large
    };
    enum class PieceSize
    {
        Small,
        Medium,
        Large
    };

    QAction* actCopyPosition;
    QAction* actCopyMoveList;
    QAction* actPastePosition;
    QAction* actAnalyzeMode;
    QAction* actChangeMove;
    QAction* actMoveNow;
    QAction* actEditPosition;

    QAction* smallPieceAct = nullptr;
    QAction* mediumPieceAct = nullptr;
    QAction* largePieceAct = nullptr;
    QAction* toggleArrowAct = nullptr;
    QAction* toggleCoordinateAct = nullptr;
    QAction* actShowTurnLight = nullptr;
    QAction* actShowNumber = nullptr;
    QMenu* pieceSizeMenu = nullptr;

    QMenu* customThemeMenu;
    QMenu* changeBoardMenu = nullptr;
    QAction* actLoadCustomBoard;
    QAction* actLoadCustomPieces;
    QAction* actResetCustomTheme;

    QMenu* m_pieceSetMenu = nullptr;

    bool showArrow = false;
    bool showCoordinate = false;
    bool showPieceShadow = false;
    bool showTurnLight = true;
    bool showNumber = false;
    void setPieceShadow(bool enabled);
    void setTurnLight(bool enabled);
    void setShowNumber(bool enabled);

    // Get board categories for piece set selection
    const QMap<QString, QString>& getBoardCategories() const
    {
        return boardCategories;
    }

    // *************************************************************

    explicit ChessBoardWidget(QWidget* parent = nullptr, BoardSize size = BoardSize::Medium);
    ~ChessBoardWidget() override = default;

    void setBoardSize(BoardSize size);
    void resetBoard();

    /** @brief Clears the board except for the two Kings (used in Edit Position mode). */
    void clearToKingsOnly();

    /** @brief Enables or disables interactive Edit Position mode. */
    void setEditMode(bool enabled);

    /** @brief Sets the piece currently selected from the Edit Position palette to place. */
    void setPendingEditPiece(const Piece& piece);

    /** @brief Returns true if a piece can legally be placed at (row, col) in Edit Position mode. */

    /** @brief Returns the exact rendered piece size (in pixels) used on the board. */
    int getPieceSize() const
    {
        return calculatedPieceSize;
    }

    /** @brief Toggles the active side to move (Red <-> Black). */
    void exchangeTurn();

    /** @brief Returns true if it is currently Red's turn to move. */
    bool isRedSideToMove() const
    {
        return isRedTurn;
    }
    /** @brief Returns whether engine analysis mode is enabled. */
    bool isAnalyzeModeEnabled() const
    {
        return analyzeModeEnabled;
    }
    void loadBoardImage(BoardSize size);
    void updateSizeFromBoard(); // update widget size by sizeLevel

    // Board selection methods
    void loadBoardCategories();
    void createBoardSelectionMenu();
    void loadBoardFromCategory(const QString& category, const QString& imageName);
    void setBoardCategory(const QString& category);
    void applyBoardTheme(const QString& imagePath, const QString& pieceDirectory,
                         bool changePieces);

    void PieceSetMenu();

    QString getCurrentBoardCategory() const
    {
        return currentBoardCategory;
    }
    QString getCurrentBoardImage() const
    {
        return currentBoardImage;
    }
    QString getCurrentBoardPath() const
    {
        return currentBoardFilePath;
    }

    QSize sizeHint() const override;

    QPoint cellToPixel(int row, int col) const;

    QRect getBoardDisplayRect() const;

    void calculateBoardMetrics();
    /**
     * @brief Detects whether the current board image contains grid lines and updates metrics.
     */
    void analyzeBoardGrid();

    /** @brief Returns true if the active board image requires software-drawn grid lines. */
    bool needDrawBoardLines() const
    {
        return currentGridInfo.needsDrawGrid;
    }

    /** @brief Returns the active BoardGridInfo metrics for the current board image. */
    const BoardGridInfo& getBoardGridInfo() const
    {
        return currentGridInfo;
    }

    /** @brief Restores saved board size, custom board/piece paths, and display toggles from
     * QSettings. */
    void loadBoardPreferences();

    /** @brief Persists board size, custom board/piece paths, and display toggles to QSettings. */
    void saveBoardPreferences() const;

    // +++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++

    void showContextMenu(const QPoint& pos);
    bool loadFromFile(const QString& fileName);
    bool returnToCblExplorer();
    bool hasLoadedCblLibrary() const
    {
        return !loadedCblFilePath.isEmpty();
    }

    bool saveAsPGN(const QString& fileName, QString* errorOut = nullptr) const;
    bool saveAsPFC(const QString& fileName, QString* errorOut = nullptr) const;
    bool saveAsCBR(const QString& fileName, QString* errorOut = nullptr) const;
    bool saveAsXQF(const QString& fileName, QString* errorOut = nullptr) const;
    bool saveAsMXQ(const QString& fileName, QString* errorOut = nullptr) const;

    // +++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++

    QString getPositionData(); // Returns a string describing the position of the flag
    void setPositionData(const QString& data); // Pastes the data onto the board
    QString getMoveList();                     // Returns the list of moves
    QStringList getMoveComments() const;
    QString getRootComment() const;
    const QVector<CbrGameData::MoveNode>& getMoveTreeNodes() const;
    QVector<int> getActiveMoveTreePath() const;
    QString moveNotationAt(int moveIndex) const;
    QString analysisMoveNotation(const QString& move,
                                 MoveNotation notation = MoveNotation::Chinese) const;
    QStringList analysisLineNotation(const QStringList& moves, MoveNotation notation) const;
    void goToMoveIndex(int moveIndex);
    int currentGameMoveIndex() const
    {
        return currentMoveIndex;
    }
    int gameMoveCount() const
    {
        return moves.size();
    }
    bool undoWork();
    bool redoWork();
    bool canUndoWork() const
    {
        return !workUndo.isEmpty();
    }
    bool canRedoWork() const
    {
        return !workRedo.isEmpty();
    }
    void setEngineAnalysisLine(const QString& engineId, const QStringList& pvMoves,
                               const QColor& color);
    void setEngineAnalysisLines(const QString& engineId,
                                const QMap<int, QStringList>& principalVariations,
                                const QColor& color);
    void clearEngineAnalysisLine(const QString& engineId);
    bool selectMoveTreePath(const QVector<int>& nodePath);
    void setMoveList(const QString& moveList);     // Pastes the list of moves onto the board
    bool isValidPositionData(const QString& data); // Checks if the position data is valid
    bool isValidMoveList(const QString& data);     // Checks if the list of moves is valid
    void reverseBoard();                           // Rotates the board

    // &&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&

    void setupInitialPosition();
    void stepForward();
    bool isValidPiece(const QString& piece);
    void setPieceSize(PieceSize size);
    // void updatePieceSize();

    QString getPieceSymbol(int row, int col);
    void swapPieces(int row1, int col1, int row2, int col2);

    // &&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&

    const Piece* getPieceAt(int x, int y) const;
    // &&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&

    // &&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&

protected:
    void paintEvent(QPaintEvent* event) override;
    void mousePressEvent(QMouseEvent* event) override;

    void loadPieceImages();

private:
    struct WorkState
    {
        QVector<QVector<Piece>> board, startingBoard;
        bool redTurn = true, startingRedToMove = true, reversed = false;
        int moveIndex = 0;
        QVector<QString> moves;
        QList<QString> gameMoves;
        QStringList comments, mxqMetadata;
        QString rootComment, cblPath;
        QVector<CbrGameData::MoveNode> nodes;
        QVector<int> activePath;
        int cblIndex = -1;
        QVector<BoardMoveRecord> moveHistory;
    };
    struct WorkChange
    {
        WorkState before, after;
    };
    QVector<WorkChange> workUndo, workRedo;
    bool workHistoryReady = false;
    WorkState captureWorkState() const;
    void recordWorkChange(const WorkState& before);
    void restoreWorkState(const WorkState& state);
    BoardGameExportData exportGameData() const;
    bool displayGameData(const CbrGameData& game, const QString& fileName);
    QVector<QVector<Piece>> board;
    QVector<QVector<Piece>> startingBoard;
    bool startingRedToMove = true;
    QPoint selectedCell = {-1, -1}; // currently selected cell
    QPixmap boardImage;             // chessboard background image
    QString baseImagePath;

    int currentMoveIndex = 0; // Current move index
    QVector<QString> moves;   // list of moves, examples: ["炮二平五", "马８进７", ...]

    QList<QString> gameMoves;
    QStringList gameMoveComments;
    QString gameRootComment;
    QVector<CbrGameData::MoveNode> gameMoveTreeNodes;
    QVector<int> activeMoveTreePath;
    QString loadedCblFilePath;
    int loadedCblGameIndex = -1;
    QStringList mxqMetadataFields;
    QVector<QPoint> validMoves; // Stores valid moves for the currently selected piece

    QString currentSizeFolder = "large"; // or "middle", "small", "mini"

    BoardSize currentSize = BoardSize::Medium;
    BoardSize boardSize;

    static const int boardHeight = 8; // Board height
    static const int boardWidth = 8;  // Board width

    PieceSize pieceSize = PieceSize::Medium; // Default piece size is Medium
    int pieceWidth = 30;                     // Default piece width
    int pieceHeight = 30;                    // Default piece height

    QString customBoardPath;
    QString customPieceDir;
    QString currentBoardFilePath;
    BoardGridInfo currentGridInfo;

    QMap<QString, QPixmap> piecePixmaps;

    // Dynamic board metrics calculated from actual board image dimensions
    int calculatedCellWidth = 0;
    int calculatedCellHeight = 0;
    int calculatedLeftMargin = 0;
    int calculatedTopMargin = 0;
    int calculatedPieceSize = 0;

    const int MAX_PIECE_ID = 32; // If you have 32 pieces

    QVector<BoardMoveRecord> moveHistory; // Board snapshots used to undo moves
    QMap<QString, QVector<EngineAnalysisArrow>> engineAnalysisArrows;
    QPoint currentMoveStart; // Current move start position
    QPoint currentMoveEnd;   // Current move end position

    // Turn management
    bool isRedTurn = true;
    bool analyzeModeEnabled = false;
    bool isBoardReversed = false;
    bool isEditMode = false;
    Piece pendingEditPiece = Piece::empty(); // Red always starts first

    // @@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@
    MenuEngine* menuEngine;

    int startX = 30;
    int startY = 30;
    int cellWidth = 60;
    int cellHeight = 60;
    int cellSize = 55;

    //
    int selectedRow = -1;
    int selectedCol = -1;
    QVector<QPoint> possibleMoves;

    // Board selection feature
    QMap<QString, QString> boardCategories; // Category name -> folder path
    QString currentBoardCategory;
    QString currentBoardImage;
    QMenu* boardSelectionMenu = nullptr;

    QMap<QString, QString> pieceCategories;
    QMenu* pieceSelectionMenu = nullptr;

public slots:
    void loadCustomBoard(const QString& path);
    void loadCustomPieces(const QString& dirPath);
    void resetCustomTheme();

    void requestAnalyzeMode();
    void requestChangeMove();
    void requestMoveNow();
    void requestEditPosition();

    void onCopyPosition();

    void onCopyMoveList();

    void onPastePosition();

    // Board and piece selection
    void onBoardChanged(const QString& category, const QString& imagePath);
    void loadPieceSet(const QString& pieceSetPath);
    void calculateBoardMetricsFromImage(const QPixmap& boardImage);

    void onLoadCustomBoard();
    void onLoadCustomPieces();
    void onResetCustomTheme();
    void onLoadPieceSet();
    void onLoadPieceSet(const QString& pieceSetPath);
    void onLoadPieceSetFromCategory();

signals:
    void workHistoryChanged(bool canUndo, bool canRedo);
    void moveAnnounced(const QString& text);
    void moveListChanged();
    void moveIndexChanged(int moveIndex);
    void copyPositionRequested();
    void editPositionRequested();
    void copyMoveListRequested();
    void pastePositionRequested();

    void analysisCompleted();
    void analysisModeChanged(bool enabled);
    void moveChanged();
    void movePerformed();
    void positionEdited();
    void toggleArrow(bool checked);
    void toggleCoordinate(bool checked);
    void invalidMoveAttempted(const QString& pieceName, const QString& moveDescription);

    void boardChanged(const QString& category, const QString& imagePath);

    /** @brief Emitted after board size and piece metrics have been recalculated. */
    void boardSizeChanged();
    void pieceSetChanged(const QString& pieceSetPath);
    /**
     * @brief Emitted when a board or controller event requests a sound effect.
     * @param soundName Sound key without extension (e.g. "pick", "move", "eat", "check", "end",
     * "engine", "undo").
     */
    void soundRequested(const QString& soundName);

private slots:
    void onAnalysisCompleted();
    void onMoveChanged();
    void onMovePerformed();
    void onPositionEdited();
    void onToggleArrow(bool checked);
    void onToggleCoordinate(bool checked);
    void onLoadCustomBoardRequested();
    void onLoadCustomPiecesRequested();

    // $$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$

    void highlightCurrentMove();
    void saveMoveToHistory();
    void clearMoveHistory();
    void validateBoardState();
};

#endif // CHESSBOARDWIDGET_H
