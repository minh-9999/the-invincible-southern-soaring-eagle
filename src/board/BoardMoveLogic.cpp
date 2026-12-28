#include "BoardMoveLogic.h"

bool BoardMoveValidation::isValidMove(const Piece& piece, int fromRow, int fromCol, int toRow,
                                      int toCol) const
{
    // Check bounds
    if (fromRow < 0 || fromRow >= 10 || fromCol < 0 || fromCol >= 9 || toRow < 0 || toRow >= 10 ||
        toCol < 0 || toCol >= 9)
    {
        return false;
    }

    // Can't move to same position
    if (fromRow == toRow && fromCol == toCol)
    {
        return false;
    }

    // Check if destination has own piece
    const Piece& targetPiece = board[toRow][toCol];
    if (!targetPiece.isEmpty() && targetPiece.isRed == piece.isRed)
    {
        return false;
    }

    int rowDiff = toRow - fromRow;
    int colDiff = toCol - fromCol;
    int absRowDiff = qAbs(rowDiff);
    int absColDiff = qAbs(colDiff);

    bool isRed = piece.isRed;

    switch (piece.type)
    {
    case PieceType::King:
    {
        // King moves 1 step orthogonally within palace (3x3)
        // Red palace: rows 7-9, cols 3-5
        // Black palace: rows 0-2, cols 3-5
        if (absRowDiff + absColDiff != 1)
            return false; // Must move 1 step orthogonally

        // Check palace boundaries
        if (isRed)
        {
            return toRow >= 7 && toRow <= 9 && toCol >= 3 && toCol <= 5;
        }
        else
        {
            return toRow >= 0 && toRow <= 2 && toCol >= 3 && toCol <= 5;
        }
    }

    case PieceType::Advisor:
    {
        // Advisor moves 1 step diagonally within palace
        if (absRowDiff != 1 || absColDiff != 1)
            return false;

        // Check palace boundaries
        if (isRed)
        {
            return toRow >= 7 && toRow <= 9 && toCol >= 3 && toCol <= 5;
        }
        else
        {
            return toRow >= 0 && toRow <= 2 && toCol >= 3 && toCol <= 5;
        }
    }

    case PieceType::Bishop:
    {
        // Bishop moves 2 steps diagonally, cannot cross river
        if (absRowDiff != 2 || absColDiff != 2)
            return false;

        // Check for blocking piece at the "eye" (midpoint)
        int eyeRow = fromRow + rowDiff / 2;
        int eyeCol = fromCol + colDiff / 2;
        if (!board[eyeRow][eyeCol].isEmpty())
            return false;

        // Cannot cross river
        if (isRed)
        {
            return toRow >= 5; // Red side (rows 5-9)
        }
        else
        {
            return toRow <= 4; // Black side (rows 0-4)
        }
    }

    case PieceType::Knight:
    {
        // Knight moves in L-shape: 2 orthogonal + 1 diagonal
        // Check for blocking piece at the "leg"
        if (absRowDiff == 2 && absColDiff == 1)
        {
            // Vertical move 2, horizontal 1
            int legRow = fromRow + rowDiff / 2;
            int legCol = fromCol;
            if (!board[legRow][legCol].isEmpty())
                return false;
            return true;
        }
        else if (absRowDiff == 1 && absColDiff == 2)
        {
            // Horizontal move 2, vertical 1
            int legRow = fromRow;
            int legCol = fromCol + colDiff / 2;
            if (!board[legRow][legCol].isEmpty())
                return false;
            return true;
        }
        return false;
    }

    case PieceType::Rook:
    {
        // Rook moves orthogonally any distance, no jumping
        if (rowDiff != 0 && colDiff != 0)
            return false; // Must move in straight line

        // Check path is clear
        if (rowDiff != 0)
        {
            int step = rowDiff > 0 ? 1 : -1;
            for (int r = fromRow + step; r != toRow; r += step)
            {
                if (!board[r][fromCol].isEmpty())
                    return false;
            }
        }
        else
        {
            int step = colDiff > 0 ? 1 : -1;
            for (int c = fromCol + step; c != toCol; c += step)
            {
                if (!board[fromRow][c].isEmpty())
                    return false;
            }
        }
        return true;
    }

    case PieceType::Cannon:
    {
        // Cannon moves like rook but captures by jumping over exactly one piece
        if (rowDiff != 0 && colDiff != 0)
            return false; // Must move in straight line

        int piecesBetween = 0;
        if (rowDiff != 0)
        {
            int step = rowDiff > 0 ? 1 : -1;
            for (int r = fromRow + step; r != toRow; r += step)
            {
                if (!board[r][fromCol].isEmpty())
                    piecesBetween++;
            }
        }
        else
        {
            int step = colDiff > 0 ? 1 : -1;
            for (int c = fromCol + step; c != toCol; c += step)
            {
                if (!board[fromRow][c].isEmpty())
                    piecesBetween++;
            }
        }

        // If capturing, must have exactly one piece between
        // If not capturing, must have zero pieces between
        if (!targetPiece.isEmpty())
        {
            return piecesBetween == 1;
        }
        else
        {
            return piecesBetween == 0;
        }
    }

    case PieceType::Pawn:
    {
        // Pawn moves forward 1 step, after crossing river can move left/right 1 step
        // Red pawns move up (decreasing row), Black pawns move down (increasing row)
        if (isRed)
        {
            // Red pawn moves up (row decreases)
            if (colDiff == 0 && rowDiff == -1)
                return true; // Forward
            if (fromRow <= 4 && absColDiff == 1 && rowDiff == 0)
                return true; // Left/right after river
            return false;
        }
        else
        {
            // Black pawn moves down (row increases)
            if (colDiff == 0 && rowDiff == 1)
                return true; // Forward
            if (fromRow >= 5 && absColDiff == 1 && rowDiff == 0)
                return true; // Left/right after river
            return false;
        }
    }

    default:
        return false;
    }
}

QVector<QPoint> BoardMoveValidation::getValidMovesForPiece(int row, int col) const
{
    QVector<QPoint> validMoves;

    if (row < 0 || row >= 10 || col < 0 || col >= 9)
        return validMoves;

    const Piece& piece = board[row][col];
    if (piece.isEmpty())
    {
        return validMoves;
    }

    // Check all possible destination squares
    for (int toRow = 0; toRow < 10; ++toRow)
    {
        for (int toCol = 0; toCol < 9; ++toCol)
        {
            if (isValidMove(piece, row, col, toRow, toCol))
            {
                validMoves.append(QPoint(toCol, toRow));
            }
        }
    }

    return validMoves;
}

bool BoardMoveValidation::isInCheck(bool redKing) const
{
    int kingRow = -1;
    int kingCol = -1;

    // Locate the target side's King on the 10x9 board.
    for (int r = 0; r < 10; ++r)
    {
        for (int c = 0; c < 9; ++c)
        {
            const Piece& p = board[r][c];
            if (p.type == PieceType::King && p.isRed == redKing)
            {
                kingRow = r;
                kingCol = c;
                break;
            }
        }
        if (kingRow != -1)
            break;
    }

    if (kingRow == -1)
        return false;

    // If any opposing piece has a legal move targeting the King's square, the King is in check.
    for (int r = 0; r < 10; ++r)
    {
        for (int c = 0; c < 9; ++c)
        {
            const Piece& enemy = board[r][c];
            if (!enemy.isEmpty() && enemy.isRed != redKing)
            {
                if (isValidMove(enemy, r, c, kingRow, kingCol))
                {
                    return true;
                }
            }
        }
    }

    return false;
}

bool BoardMoveValidation::hasAnyValidMove(bool isRedSide) const
{
    // Brute-force check across all pieces belonging to isRedSide;
    // return early as soon as a single legal move is found.
    for (int r = 0; r < 10; ++r)
    {
        for (int c = 0; c < 9; ++c)
        {
            const Piece& p = board[r][c];
            if (p.isEmpty() || p.isRed != isRedSide)
                continue;

            for (int tr = 0; tr < 10; ++tr)
            {
                for (int tc = 0; tc < 9; ++tc)
                {
                    if (isValidMove(p, r, c, tr, tc))
                    {
                        return true;
                    }
                }
            }
        }
    }

    return false;
}

BoardMoveOutcome BoardMoveExecution::apply(QVector<QVector<Piece>>& board, bool& redTurn,
                                           int fromRow, int fromCol, int toRow, int toCol)
{
    // The caller validates coordinates and saves the original position first.
    const bool capture = !board[toRow][toCol].isEmpty();
    const bool kingCaptured = board[toRow][toCol].type == PieceType::King;
    board[toRow][toCol] = board[fromRow][fromCol];
    board[fromRow][fromCol] = Piece::empty();
    redTurn = !redTurn;

    BoardMoveValidation validation(board);
    const bool check = validation.isInCheck(redTurn);
    const bool finished = kingCaptured || !validation.hasAnyValidMove(redTurn);
    const QString sound = finished  ? QStringLiteral("end")
                          : check   ? QStringLiteral("check")
                          : capture ? QStringLiteral("eat")
                                    : QStringLiteral("move");
    return {sound, board[toRow][toCol].toString()};
}

void BoardMoveExecution::appendHistory(QVector<BoardMoveRecord>& history,
                                       const QVector<QVector<Piece>>& board, QPoint from, QPoint to)
{
    BoardMoveRecord move;
    move.start = from;
    move.end = to;
    move.movedPiece = board[from.y()][from.x()];
    move.capturedPiece = board[to.y()][to.x()];
    history.append(move);
}

void BoardMoveExecution::clearHistory(QVector<BoardMoveRecord>& history)
{
    history.clear();
}

#include <cmath>
#include <utility>

BoardClickAction BoardSelection::decide(const QVector<QVector<Piece>>& board, QPoint selected,
                                        const QVector<QPoint>& validMoves, QPoint clicked,
                                        bool redTurn)
{
    auto inside = [&board](QPoint p)
    {
        return p.y() >= 0 && p.y() < board.size() && p.x() >= 0 && p.x() < board[p.y()].size();
    };
    if (!inside(clicked))
        return BoardClickAction::None;
    const Piece& piece = board[clicked.y()][clicked.x()];
    if (!inside(selected))
    {
        if (piece.isEmpty())
            return BoardClickAction::None;
        return piece.isRed == redTurn ? BoardClickAction::Select : BoardClickAction::WrongTurn;
    }
    if (selected == clicked)
        return BoardClickAction::Deselect;
    if (validMoves.contains(clicked))
    {
        const Piece& moving = board[selected.y()][selected.x()];
        return moving.isRed == redTurn ? BoardClickAction::Move : BoardClickAction::WrongTurn;
    }
    if (!piece.isEmpty() && piece.isRed == board[selected.y()][selected.x()].isRed)
        return piece.isRed == redTurn ? BoardClickAction::Select : BoardClickAction::WrongTurn;
    return BoardClickAction::Deselect;
}

QPoint BoardSelection::cellAt(QPoint pos, const BoardGridInfo& grid, int width, int height,
                              int left, int top, bool reversed)
{
    if (width == 0 || height == 0)
    {
        width = height = 40;
        left = top = 56;
    }
    int col, row;
    if (grid.isValid())
    {
        col = static_cast<int>(std::lround((pos.x() - grid.leftMargin) / grid.cellWidth));
        row = static_cast<int>(std::lround((pos.y() - grid.topMargin) / grid.cellHeight));
    }
    else
    {
        col = (pos.x() - left + width / 2) / width;
        row = (pos.y() - top + height / 2) / height;
    }
    if (row < 0 || row >= 10 || col < 0 || col >= 9)
        return {-1, -1};
    return reversed ? QPoint(8 - col, 9 - row) : QPoint(col, row);
}

QPoint BoardSelection::cellCenter(const BoardGridInfo& grid, int row, int col, int width,
                                  int height, int left, int top, bool reversed)
{
    if (reversed)
    {
        row = 9 - row;
        col = 8 - col;
    }
    if (grid.isValid())
    {
        const QPointF point = grid.cellCenter(row, col);
        return {qRound(point.x()), qRound(point.y())};
    }
    if (width == 0 || height == 0)
    {
        width = height = 40;
        left = top = 56;
    }
    return {left + col * width, top + row * height};
}

QString BoardSelection::moveDescription(const QPoint& from, const QPoint& to)
{
    return QString("from (%1,%2) to (%3,%4)").arg(from.y()).arg(from.x()).arg(to.y()).arg(to.x());
}

void BoardSelection::swapPieces(QVector<QVector<Piece>>& board, int r1, int c1, int r2, int c2)
{
    std::swap(board[r1][c1], board[r2][c2]);
}

void BoardSelection::applyMove(QVector<QVector<Piece>>& board, int fr, int fc, int tr, int tc)
{
    board[tr][tc] = board[fr][fc];
    board[fr][fc] = Piece::empty();
}

void BoardSelection::toggleTurn(bool& redTurn)
{
    redTurn = !redTurn;
}
