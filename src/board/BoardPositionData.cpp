// Position and move-list serialization and validation.
#include "BoardPositionData.h"

#include <QDebug>
#include <QRegularExpression>

QString BoardPositionData::getPositionData(const QVector<QVector<Piece>>& board, bool isRedTurn,
                                           int historySize)
{
    // FEN stores each rank separately, compressing consecutive empty squares into a count.
    QStringList ranks;
    ranks.reserve(board.size());

    for (int row = 0; row < board.size(); ++row)
    {
        const auto& rowData = board[row];
        QString rankStr;
        int emptyCount = 0;

        for (int col = 0; col < rowData.size(); ++col)
        {
            if (rowData[col].isEmpty())
            {
                ++emptyCount;
            }
            else
            {
                if (emptyCount > 0)
                {
                    rankStr += QString::number(emptyCount);
                    emptyCount = 0;
                }
                rankStr += rowData[col].toString();
            }
        }

        if (emptyCount > 0)
        {
            rankStr += QString::number(emptyCount);
        }

        ranks << rankStr;
    }

    // Export the side to move and derive the full-move number from the recorded plies.
    const QString sideToMove = isRedTurn ? QStringLiteral("w") : QStringLiteral("b");
    const int fullMove = (historySize / 2) + 1;
    return QString("%1 %2 - - 0 %3").arg(ranks.join("/"), sideToMove).arg(fullMove);
}

bool BoardPositionData::setPositionData(const QString& data, QVector<QVector<Piece>>& board,
                                        bool& isRedTurn)
{
    const QString trimmed = data.trimmed();

    // Standard Xiangqi FEN: 10 '/'-separated ranks, optional active color ("w"/"r"/"b")
    if (trimmed.contains('/'))
    {
        static const QRegularExpression spaceRegex(R"(\s+)");
        const QStringList parts = trimmed.split(spaceRegex, Qt::SkipEmptyParts);
        if (parts.isEmpty())
            return false;

        const QStringList ranks = parts[0].split('/');
        if (ranks.size() != board.size())
        {
            qWarning() << "Invalid number of ranks in FEN:" << ranks.size();
            return false;
        }

        // Replace the entire position so empty squares cannot retain old pieces.
        for (auto& rank : board)
            for (auto& square : rank)
                square = Piece::empty();

        for (int row = 0; row < board.size(); ++row)
        {
            int col = 0;
            for (const QChar ch : ranks[row])
            {
                if (ch.isDigit())
                {
                    int emptyCount = ch.digitValue();
                    for (int i = 0; i < emptyCount && col < 9; ++i)
                    {
                        board[row][col++].setFromString(".");
                    }
                }
                else if (col < 9)
                {
                    board[row][col++].setFromString(QString(ch));
                }
            }
        }

        if (parts.size() >= 2)
        {
            const QString side = parts[1].toLower();
            if (side == "w" || side == "r")
                isRedTurn = true;
            else if (side == "b")
                isRedTurn = false;
        }

        return true;
    }

    // Legacy 10-line space-separated grid format
    QStringList rows = data.split('\n', Qt::SkipEmptyParts);

    if (rows.size() != board.size())
    {
        qWarning() << "Invalid number of rows in position data";
        return false;
    }

    static const QRegularExpression spaceRegex("\\s+");

    for (int row = 0; row < board.size(); ++row)
    {
        QStringList cols = rows[row].split(spaceRegex, Qt::SkipEmptyParts);

        if (cols.size() != board[row].size())
        {
            qWarning() << "Invalid number of columns in row" << row;
            continue;
        }

        for (int col = 0; col < board[row].size(); ++col)
        {
            board[row][col].setFromString(cols[col]);
        }
    }

    return true;
}

QString BoardPositionData::getMoveList(const QList<QString>& gameMoves)
{
    QStringList result;
    for (int i = 0; i < gameMoves.size(); i += 2)
    {
        int moveNumber = (i / 2) + 1;
        QString line = QString("%1. %2").arg(moveNumber).arg(gameMoves[i]);
        if (i + 1 < gameMoves.size())
        {
            line += " " + gameMoves[i + 1];
        }
        result.append(line);
    }
    return result.join("\n");
}

void BoardPositionData::setMoveList(const QString& moveList, QList<QString>& gameMoves,
                                    QVector<QString>& moves)
{
    gameMoves.clear();
    moves.clear();

    // Strip PGN tag lines like [Event "..."] before tokenizing
    QStringList filteredLines;
    const QStringList rawLines = moveList.split('\n', Qt::SkipEmptyParts);
    for (const QString& line : rawLines)
    {
        const QString clean = line.trimmed();
        if (clean.startsWith('[') && clean.endsWith(']'))
        {
            continue;
        }
        filteredLines.append(clean);
    }

    // Parse move tokens while stripping numbering ("1.", "2...") and game result markers
    static const QRegularExpression tokenRegex(R"(\s+)");
    static const QRegularExpression numberPrefixRegex(R"(^\d+\.+)");
    static const QRegularExpression resultRegex(R"(^(1-0|0-1|1/2-1/2|\*)$)");

    const QStringList tokens = filteredLines.join(' ').split(tokenRegex, Qt::SkipEmptyParts);

    for (QString token : tokens)
    {
        token.remove(numberPrefixRegex);
        if (token.isEmpty() || resultRegex.match(token).hasMatch())
        {
            continue;
        }
        gameMoves.append(token);
        moves.append(token);
    }
}

bool BoardPositionData::isValidPositionData(const QString& data)
{
    const QString trimmed = data.trimmed();

    // Check standard Xiangqi FEN (10 ranks separated by '/', each summing to 9 files)
    if (trimmed.contains('/'))
    {
        static const QRegularExpression spaceRegex(R"(\s+)");
        const QStringList parts = trimmed.split(spaceRegex, Qt::SkipEmptyParts);
        if (parts.isEmpty())
            return false;

        const QStringList ranks = parts[0].split('/');
        if (ranks.size() != 10)
            return false;

        static const QString validPieces = QStringLiteral("kKaAbBnNrRcCpP");
        for (const QString& rank : std::as_const(ranks))
        {
            int fileCount = 0;
            for (const QChar ch : rank)
            {
                if (ch.isDigit())
                {
                    int n = ch.digitValue();
                    if (n < 1 || n > 9)
                        return false;
                    fileCount += n;
                }
                else if (validPieces.contains(ch))
                {
                    ++fileCount;
                }
                else
                {
                    return false;
                }
            }
            if (fileCount != 9)
                return false;
        }
        return true;
    }

    // Fallback: legacy 10-line space-separated grid format
    const QStringList rows = data.split('\n', Qt::SkipEmptyParts);
    if (rows.size() != 10)
    {
        return false;
    }

    static const QRegularExpression spaceRegex(R"(\s+)");
    static const QRegularExpression validCellRegex(R"(^[\.kKaAbBnNrRcCpP]$)");

    for (const QString& row : std::as_const(rows))
    {
        const QStringList cols = row.trimmed().split(spaceRegex, Qt::SkipEmptyParts);
        if (cols.size() != 9)
        {
            return false;
        }
        for (const QString& cell : std::as_const(cols))
        {
            if (!validCellRegex.match(cell).hasMatch())
            {
                return false;
            }
        }
    }

    return true;
}

bool BoardPositionData::isValidMoveList(const QString& data)
{
    const QString trimmed = data.trimmed();
    if (trimmed.isEmpty())
    {
        return false;
    }

    // Accept standard Xiangqi move tokens:
    // - UCI/ICCS coordinate moves: e.g. h2e2, b0c2, H2E2
    // - Chinese/WxF notation: e.g. 炮二平五, 马8进7, 卒3进1, P3+1, C2=5, H8-7
    // - Numbered move lines: e.g. "1. h2e2 h9g7"
    static const QRegularExpression uciMoveRegex(R"(^[a-iA-I][0-9][a-iA-I][0-9]$)");
    static const QRegularExpression cnMoveRegex(
        R"(^[帅将仕士相象马馬车車炮砲兵卒前后中][一二三四五六七八九1-9前中后]?[进進退平][一二三四五六七八九1-9]$)");
    static const QRegularExpression wxfMoveRegex(R"(^[a-zA-Z\+\-]{1,2}[1-9][\+\-\.=][1-9]$)");
    static const QRegularExpression numberPrefixRegex(R"(^\d+\.+)");
    static const QRegularExpression resultRegex(R"(^(1-0|0-1|1/2-1/2|\*)$)");
    static const QRegularExpression tokenRegex(R"(\s+)");

    int validMoveCount = 0;
    const QStringList lines = trimmed.split('\n', Qt::SkipEmptyParts);
    for (const QString& line : lines)
    {
        const QString clean = line.trimmed();
        if (clean.isEmpty() || (clean.startsWith('[') && clean.endsWith(']')))
        {
            continue;
        }

        const QStringList tokens = clean.split(tokenRegex, Qt::SkipEmptyParts);
        for (QString token : tokens)
        {
            token.remove(numberPrefixRegex);
            if (token.isEmpty() || resultRegex.match(token).hasMatch())
            {
                continue;
            }
            if (uciMoveRegex.match(token).hasMatch() || cnMoveRegex.match(token).hasMatch() ||
                wxfMoveRegex.match(token).hasMatch())
            {
                ++validMoveCount;
            }
        }
    }

    return validMoveCount > 0;
}

void BoardPositionData::initialPosition(QVector<QVector<Piece>>& board, bool& isRedTurn)
{
    Q_UNUSED(isRedTurn);
    for (auto& rank : board)
        for (auto& square : rank)
            square = Piece::empty();

    static const PieceType backRow[9] = {PieceType::Rook,    PieceType::Knight, PieceType::Bishop,
                                         PieceType::Advisor, PieceType::King,   PieceType::Advisor,
                                         PieceType::Bishop,  PieceType::Knight, PieceType::Rook};

    for (int col = 0; col < 9; ++col)
    {
        board[0][col] = Piece{backRow[col], false}; // Black
        board[9][col] = Piece{backRow[col], true};  // Red
    }

    board[2][1] = board[2][7] = Piece{PieceType::Cannon, false};
    board[7][1] = board[7][7] = Piece{PieceType::Cannon, true};

    for (int i = 0; i < 5; ++i)
    {
        board[3][i * 2] = Piece{PieceType::Pawn, false}; // Black pawns
        board[6][i * 2] = Piece{PieceType::Pawn, true};  // Red pawns
    }
}

bool BoardPositionData::isValidPiece(const QString& piece)
{
    static const QSet<QString> valid = {"車", "马", "馬", "相", "象", "仕", "士", "帥",
                                        "帅", "將", "将", "炮", "砲", "兵", "卒"};
    return valid.contains(piece);
}

bool BoardPositionData::hasOneKingPerSide(const QVector<QVector<Piece>>& board)
{
    int red = 0, black = 0;
    for (const auto& row : board)
        for (const Piece& piece : row)
            if (piece.type == PieceType::King)
                piece.isRed ? ++red : ++black;
    return red == 1 && black == 1;
}

bool BoardPositionData::canPlacePiece(const Piece& piece, int row, int col, QString* errorOut)
{
    if (row < 0 || row >= 10 || col < 0 || col >= 9)
        return false;
    const bool red = piece.isRed;
    const QString side = red ? tr("Red") : tr("Black");
    if (piece.type == PieceType::King)
    {
        const bool valid = col >= 3 && col <= 5 && (red ? row >= 7 : row <= 2);
        if (!valid && errorOut)
            *errorOut = tr("%1 King must stay inside its own palace.").arg(side);
        return valid;
    }
    if (piece.type == PieceType::Advisor)
    {
        const bool valid =
            red ? (((row == 7 || row == 9) && (col == 3 || col == 5)) || (row == 8 && col == 4))
                : (((row == 0 || row == 2) && (col == 3 || col == 5)) || (row == 1 && col == 4));
        if (!valid && errorOut)
            *errorOut =
                tr("%1 Advisor must be placed on one of the 5 diagonal palace points.").arg(side);
        return valid;
    }
    if (piece.type == PieceType::Bishop)
    {
        const bool valid = red ? (((row == 9 || row == 5) && (col == 2 || col == 6)) ||
                                  (row == 7 && (col == 0 || col == 4 || col == 8)))
                               : (((row == 0 || row == 4) && (col == 2 || col == 6)) ||
                                  (row == 2 && (col == 0 || col == 4 || col == 8)));
        if (!valid && errorOut)
            *errorOut = tr("%1 Elephant must stay on its own side and on a valid diagonal square.")
                            .arg(side);
        return valid;
    }
    if (piece.type == PieceType::Pawn)
    {
        const bool ownSide = red ? row >= 5 : row <= 4;
        if (ownSide && ((red ? row > 6 : row < 3) || col % 2 != 0))
        {
            if (errorOut)
                *errorOut = tr("%1 Pawn on its own side cannot be behind its starting rank or off "
                               "its starting file.")
                                .arg(side);
            return false;
        }
    }
    return true;
}

BoardEditResult BoardPositionData::click(QVector<QVector<Piece>>& board, Piece& pending, int row,
                                         int col, bool remove)
{
    if (row < 0 || row >= board.size() || col < 0 || col >= board[row].size())
        return {};
    Piece& square = board[row][col];
    if (remove)
    {
        if (square.isEmpty() || square.type == PieceType::King)
            return {};
        square = Piece::empty();
        return {true, {}, {}};
    }
    if (!pending.isEmpty())
    {
        QString error;
        if (!canPlacePiece(pending, row, col, &error))
            return {false, {}, error};
        square = pending;
        pending = Piece::empty();
        return {true, QStringLiteral("move"), {}};
    }
    if (!square.isEmpty() && square.type != PieceType::King)
    {
        pending = square;
        square = Piece::empty();
        return {true, QStringLiteral("pick"), {}};
    }
    return {};
}

void BoardPositionData::kingsOnly(QVector<QVector<Piece>>& board)
{
    for (auto& row : board)
        for (auto& piece : row)
            piece = Piece::empty();
    board[0][3] = Piece{PieceType::King, false};
    board[9][4] = Piece{PieceType::King, true};
}

void BoardPositionData::resetSelection(Piece& pendingPiece)
{
    pendingPiece = Piece::empty();
}
