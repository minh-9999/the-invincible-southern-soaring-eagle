// Stateless conversion helpers. Board ownership and repainting remain with the caller.
#pragma once

#include "Piece.h"
#include <QCoreApplication>
#include <QList>
#include <QString>
#include <QVector>

// Shared rules and operations for editing a Xiangqi position.
struct BoardEditResult
{
    bool changed = false;
    QString sound;
    QString error;
};

class BoardPositionData
{
    Q_DECLARE_TR_FUNCTIONS(ChessBoardWidget)
public:
    static QString getPositionData(const QVector<QVector<Piece>>& board, bool isRedTurn,
                                   int historySize);
    static bool setPositionData(const QString& data, QVector<QVector<Piece>>& board,
                                bool& isRedTurn);
    static QString getMoveList(const QList<QString>& gameMoves);
    static void setMoveList(const QString& moveList, QList<QString>& gameMoves,
                            QVector<QString>& moves);
    static bool isValidPositionData(const QString& data);
    static bool isValidMoveList(const QString& data);

    // Position setup (formerly BoardSetup)
    static void initialPosition(QVector<QVector<Piece>>& board, bool& redTurn);
    static bool isValidPiece(const QString& text);
    static bool hasOneKingPerSide(const QVector<QVector<Piece>>& board);

    // Position editing (formerly BoardEditing)
    static bool canPlacePiece(const Piece& piece, int row, int col, QString* errorOut);
    static BoardEditResult click(QVector<QVector<Piece>>& board, Piece& pending, int row, int col,
                                 bool remove);
    static void kingsOnly(QVector<QVector<Piece>>& board);
    static void resetSelection(Piece& pendingPiece);
};
