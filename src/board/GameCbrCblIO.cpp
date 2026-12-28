#include "BoardGameIO.h"
#include "BoardGameIO_internal.h"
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

#ifdef Q_OS_WIN
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#endif

using namespace BoardGameIOInternal;

static QString readUtf16LeField(const QByteArray& data, int offset, int byteLength)
{
    QString value;
    if (offset < 0 || byteLength <= 0 || offset >= data.size())
        return value;
    const int end = qMin(data.size(), offset + byteLength);
    for (int i = offset; i + 1 < end; i += 2)
    {
        const ushort codeUnit =
            static_cast<unsigned char>(data.at(i)) |
            (static_cast<ushort>(static_cast<unsigned char>(data.at(i + 1))) << 8);
        if (codeUnit == 0)
            break;
        value.append(QChar(codeUnit));
    }
    return value.trimmed();
}

static bool parseCbrData(const QByteArray& data, CbrGameData& game, QString* errorOut,
                         bool recoverCblCommentMoves = false)
{
    auto fail = [errorOut](const QString& message)
    {
        if (errorOut)
            *errorOut = message;
        return false;
    };

    static const QByteArray signature("CCBridge Record", 15);
    if (data.size() < 20 || data.left(signature.size()) != signature)
        return fail(QObject::tr("This is not a supported CCBridge CBR record."));

    const int version = static_cast<unsigned char>(data.at(19));
    // qDebug() << "CBR parse header: bytes:" << data.size() << "version:" << version;

    if (version != 1 && version != 2)
        return fail(
            QObject::tr("This CBR version is not supported (supported versions: 1 and 2)."));

    const int positionOffset = version == 1 ? 1856 : 2112;
    const int nodesOffset = positionOffset + 102;
    if (data.size() < nodesOffset)
        return fail(QObject::tr("The CBR file is truncated before its board position."));

    static const char pieceSymbols[] = "*****************RNBAKCP*********rnbakcp";
    CbrGameData parsed;
    const int metadataOffset = version == 1 ? 52 : 180;
    const int dateOffset = version == 1 ? 756 : 884;
    const int eventOffset = version == 1 ? 820 : 948;
    const int redPlayerOffset = version == 1 ? 948 : 1076;
    const int blackPlayerOffset = version == 1 ? 1172 : 1300;
    parsed.title = readUtf16LeField(data, metadataOffset, 256);
    parsed.date = readUtf16LeField(data, dateOffset, 128);
    parsed.event = readUtf16LeField(data, eventOffset, 128);
    parsed.redPlayer = readUtf16LeField(data, redPlayerOffset, 128);
    parsed.blackPlayer = readUtf16LeField(data, blackPlayerOffset, 128);
    parsed.startingBoard.resize(10, QVector<Piece>(9));
    bool hasAnyPiece = false;

    for (int index = 0; index < 90; ++index)
    {
        const int code = static_cast<unsigned char>(data.at(positionOffset + 8 + index));
        const QChar symbol = code < static_cast<int>(sizeof(pieceSymbols) - 1)
                                 ? QChar::fromLatin1(pieceSymbols[code])
                                 : QLatin1Char('*');
        if (symbol != QLatin1Char('*'))
        {
            parsed.startingBoard[index / 9][index % 9].setFromString(QString(symbol));
            hasAnyPiece = true;
        }
    }
    if (!hasAnyPiece)
        return fail(QObject::tr("The CBR file does not contain a readable board position."));
    int pieceCount = 0;

    for (const auto& row : std::as_const(parsed.startingBoard))
        pieceCount += static_cast<int>(std::count_if(
            row.cbegin(), row.cend(), [](const Piece& piece) { return !piece.isEmpty(); }));
    /*
    qDebug() << "CBR parsed start position: version:" << version
             << "pieceCount:" << pieceCount;
    */

    parsed.redToMove = static_cast<unsigned char>(data.at(positionOffset)) != 2;

    QVector<CbrGameData::MoveNode> nodes(1); // Synthetic root; stored child order is significant.
    QVector<int> variationParents;
    int parentIndex = 0;
    int offset = nodesOffset;
    bool rootCommentSeen = false;
    bool truncatedAtInvalidCoordinate = false;
    int invalidSource = -1;
    int invalidDestination = -1;

    auto byteAt = [&data](int index)
    {
        return static_cast<unsigned char>(data.at(index));
    };
    while (offset + 4 <= data.size())
    {
        // Bound malformed input so a corrupt file cannot grow the move tree without limit.
        if (nodes.size() >= 100000)
            return fail(QObject::tr("The CBR record has too many move nodes."));

        const int flags = byteAt(offset);
        const int source = byteAt(offset + 2);
        const int destination = byteAt(offset + 3);
        if (flags > 7 || (source == destination && rootCommentSeen))
            break;

        const bool hasNext = (flags & 1) == 0;
        const bool hasVariation = (flags & 2) != 0;
        const bool hasComment = (flags & 4) != 0;
        int recordLength = 4;
        QString comment;
        if (hasComment)
        {
            if (offset + 8 > data.size())
                return fail(QObject::tr("The CBR file contains a truncated comment record."));
            quint32 commentBytes = 0;
            for (int byte = 0; byte < 4; ++byte)
                commentBytes |= static_cast<quint32>(byteAt(offset + 4 + byte)) << (byte * 8);
            if (commentBytes > static_cast<quint32>(data.size() - offset - 8))
                return fail(QObject::tr("The CBR file contains an invalid comment length."));
            recordLength = 8 + static_cast<int>(commentBytes);
            comment = readUtf16LeField(data, offset + 8, static_cast<int>(commentBytes));
        }

        if (source == destination)
        {
            rootCommentSeen = true;
            parsed.rootComment = comment;
            if (!hasNext)
                break;
            offset += recordLength;
            continue;
        }

        QString move;
        if (version == 1)
        {
            if (source >= 160 || destination >= 160 || source / 16 >= 9 || destination / 16 >= 9 ||
                source % 16 >= 10 || destination % 16 >= 10)
            {
                if (!recoverCblCommentMoves)
                    return fail(QObject::tr("The CBR file contains an invalid move coordinate."));
                truncatedAtInvalidCoordinate = true;
                invalidSource = source;
                invalidDestination = destination;
                break;
            }
            const QChar fromFile('a' + source / 16);
            const QChar toFile('a' + destination / 16);
            const QChar fromRank('0' + source % 16);
            const QChar toRank('0' + destination % 16);
            move = QString(QChar('i' - (fromFile.unicode() - 'a'))) +
                   QString(QChar('9' - (fromRank.unicode() - '0'))) +
                   QString(QChar('i' - (toFile.unicode() - 'a'))) +
                   QString(QChar('9' - (toRank.unicode() - '0')));
        }
        else
        {
            if (source >= 90 || destination >= 90)
            {
                if (!recoverCblCommentMoves)
                    return fail(QObject::tr("The CBR file contains an invalid move coordinate."));
                truncatedAtInvalidCoordinate = true;
                invalidSource = source;
                invalidDestination = destination;
                break;
            }
            move = QString(QChar('a' + source % 9)) + QString(QChar('9' - source / 9)) +
                   QString(QChar('a' + destination % 9)) + QString(QChar('9' - destination / 9));
        }

        const int nodeIndex = nodes.size();
        nodes.append(CbrGameData::MoveNode{move, comment, {}});
        nodes[parentIndex].children.append(nodeIndex);
        if (hasNext)
        {
            if (hasVariation)
                variationParents.append(parentIndex);
            parentIndex = nodeIndex;
        }
        else if (!hasVariation && !variationParents.isEmpty())
        {
            parentIndex = variationParents.takeLast();
        }

        offset += recordLength;
    }

    int node = nodes[0].children.isEmpty() ? -1 : nodes[0].children.first();
    while (node >= 0)
    {
        parsed.mainLineMoves.append(nodes[node].move);
        parsed.mainLineComments.append(nodes[node].comment);
        node = nodes[node].children.isEmpty() ? -1 : nodes[node].children.first();
    }

    // Some CBL puzzle records store the solution as numbered Chinese notation
    // in the root comment instead of encoding it as CBR move nodes. Recover
    // that line only when every notation token can be resolved legally from
    // the preceding position; keep the original root comment as metadata.
    if (recoverCblCommentMoves && parsed.mainLineMoves.isEmpty() && !parsed.rootComment.isEmpty())
    {
        const QStringList solution =
            parseCblRootCommentMoves(parsed.rootComment, parsed.startingBoard, parsed.redToMove);
        int parent = 0;
        for (const QString& move : solution)
        {
            const int child = nodes.size();
            nodes.append(CbrGameData::MoveNode{move, QString(), {}});
            nodes[parent].children.append(child);
            parsed.mainLineMoves.append(move);
            parsed.mainLineComments.append(QString());
            parent = child;
        }
        parsed.rootCommentParsedAsMoves = !solution.isEmpty();

        /*
        if (parsed.rootCommentParsedAsMoves)
            qDebug() << "Recovered CBL solution from root comment:" << parsed.title
                     << "moves:" << solution.size();
        */
    }

    parsed.moveTreeNodes = std::move(nodes);
    if (truncatedAtInvalidCoordinate)
        parsed.readWarning =
            QObject::tr("Move tree stopped at invalid coordinate %1 -> %2 (record byte offset %3).")
                .arg(invalidSource)
                .arg(invalidDestination)
                .arg(offset);

    /*
    qDebug() << "CBR parsed main line: nodes:" << nodes.size()
             << "moves:" << parsed.mainLineMoves.size() << "rootComment:" <<
    !parsed.rootComment.isEmpty();
    */

    game = std::move(parsed);
    if (errorOut)
        *errorOut = game.readWarning;
    return true;
}

bool BoardGameText::loadCbr(const QString& fileName, CbrGameData& game, QString* errorOut)
{
    QFile file(fileName);
    if (!file.open(QIODevice::ReadOnly))
    {
        const QString error =
            QObject::tr("Could not open the CBR file: %1").arg(file.errorString());
        if (errorOut)
            *errorOut = error;
        qWarning() << error << fileName;
        return false;
    }
    constexpr qint64 maximumInputBytes = 256ll * 1024 * 1024;
    if (file.size() < 0 || file.size() > maximumInputBytes)
    {
        const QString error = QObject::tr("The CBR file is too large to read safely.");
        if (errorOut)
            *errorOut = error;
        qWarning() << error << fileName << "bytes:" << file.size();
        return false;
    }

    const QByteArray data = file.readAll();
    if (file.error() != QFileDevice::NoError)
    {
        const QString error =
            QObject::tr("Failed while reading the CBR file: %1").arg(file.errorString());
        if (errorOut)
            *errorOut = error;
        qWarning() << error << fileName;
        return false;
    }
    QString parseError;
    if (!parseCbrData(data, game, &parseError))
    {
        if (errorOut)
            *errorOut = parseError;
        qWarning() << "CBR read failed:" << fileName << parseError;
        return false;
    }
    if (errorOut)
        errorOut->clear();
    qDebug() << "Loaded CBR record:" << fileName << "title:" << game.title
             << "moves:" << game.mainLineMoves.size();
    return true;
}

bool BoardGameText::loadCbl(const QString& fileName, QVector<CbrGameData>& games, QString* errorOut)
{
    QFile file(fileName);
    if (!file.open(QIODevice::ReadOnly))
    {
        const QString error =
            QObject::tr("Could not open the CBL library: %1").arg(file.errorString());
        if (errorOut)
            *errorOut = error;
        qWarning() << error << fileName;
        return false;
    }

    constexpr qint64 maximumInputBytes = 256ll * 1024 * 1024;
    if (file.size() < 0 || file.size() > maximumInputBytes)
    {
        const QString error = QObject::tr("The CBL library is too large to read safely.");
        if (errorOut)
            *errorOut = error;
        qWarning() << error << fileName << "bytes:" << file.size();
        return false;
    }

    const QByteArray data = file.readAll();
    if (file.error() != QFileDevice::NoError)
    {
        const QString error =
            QObject::tr("Failed while reading the CBL library: %1").arg(file.errorString());
        if (errorOut)
            *errorOut = error;
        qWarning() << error << fileName;
        return false;
    }
    static const QByteArray librarySignature("CCBridgeLibrary", 15);
    static const QByteArray recordSignature("CCBridge Record", 15);
    if (data.size() < 20 || data.left(librarySignature.size()) != librarySignature)
    {
        const QString error = QObject::tr("This is not a CCBridge CBL library.");
        if (errorOut)
            *errorOut = error;
        qWarning() << "CBL read failed:" << fileName << error;
        return false;
    }

    QVector<CbrGameData> parsedGames;
    int recordCount = 0;
    int skippedCount = 0;
    int boardlessRecordCount = 0;
    int invalidRecordCount = 0;
    int partiallyReadRecordCount = 0;
    QString firstRecordError;
    QString firstPartialRecordTitle;
    QString firstPartialRecordWarning;
    constexpr int maximumLibraryGames = 20000;
    bool reachedGameLimit = false;
    int recordStart = data.indexOf(recordSignature);
    while (recordStart >= 0)
    {
        if (parsedGames.size() >= maximumLibraryGames)
        {
            reachedGameLimit = true;
            break;
        }
        ++recordCount;
        const int nextRecord = data.indexOf(recordSignature, recordStart + recordSignature.size());
        const int recordEnd = nextRecord >= 0 ? nextRecord : data.size();
        CbrGameData game;
        QString recordError;
        if (parseCbrData(data.mid(recordStart, recordEnd - recordStart), game, &recordError, true))
        {
            if (game.title.isEmpty())
                game.title = QObject::tr("Game %1").arg(parsedGames.size() + 1);
            if (!game.readWarning.isEmpty())
            {
                ++partiallyReadRecordCount;
                if (firstPartialRecordWarning.isEmpty())
                {
                    firstPartialRecordTitle = game.title;
                    firstPartialRecordWarning = game.readWarning;
                }
            }
            parsedGames.append(std::move(game));
        }
        else
        {
            ++skippedCount;
            if (recordError ==
                QObject::tr("The CBR file does not contain a readable board position."))
                ++boardlessRecordCount;
            else
                ++invalidRecordCount;
            if (firstRecordError.isEmpty())
                firstRecordError = recordError;
        }
        recordStart = nextRecord;
    }

    if (parsedGames.isEmpty())
    {
        const QString error =
            QObject::tr("No readable game records were found in this CBL library.");
        if (errorOut)
            *errorOut = error;
        qWarning() << "CBL read failed:" << fileName << error << "record signatures:" << recordCount
                   << "first record error:" << firstRecordError;
        return false;
    }

    games = std::move(parsedGames);
    if (errorOut)
        errorOut->clear();
    if (partiallyReadRecordCount > 0)
        qWarning() << "Some CBL records were partially read:" << fileName
                   << "partial:" << partiallyReadRecordCount
                   << "first title:" << firstPartialRecordTitle
                   << "first record detail:" << firstPartialRecordWarning;
    if (invalidRecordCount > 0)
        qWarning() << "Some CBL records could not be read:" << fileName << "loaded:" << games.size()
                   << "skipped:" << skippedCount << "first record error:" << firstRecordError;
    else if (boardlessRecordCount > 0)
        qInfo() << "Ignored CBL entries without board positions (book text/section records):"
                << fileName << "entries:" << boardlessRecordCount
                << "games loaded:" << games.size();
    if (reachedGameLimit)
        qWarning() << "CBL library was truncated at the game limit:" << fileName
                   << "limit:" << maximumLibraryGames;
    qDebug() << "Loaded CBL library:" << fileName << "games:" << games.size()
             << "record signatures:" << recordCount;
    return true;
}

QStringList BoardGameIOInternal::parseCblRootCommentMoves(
    const QString& comment, const QVector<QVector<Piece>>& startingBoard, bool redToMove)
{
    static const QRegularExpression tokenSplit(QStringLiteral("\\s+"));
    static const QRegularExpression moveNumber(QStringLiteral("^[0-9０-９]+[.．](?:[.．][.．])?"));
    static const QRegularExpression notation(
        QStringLiteral("^(?:[前中后])?[帅將将仕士相象马馬车車炮砲兵卒][一二三四五六七八九1-9]?["
                       "进進退平][一二三四五六七八九1-9]$"));
    static const QRegularExpression iccs(QStringLiteral("^[a-i][0-9][a-i][0-9]$"));

    QStringList tokens;
    const QList<QString> splitTokens = comment.split(tokenSplit, Qt::SkipEmptyParts);
    for (QString token : splitTokens)
    {
        token.remove(moveNumber);
        while (!token.isEmpty() && QStringLiteral("。，；!?！？").contains(token.back()))
            token.chop(1);
        if (notation.match(token).hasMatch())
            tokens.append(token);
    }
    if (tokens.isEmpty() || tokens.size() > 2048 || startingBoard.size() != 10)
        return {};

    QVector<QVector<Piece>> board = startingBoard;
    for (const auto& row : board)
        if (row.size() != 9)
            return {};

    QStringList moves;
    moves.reserve(tokens.size());
    for (const QString& token : tokens)
    {
        const QString move = xiangqiNotationToIccs(token, board, redToMove);
        if (!iccs.match(move).hasMatch())
            return {};
        const int fromCol = move.at(0).unicode() - QLatin1Char('a').unicode();
        const int fromRow = 9 - move.at(1).digitValue();
        const int toCol = move.at(2).unicode() - QLatin1Char('a').unicode();
        const int toRow = 9 - move.at(3).digitValue();
        const Piece moving = board[fromRow][fromCol];
        if (moving.isEmpty() || moving.isRed != redToMove)
            return {};
        board[toRow][toCol] = moving;
        board[fromRow][fromCol] = Piece::empty();
        moves.append(move);
        redToMove = !redToMove;
    }
    return moves;
}

bool BoardGameText::saveCbr(const QString& fileName, const BoardGameExportData& game,
                            QString* errorOut)
{
    if (!validIccsMoves(game) || game.moves.isEmpty())
    {
        if (errorOut)
            *errorOut = game.moves.isEmpty()
                            ? QObject::tr("CBR export requires at least one ICCS move.")
                            : QObject::tr("The board or move list cannot be represented as CBR.");
        return false;
    }
    // CCBridge CBR v2 stores a fixed-size header and board block before its move records.
    constexpr int boardOffset = 2112;
    constexpr int nodesOffset = boardOffset + 102;
    QByteArray data(nodesOffset, '\0');
    data.replace(0, 15, QByteArray("CCBridge Record", 15));
    data[19] = static_cast<char>(2);
    data[boardOffset] = static_cast<char>(game.redToMove ? 1 : 2);
    writeLittleEndian(data, boardOffset + 4, static_cast<quint32>(game.moves.size() / 2 + 1), 2);
    for (int byte = 0; byte < 4; ++byte)
        data[boardOffset + 98 + byte] = static_cast<char>(0xff);

    static const QByteArray pieceCodes("*****************RNBAKCP*********rnbakcp", 40);
    for (int row = 0; row < 10; ++row)
    {
        for (int col = 0; col < 9; ++col)
        {
            const Piece& piece = game.startingBoard[row][col];
            const int index = row * 9 + col;
            if (piece.isEmpty())
            {
                data[boardOffset + 8 + index] = 0;
                continue;
            }
            const QByteArray symbol = piece.toString().toLatin1();
            const int code = pieceCodes.indexOf(symbol.isEmpty() ? '\0' : symbol.at(0));
            if (code < 0)
            {
                if (errorOut)
                    *errorOut = QObject::tr("The board contains a piece unsupported by CBR.");
                return false;
            }
            data[boardOffset + 8 + index] = static_cast<char>(code);
        }
    }

    for (int i = 0; i < game.moves.size(); ++i)
    {
        const QString& move = game.moves.at(i);
        const int fromCol = move.at(0).unicode() - QLatin1Char('a').unicode();
        const int fromRow = 9 - move.at(1).digitValue();
        const int toCol = move.at(2).unicode() - QLatin1Char('a').unicode();
        const int toRow = 9 - move.at(3).digitValue();
        const int offset = nodesOffset + i * 4;
        data.append(QByteArray(4, '\0'));
        data[offset] = static_cast<char>(i + 1 == game.moves.size() ? 1 : 0);
        data[offset + 2] = static_cast<char>(fromRow * 9 + fromCol);
        data[offset + 3] = static_cast<char>(toRow * 9 + toCol);
    }
    QFile file(fileName);
    if (!file.open(QIODevice::WriteOnly))
    {
        if (errorOut)
            *errorOut = file.errorString();
        qWarning() << "CBR save failed:" << fileName << file.errorString();
        return false;
    }
    if (file.write(data) != data.size() || file.error() != QFileDevice::NoError)
    {
        if (errorOut)
            *errorOut = file.errorString().isEmpty()
                            ? QObject::tr("An error occurred while writing the CBR file.")
                            : file.errorString();
        qWarning() << "CBR write failed:" << fileName << file.errorString();
        return false;
    }
    if (errorOut)
        errorOut->clear();
    qDebug() << "Saved CBR v2 main line:" << fileName << "moves:" << game.moves.size();
    return true;
}
