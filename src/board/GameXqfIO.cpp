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
#include <functional>

#ifdef Q_OS_WIN
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#endif

using namespace BoardGameIOInternal;

bool BoardGameText::saveXqf(const QString& fileName, const BoardGameExportData& game,
                            QString* errorOut)
{
    if (!validIccsMoves(game))
    {
        if (errorOut)
            *errorOut = QObject::tr("The board or move list cannot be represented as XQF.");
        return false;
    }

    // XQF 1.0 uses a 1 KiB header, 32 fixed piece slots, and 8-byte move records.
    QByteArray data(1024, '\0');
    data[0] = 'X';
    data[1] = 'Q';
    data[2] = static_cast<char>(0x0a);

    struct PieceSlot
    {
        PieceType type;
        bool red;
    };
    QVector<PieceSlot> pieceSlots;
    const PieceType sideOrder[] = {PieceType::Rook,    PieceType::Knight, PieceType::Bishop,
                                   PieceType::Advisor, PieceType::King,   PieceType::Advisor,
                                   PieceType::Bishop,  PieceType::Knight, PieceType::Rook};
    for (bool red : {true, false})
    {
        for (PieceType type : sideOrder)
            pieceSlots.append({type, red});
        pieceSlots.append({PieceType::Cannon, red});
        pieceSlots.append({PieceType::Cannon, red});
        for (int pawn = 0; pawn < 5; ++pawn)
            pieceSlots.append({PieceType::Pawn, red});
    }

    bool assigned[10][9] = {};
    for (int slot = 0; slot < pieceSlots.size(); ++slot)
    {
        bool found = false;
        for (int row = 0; row < 10 && !found; ++row)
        {
            for (int col = 0; col < 9; ++col)
            {
                const Piece& piece = game.startingBoard[row][col];
                if (!assigned[row][col] && !piece.isEmpty() &&
                    piece.type == pieceSlots[slot].type && piece.isRed == pieceSlots[slot].red)
                {
                    data[16 + slot] = static_cast<char>(col * 10 + (9 - row));
                    assigned[row][col] = true;
                    found = true;
                    break;
                }
            }
        }
        if (!found)
            data[16 + slot] = static_cast<char>(0xff); // Captured or absent piece.
    }
    for (int row = 0; row < 10; ++row)
    {
        for (int col = 0; col < 9; ++col)
        {
            if (!game.startingBoard[row][col].isEmpty() && !assigned[row][col])
            {
                if (errorOut)
                    *errorOut = QObject::tr("XQF 1.0 cannot store this board's piece counts.");
                return false;
            }
        }
    }

    // Mandatory zero-move record, followed by the main line.
    data.append(char(0x18));
    data.append(char(0x20));
    data.append(char(game.moves.isEmpty() ? 0x00 : 0xf0));
    data.append(char(0xff));
    data.append(QByteArray(4, '\0'));
    for (int i = 0; i < game.moves.size(); ++i)
    {
        const QString& move = game.moves.at(i);
        const int fromX = move.at(0).unicode() - QLatin1Char('a').unicode();
        const int fromY = move.at(1).digitValue();
        const int toX = move.at(2).unicode() - QLatin1Char('a').unicode();
        const int toY = move.at(3).digitValue();
        data.append(static_cast<char>(fromX * 10 + fromY + 24));
        data.append(static_cast<char>(toX * 10 + toY + 32));
        data.append(static_cast<char>(i + 1 == game.moves.size() ? 0x00 : 0xf0));
        data.append(char(0));
        data.append(QByteArray(4, '\0'));
    }

    QFile file(fileName);
    if (!file.open(QIODevice::WriteOnly))
    {
        if (errorOut)
            *errorOut = file.errorString();
        qWarning() << "XQF save failed:" << fileName << file.errorString();
        return false;
    }
    if (file.write(data) != data.size() || file.error() != QFileDevice::NoError)
    {
        if (errorOut)
            *errorOut = file.errorString().isEmpty()
                            ? QObject::tr("An error occurred while writing the XQF file.")
                            : file.errorString();
        qWarning() << "XQF write failed:" << fileName << file.errorString();
        return false;
    }
    if (errorOut)
        errorOut->clear();
    qDebug() << "Saved XQF 1.0 main line:" << fileName << "moves:" << game.moves.size();
    return true;
}

bool BoardGameText::loadXqf(const QString& fileName, CbrGameData& game, QString* errorOut)
{
    auto fail = [errorOut](const QString& message)
    {
        if (errorOut)
            *errorOut = message;
        return false;
    };

    QFile file(fileName);
    if (!file.open(QIODevice::ReadOnly))
        return fail(QObject::tr("Could not open the XQF file: %1").arg(file.errorString()));

    constexpr qint64 maximumXqfBytes = 64ll * 1024 * 1024;
    if (file.size() < 1024 || file.size() > maximumXqfBytes)
        return fail(QObject::tr("The XQF file is invalid or too large."));

    const QByteArray data = file.readAll();
    if (data.size() < 1024 || data.at(0) != 'X' || data.at(1) != 'Q')
        return fail(QObject::tr("This is not a valid XQF file."));

    const int version = static_cast<unsigned char>(data.at(2));
    const auto byteAt = [&data](int index)
    {
        return static_cast<quint8>(data.at(index));
    };
    const int keyMask = byteAt(3);
    const int keySum = byteAt(12);
    const int keyXyp = byteAt(13);
    const int keyXyf = byteAt(14);
    const int keyXyt = byteAt(15);

    // XQStudio's XQF 1.1+ stores encrypted piece coordinates and move records.
    // The four derived keys and 32-byte watermark mask follow its XQFileRW reader.
    int keyPos = 0;
    int keyFrom = 0;
    int keyTo = 0;
    quint32 keyRemark = 0;
    std::array<quint8, 32> streamKey{};
    if (version > 10)
    {
        const auto positionKey = [](int key)
        {
            return static_cast<quint8>(((key * key * 54 + 221) * key) & 0xff);
        };
        keyPos = positionKey(keyXyp);
        // XQStudio derives the move keys from the polynomial factor times the
        // previous key. Unlike keyPos, these two expressions do not multiply
        // by keyXyf/keyXyt themselves.
        keyFrom = ((keyXyf * keyXyf * 54 + 221) * keyPos) & 0xff;
        keyTo = ((keyXyt * keyXyt * 54 + 221) * keyFrom) & 0xff;
        keyRemark = static_cast<quint32>(((keySum * 256 + keyXyp) % 32000) + 767);
        const int ors[] = {byteAt(8), byteAt(9), byteAt(10), byteAt(11)};
        const int bases[] = {keySum, keyXyp, keyXyf, keyXyt};
        constexpr char watermark[] = "[(C) Copyright Mr. Dong Shiwei.]";
        for (int i = 0; i < 32; ++i)
            streamKey[i] =
                static_cast<quint8>(((bases[i % 4] & keyMask) | ors[i % 4]) & watermark[i]);
    }
    qDebug() << "XQF header:" << fileName << "version:" << version << "bytes:" << data.size()
             << "whoPlays:" << byteAt(50) << "startStep:" << (byteAt(48) | (byteAt(49) << 8))
             << "positionKeys:" << keyPos << "moveKeys:" << keyFrom << keyTo
             << "remarkKey:" << keyRemark;
    QByteArray records = data.mid(1024);
    if (version > 10)
        for (int i = 0; i < records.size(); ++i)
            records[i] = static_cast<char>(
                (static_cast<quint8>(data.at(1024 + i)) - streamKey[i % 32]) & 0xff);

    CbrGameData parsed;
    parsed.startingBoard.resize(10, QVector<Piece>(9));
    struct PieceSlot
    {
        PieceType type;
        bool red;
    };
    QVector<PieceSlot> pieceSlots;
    const PieceType sideOrder[] = {PieceType::Rook,    PieceType::Knight, PieceType::Bishop,
                                   PieceType::Advisor, PieceType::King,   PieceType::Advisor,
                                   PieceType::Bishop,  PieceType::Knight, PieceType::Rook};
    for (bool red : {true, false})
    {
        for (PieceType type : sideOrder)
            pieceSlots.append({type, red});
        pieceSlots.append({PieceType::Cannon, red});
        pieceSlots.append({PieceType::Cannon, red});
        for (int pawn = 0; pawn < 5; ++pawn)
            pieceSlots.append({PieceType::Pawn, red});
    }

    int placedPieces = 0;
    for (int slot = 0; slot < pieceSlots.size(); ++slot)
    {
        int pieceKey = slot;
        if (version > 11)
            pieceKey = (keyPos + slot + 1) & 31;
        const int rawPos = byteAt(16 + slot);
        const int pos = version > 10 ? ((rawPos - keyPos) & 0xff) : rawPos;
        if (pos == 0xff)
            continue;
        if (pos >= 90)
            continue;
        const int col = pos / 10;
        const int rank = pos % 10;
        if (!parsed.startingBoard[9 - rank][col].isEmpty())
            qWarning() << "XQF duplicate decoded piece square:" << fileName << "slot:" << slot
                       << "pieceKey:" << pieceKey << "position:" << pos;
        parsed.startingBoard[9 - rank][col] =
            Piece{pieceSlots[pieceKey].type, pieceSlots[pieceKey].red};
        ++placedPieces;
    }
    qDebug() << "XQF decoded starting position:" << fileName << "pieces:" << placedPieces;

    // Read main-line 8-byte move records starting after the 1 KiB header.
    auto readLe32 = [&records](int at) -> quint32
    {
        if (at < 0 || at + 4 > records.size())
            return 0;
        return static_cast<quint8>(records[at]) |
               (static_cast<quint32>(static_cast<quint8>(records[at + 1])) << 8) |
               (static_cast<quint32>(static_cast<quint8>(records[at + 2])) << 16) |
               (static_cast<quint32>(static_cast<quint8>(records[at + 3])) << 24);
    };
    int offset = 0;
    bool followMainLine = records.size() >= (version > 10 ? 4 : 8);
    int guard = 0;
    while (followMainLine && offset < records.size() && ++guard < 100000)
    {
        const int minimumRecord = version > 10 ? 4 : 8;
        if (offset + minimumRecord > records.size())
        {
            qWarning() << "XQF truncated move record:" << fileName << "offset:" << offset
                       << "recordBytes:" << records.size();
            break;
        }
        const int flags = static_cast<quint8>(records[offset + 2]);
        int recordSize = minimumRecord;
        int commentSize = 0;
        if (version > 10)
        {
            if (flags & 0x20)
            {
                if (offset + 8 > records.size())
                {
                    qWarning() << "XQF truncated comment header:" << fileName
                               << "offset:" << offset;
                    break;
                }
                const quint32 encryptedSize = readLe32(offset + 4);
                commentSize = encryptedSize >= keyRemark ? encryptedSize - keyRemark : 0;
                if (commentSize > 1024 * 1024)
                {
                    qWarning() << "XQF invalid decoded comment size:" << fileName
                               << "offset:" << offset << "size:" << commentSize;
                    break;
                }
                recordSize = 8 + static_cast<int>(commentSize);
            }
        }
        else
        {
            const quint32 legacySize = readLe32(offset + 4);
            commentSize = legacySize;
            if (commentSize > 1024 * 1024)
            {
                qWarning() << "XQF invalid legacy comment size:" << fileName << "offset:" << offset
                           << "size:" << commentSize;
                break;
            }
            recordSize = 8 + static_cast<int>(commentSize);
        }
        if (offset + recordSize > records.size())
        {
            qWarning() << "XQF record extends past end of file:" << fileName << "offset:" << offset
                       << "recordSize:" << recordSize << "recordBytes:" << records.size();
            break;
        }

        // Record zero is the mandatory root node; following nodes form the
        // main line in preorder. Stop at a leaf (the high flag marks a child).
        if (offset != 0)
        {
            const int rawFrom = (static_cast<quint8>(records[offset]) - 24 - keyFrom) & 0xff;
            const int rawTo = (static_cast<quint8>(records[offset + 1]) - 32 - keyTo) & 0xff;
            const int fromX = rawFrom / 10, fromY = rawFrom % 10;
            const int toX = rawTo / 10, toY = rawTo % 10;
            if (fromX < 9 && fromY < 10 && toX < 9 && toY < 10)
            {
                if (parsed.mainLineMoves.isEmpty())
                {
                    const Piece& first = parsed.startingBoard[9 - fromY][fromX];
                    if (!first.isEmpty())
                        parsed.redToMove = first.isRed;
                }
                const QString move = QString(QChar('a' + fromX)) + QString::number(fromY) +
                                     QString(QChar('a' + toX)) + QString::number(toY);
                parsed.mainLineMoves.append(move);
                parsed.mainLineComments.append(QString());
                /*
                qDebug() << "XQF move:" << fileName << "index:" << parsed.mainLineMoves.size()
                         << "recordOffset:" << offset << "raw:" <<
                static_cast<quint8>(records[offset])
                         << static_cast<quint8>(records[offset + 1]) << "decoded:" << move
                         << "flags:" << QStringLiteral("0x%1").arg(flags, 2, 16, QLatin1Char('0'));
                */
            }
            else
                qWarning() << "XQF decoded invalid move coordinates:" << fileName
                           << "offset:" << offset << "from:" << rawFrom << "to:" << rawTo
                           << "flags:" << flags;
        }
        followMainLine = version > 10 ? (flags & 0x80) != 0 : (flags & 0xf0) != 0;
        offset += recordSize;
    }

    parsed.title = QFileInfo(fileName).completeBaseName();
    game = std::move(parsed);
    if (errorOut)
        errorOut->clear();
    qDebug() << "Loaded XQF game:" << fileName << "version:" << version << "pieces:" << placedPieces
             << "mainLineMoves:" << game.mainLineMoves.size() << "consumedRecordBytes:" << offset
             << "totalRecordBytes:" << records.size();
    return true;
}
