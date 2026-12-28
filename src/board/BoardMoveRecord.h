#pragma once

#include "Piece.h"

#include <QPoint>

// Snapshot of the affected squares before a board move, used to undo it.
struct BoardMoveRecord
{
    QPoint start;
    QPoint end;
    Piece movedPiece;
    Piece capturedPiece;
};
