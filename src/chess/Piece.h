#ifndef PIECE_H
#define PIECE_H

#include <QString>

/**
 * @brief Enumerates all Xiangqi (Chinese Chess) piece types.
 */
enum class PieceType
{
    None,    ///< Empty intersection.
    Pawn,    ///< Soldier / Pawn (兵/卒).
    Rook,    ///< Chariot / Rook (車).
    Knight,  ///< Horse / Knight (馬).
    Bishop,  ///< Elephant / Bishop (相/象).
    Advisor, ///< Guard / Advisor (仕/士).
    King,    ///< General / King (帥/將).
    Cannon   ///< Cannon (炮).
};

/**
 * @brief Represents a single piece (type and color) on the Xiangqi board.
 */
struct Piece
{
    PieceType type = PieceType::None; ///< Piece type, or PieceType::None if empty.
    bool isRed = true;                ///< True for Red side, false for Black side.

    /** @brief Returns an empty Piece instance. */
    static Piece empty()
    {
        return Piece();
    }

    /** @brief Returns true if this square contains no piece. */
    bool isEmpty() const
    {
        return type == PieceType::None;
    }

    /**
     * @brief Parses a single-character FEN-style piece code (uppercase = Red, lowercase = Black).
     * @param str Piece symbol string such as "K", "n", or "." for empty.
     */
    void setFromString(const QString& str)
    {
        if (str.isEmpty() || str == ".")
        {
            type = PieceType::None;
            return;
        }

        QChar c = str[0].toUpper();
        isRed = str[0].isUpper();

        if (c == 'K')
            type = PieceType::King;
        else if (c == 'A')
            type = PieceType::Advisor;
        else if (c == 'B')
            type = PieceType::Bishop;
        else if (c == 'N')
            type = PieceType::Knight;
        else if (c == 'R')
            type = PieceType::Rook;
        else if (c == 'C')
            type = PieceType::Cannon;
        else if (c == 'P')
            type = PieceType::Pawn;
        else
            type = PieceType::None;
    }

    /**
     * @brief Converts this piece to a single-character symbol (uppercase = Red, lowercase = Black,
     * "." = empty).
     */
    QString toString() const
    {
        if (type == PieceType::None)
            return ".";

        QChar c;
        switch (type)
        {
        case PieceType::King:
            c = 'K';
            break;
        case PieceType::Advisor:
            c = 'A';
            break;
        case PieceType::Bishop:
            c = 'B';
            break;
        case PieceType::Knight:
            c = 'N';
            break;
        case PieceType::Rook:
            c = 'R';
            break;
        case PieceType::Cannon:
            c = 'C';
            break;
        case PieceType::Pawn:
            c = 'P';
            break;
        default:
            return ".";
        }

        return isRed ? QString(c) : QString(c.toLower());
    }
};

#endif // PIECE_H
