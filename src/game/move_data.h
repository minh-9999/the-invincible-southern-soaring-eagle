#ifndef MOVE_DATA_H
#define MOVE_DATA_H

#include "Piece.h"
#include <QPoint>
#include <QString>

/**
 * @brief Represents a single move in a Xiangqi game, including coordinates,
 *        notation, and captured piece metadata for undo/history playback.
 */
struct Move
{
    int fromX, fromY; ///< Source board coordinates (row/col).
    int toX, toY;     ///< Destination board coordinates (row/col).
    QString notation; ///< Human-readable move notation (e.g. "炮二平五").

    QPoint start;        ///< Source square as a QPoint (col, row).
    QPoint end;          ///< Destination square as a QPoint (col, row).
    Piece movedPiece;    ///< Piece that performed the move.
    Piece capturedPiece; ///< Piece captured by the move, or Piece::empty() if none.
};

#endif // MOVE_DATA_H
