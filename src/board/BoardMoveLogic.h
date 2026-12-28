#pragma once
#include "BoardGridDetector.h"
#include "BoardMoveRecord.h"
#include "Piece.h"
#include <QPoint>
#include <QString>
#include <QVector>

// Xiangqi move legality and board mutation helpers.
class BoardMoveValidation
{
public:
    explicit BoardMoveValidation(const QVector<QVector<Piece>>& board) : board(board)
    {
    }
    bool isValidMove(const Piece& piece, int fromRow, int fromCol, int toRow, int toCol) const;
    QVector<QPoint> getValidMovesForPiece(int row, int col) const;
    bool isInCheck(bool redKing) const;
    bool hasAnyValidMove(bool redSide) const;

private:
    const QVector<QVector<Piece>>& board;
};

struct BoardMoveOutcome
{
    QString sound;
    QString pieceName;
};

class BoardMoveExecution
{
public:
    static BoardMoveOutcome apply(QVector<QVector<Piece>>& board, bool& redTurn, int fromRow,
                                  int fromCol, int toRow, int toCol);
    // Move history helpers (formerly BoardMoveHistory)
    static void appendHistory(QVector<BoardMoveRecord>& history,
                              const QVector<QVector<Piece>>& board, QPoint from, QPoint to);
    static void clearHistory(QVector<BoardMoveRecord>& history);
};

// Click selection & coordinate helpers (formerly BoardSelection.h / BoardInteractionUtils.h)
enum class BoardClickAction
{
    None,
    Select,
    Deselect,
    Move,
    WrongTurn
};

class BoardSelection
{
public:
    static BoardClickAction decide(const QVector<QVector<Piece>>& board, QPoint selected,
                                   const QVector<QPoint>& validMoves, QPoint clicked, bool redTurn);
    static QPoint cellAt(QPoint pos, const BoardGridInfo& grid, int width, int height, int left,
                         int top, bool reversed);
    static QPoint cellCenter(const BoardGridInfo& grid, int row, int col, int width, int height,
                             int left, int top, bool reversed);
    static QString moveDescription(const QPoint& from, const QPoint& to);
    static void swapPieces(QVector<QVector<Piece>>& board, int r1, int c1, int r2, int c2);
    static void applyMove(QVector<QVector<Piece>>& board, int fr, int fc, int tr, int tc);
    static void toggleTurn(bool& redTurn);
};
