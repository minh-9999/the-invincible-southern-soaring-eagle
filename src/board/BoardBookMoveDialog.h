// The dialog owns its UI; the board supplies the move to display.
#pragma once

#include <QCoreApplication>

class QWidget;
class Piece;

class BoardBookMoveDialog
{
    Q_DECLARE_TR_FUNCTIONS(ChessBoardWidget)
public:
    static void show(QWidget* parent, const Piece& piece, int fromRow, int fromCol, int toRow,
                     int toCol);
};
