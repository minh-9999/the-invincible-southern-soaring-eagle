#include "BoardGameIO.h"
#include "BoardGameIO_internal.h"
#include "BoardMoveLogic.h"
#include <QDateTime>
#include <QDebug>
#include <QFile>
#include <QFileInfo>
#include <QRegularExpression>
#include <QStringConverter>
#include <QTextStream>
#include <QXmlStreamReader>
#include <QXmlStreamWriter>
#include <algorithm>
#include <functional>

#ifdef Q_OS_WIN
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#endif

using namespace BoardGameIOInternal;

bool BoardGameText::loadMoves(const QString& fileName, QVector<QString>& moves)
{
    QFile file(fileName);
    if (!file.open(QIODevice::ReadOnly | QIODevice::Text))
    {
        qWarning() << "Could not open game file:" << fileName << file.errorString();
        return false;
    }

    QTextStream in(&file);
    moves.clear();
    constexpr int maximumMoveCount = 100000;

    while (!in.atEnd())
    {
        QString line = in.readLine().trimmed();

        // Ignore metadata
        if (line.startsWith("title=") || line.startsWith("event=") || line.contains('='))
            continue;
        if (line.isEmpty())
            continue;

        // Example: "1. 炮二平五 马８进７"
        static const QRegularExpression re(R"((\d+)\.\s+(\S+)\s+(\S+))");
        QRegularExpressionMatch match = re.match(line);

        if (match.hasMatch())
        {
            QString redMove = match.captured(2);
            QString blackMove = match.captured(3);
            moves.append(redMove);
            moves.append(blackMove);
            if (moves.size() > maximumMoveCount)
            {
                moves.clear();
                qWarning() << "Game file exceeds the move limit:" << fileName;
                return false;
            }
        }
    }

    if (moves.isEmpty())
    {
        qWarning() << "No readable move records found in file:" << fileName;
        return false;
    }
    qDebug() << "Loaded move text file:" << fileName << "moves:" << moves.size();
    return true;
}

QVector<QVector<Piece>> BoardGameIOInternal::standardXiangqiBoard()
{
    QVector<QVector<Piece>> board(10, QVector<Piece>(9));
    const PieceType backRank[] = {PieceType::Rook,    PieceType::Knight, PieceType::Bishop,
                                  PieceType::Advisor, PieceType::King,   PieceType::Advisor,
                                  PieceType::Bishop,  PieceType::Knight, PieceType::Rook};
    for (int col = 0; col < 9; ++col)
    {
        board[0][col] = Piece{backRank[col], false};
        board[9][col] = Piece{backRank[col], true};
    }
    for (int col : {1, 7})
    {
        board[2][col] = Piece{PieceType::Cannon, false};
        board[7][col] = Piece{PieceType::Cannon, true};
    }
    for (int col : {0, 2, 4, 6, 8})
    {
        board[3][col] = Piece{PieceType::Pawn, false};
        board[6][col] = Piece{PieceType::Pawn, true};
    }
    return board;
}

bool BoardGameIOInternal::isStandardXiangqiBoard(const QVector<QVector<Piece>>& board)
{
    const auto expected = standardXiangqiBoard();
    if (board.size() != expected.size())
        return false;
    for (int row = 0; row < expected.size(); ++row)
    {
        if (board[row].size() != expected[row].size())
            return false;
        for (int col = 0; col < expected[row].size(); ++col)
            if (board[row][col].toString() != expected[row][col].toString())
                return false;
    }
    return true;
}

QString BoardGameIOInternal::boardToFen(const QVector<QVector<Piece>>& board, bool redToMove)
{
    QStringList ranks;
    for (const auto& row : board)
    {
        QString rank;
        int empty = 0;
        for (const Piece& piece : row)
        {
            if (piece.isEmpty())
            {
                ++empty;
                continue;
            }
            if (empty > 0)
            {
                rank += QString::number(empty);
                empty = 0;
            }
            rank += piece.toString();
        }
        if (empty > 0)
            rank += QString::number(empty);
        ranks.append(rank);
    }
    return ranks.join('/') +
           (redToMove ? QStringLiteral(" w - - 0 1") : QStringLiteral(" b - - 0 1"));
}

static int xiangqiNotationNumber(QChar ch)
{
    const int digit = ch.digitValue();
    if (digit >= 1 && digit <= 9)
        return digit;
    static const QString chineseDigits = QStringLiteral("一二三四五六七八九");
    const int index = chineseDigits.indexOf(ch);
    return index < 0 ? 0 : index + 1;
}

static PieceType xiangqiNotationPiece(QChar ch)
{
    switch (ch.unicode())
    {
    case u'帅':
    case u'將':
    case u'将':
        return PieceType::King;
    case u'仕':
    case u'士':
        return PieceType::Advisor;
    case u'相':
    case u'象':
        return PieceType::Bishop;
    case u'马':
    case u'馬':
        return PieceType::Knight;
    case u'车':
    case u'車':
        return PieceType::Rook;
    case u'炮':
    case u'砲':
        return PieceType::Cannon;
    case u'兵':
    case u'卒':
        return PieceType::Pawn;
    default:
        return PieceType::None;
    }
}

QString BoardGameIOInternal::xiangqiNotationToIccs(const QString& token,
                                                   const QVector<QVector<Piece>>& board,
                                                   bool redToMove)
{
    if (token.size() != 4 || board.size() != 10)
        return {};
    for (const auto& row : board)
        if (row.size() != 9)
            return {};

    const bool hasPrefix =
        token.at(0) == QChar(u'前') || token.at(0) == QChar(u'中') || token.at(0) == QChar(u'后');
    const int pieceIndex = hasPrefix ? 1 : 0;
    const PieceType wantedType = xiangqiNotationPiece(token.at(pieceIndex));
    const int sourceFileNumber = hasPrefix ? 0 : xiangqiNotationNumber(token.at(1));
    if (wantedType == PieceType::None || (hasPrefix == false && sourceFileNumber == 0))
        return {};

    const QChar moveAction = token.at(token.size() - 2);
    const int destination = xiangqiNotationNumber(token.back());
    if (destination == 0 || (moveAction != QChar(u'进') && moveAction != QChar(u'進') &&
                             moveAction != QChar(u'退') && moveAction != QChar(u'平')))
        return {};

    const bool horizontalMove = moveAction == QChar(u'平');
    for (int fromRow = 0; fromRow < 10; ++fromRow)
    {
        for (int fromCol = 0; fromCol < 9; ++fromCol)
        {
            const Piece& moving = board[fromRow][fromCol];
            if (moving.isEmpty() || moving.type != wantedType || moving.isRed != redToMove)
                continue;
            const int sideFile = moving.isRed ? 9 - fromCol : fromCol + 1;
            if (!hasPrefix && sideFile != sourceFileNumber)
                continue;
            if (hasPrefix)
            {
                QVector<int> samePieceRows;
                for (int row = 0; row < 10; ++row)
                    if (board[row][fromCol].type == wantedType &&
                        board[row][fromCol].isRed == redToMove)
                        samePieceRows.append(row);
                if (moving.isRed)
                    std::sort(samePieceRows.begin(), samePieceRows.end());
                else
                    std::sort(samePieceRows.begin(), samePieceRows.end(), std::greater<int>());
                const int position = samePieceRows.indexOf(fromRow);
                const QChar prefix = token.at(0);
                if (samePieceRows.size() < 2 || (prefix == QChar(u'前') && position != 0) ||
                    (prefix == QChar(u'后') && position != samePieceRows.size() - 1) ||
                    (prefix == QChar(u'中') &&
                     (position == 0 || position == samePieceRows.size() - 1)))
                    continue;
            }

            const BoardMoveValidation validation(board);
            const auto validMoves = validation.getValidMovesForPiece(fromRow, fromCol);
            for (const QPoint& to : validMoves)
            {
                const bool forward = moving.isRed ? to.y() < fromRow : to.y() > fromRow;
                const QChar expectedAction = fromRow == to.y() ? QChar(u'平')
                                             : forward         ? QChar(u'进')
                                                               : QChar(u'退');
                if ((expectedAction == QChar(u'进') && moveAction != QChar(u'进') &&
                     moveAction != QChar(u'進')) ||
                    (expectedAction != QChar(u'进') && moveAction != expectedAction))
                    continue;

                const int targetFile = moving.isRed ? 9 - to.x() : to.x() + 1;
                const bool diagonalPiece = wantedType == PieceType::Knight ||
                                           wantedType == PieceType::Bishop ||
                                           wantedType == PieceType::Advisor;
                const int expectedDestination =
                    horizontalMove || diagonalPiece ? targetFile : qAbs(to.y() - fromRow);
                if (expectedDestination != destination)
                    continue;

                return QString(QChar(QLatin1Char('a').unicode() + fromCol)) +
                       QString::number(9 - fromRow) + QChar(QLatin1Char('a').unicode() + to.x()) +
                       QString::number(9 - to.y());
            }
        }
    }
    return {};
}

bool BoardGameIOInternal::validIccsMoves(const BoardGameExportData& game)
{
    static const QRegularExpression iccsPattern(QStringLiteral("^[a-i][0-9][a-i][0-9]$"));
    if (game.startingBoard.size() != 10)
        return false;
    for (const auto& row : game.startingBoard)
        if (row.size() != 9)
            return false;
    for (const QString& move : game.moves)
        if (!iccsPattern.match(move).hasMatch())
            return false;
    return true;
}

void BoardGameIOInternal::writeLittleEndian(QByteArray& data, int offset, quint32 value,
                                            int byteCount)
{
    for (int byte = 0; byte < byteCount; ++byte)
        data[offset + byte] = static_cast<char>((value >> (byte * 8)) & 0xff);
}

bool BoardGameFileLoader::loadPGN(const QString& filePath, QString* errorOut)
{
    QFile file(filePath);
    if (!file.open(QIODevice::ReadOnly | QIODevice::Text))
    {
        if (errorOut)
            *errorOut = "Failed to open PGN file.";
        return false;
    }

    QTextStream in(&file);
    QString pgnData = in.readAll();
    file.close();

    qDebug() << "[PGN] Loaded content:" << pgnData.left(200);

    return true;
}

bool BoardGameFileLoader::loadXQF(const QString& filePath, QString* errorOut)
{
    QFile file(filePath);
    if (!file.open(QIODevice::ReadOnly))
    {
        if (errorOut)
            *errorOut = "Failed to open XQF file.";
        return false;
    }

    QByteArray data = file.readAll();
    file.close();

    qDebug() << "[XQF] Loaded binary size:" << data.size();

    return true;
}

bool BoardGameFileLoader::loadCHE(const QString& filePath, QString* errorOut)
{
    CbrGameData game;
    return BoardGameText::loadChe(filePath, game, errorOut);
}

bool BoardGameFileLoader::loadMXQ(const QString& filePath, QString* errorOut)
{
    QFile file(filePath);
    if (!file.open(QIODevice::ReadOnly))
    {
        if (errorOut)
            *errorOut = "Failed to open MXQ file.";
        return false;
    }

    QByteArray data = file.readAll();
    file.close();

    qDebug() << "[MXQ] Loaded binary size:" << data.size();

    return true;
}
