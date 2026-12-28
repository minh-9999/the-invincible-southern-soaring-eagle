#include "BoardGameIO_internal.h"
#include "BoardPositionData.h"
#include <QDateTime>
#include <QDebug>
#include <QFile>
#include <QFileInfo>
#include <QRegularExpression>
#include <QStringConverter>
#include <QTextStream>
#include <QXmlStreamReader>
#include <QXmlStreamWriter>
#include <functional>

#ifdef Q_OS_WIN
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#endif

using namespace BoardGameIOInternal;

QString BoardGameIOInternal::decodeMxqText(const QByteArray& bytes)
{
#ifdef Q_OS_WIN
    if (bytes.isEmpty())
        return {};
    const int length = MultiByteToWideChar(936, 0, bytes.constData(), bytes.size(), nullptr, 0);
    if (length <= 0)
        return QString::fromLatin1(bytes);
    QString result(length, Qt::Uninitialized);
    MultiByteToWideChar(936, 0, bytes.constData(), bytes.size(),
                        reinterpret_cast<wchar_t*>(result.data()), length);
    return result;
#else
    QStringDecoder decoder(QStringDecoder::System);
    return decoder.decode(bytes);
#endif
}

static QByteArray encodeMxqText(const QString& text)
{
#ifdef Q_OS_WIN
    if (text.isEmpty())
        return {};
    const int length = WideCharToMultiByte(936, 0, reinterpret_cast<const wchar_t*>(text.utf16()),
                                           text.size(), nullptr, 0, nullptr, nullptr);
    if (length <= 0)
        return text.toLatin1();
    QByteArray result(length, Qt::Uninitialized);
    WideCharToMultiByte(936, 0, reinterpret_cast<const wchar_t*>(text.utf16()), text.size(),
                        result.data(), length, nullptr, nullptr);
    return result;
#else
    QStringEncoder encoder(QStringEncoder::System);
    return encoder.encode(text);
#endif
}

static bool readMxqField(const QByteArray& data, int& offset, QByteArray& field)
{
    if (offset >= data.size())
        return false;
    const int length = static_cast<unsigned char>(data.at(offset++));
    if (length > data.size() - offset)
        return false;
    field = data.mid(offset, length);
    offset += length;
    return true;
}

bool BoardGameText::loadMxq(const QString& fileName, CbrGameData& game, QString* errorOut)
{
    auto fail = [fileName, errorOut](const QString& message)
    {
        if (errorOut)
            *errorOut = message;
        qWarning() << "MXQ read failed:" << fileName << message;
        return false;
    };
    QFile file(fileName);
    if (!file.open(QIODevice::ReadOnly))
    {
        const QString error =
            QObject::tr("Could not open the MXQ file: %1").arg(file.errorString());
        qWarning() << "MXQ read failed:" << fileName << error;
        return fail(error);
    }
    constexpr qint64 maximumInputBytes = 64ll * 1024 * 1024;
    if (file.size() < 0 || file.size() > maximumInputBytes)
        return fail(QObject::tr("The MXQ file is too large to read safely."));
    const QByteArray data = file.readAll();
    if (file.error() != QFileDevice::NoError)
        return fail(QObject::tr("Failed while reading the MXQ file: %1").arg(file.errorString()));

    int offset = 0;
    QByteArray field;
    // MXQ stores eleven length-prefixed GBK information fields before its move list.
    QVector<QByteArray> metadataFields;
    metadataFields.reserve(11);
    for (int index = 0; index < 11; ++index)
    {
        if (!readMxqField(data, offset, field))
            return fail(QObject::tr("The MXQ header is truncated."));
        if (index == 0 && field != QByteArray::fromHex("bbaac9bd"))
            return fail(QObject::tr("This is not a supported Huashan MXQ record."));
        metadataFields.append(field);
    }
    if (!readMxqField(data, offset, field) || field != QByteArrayLiteral("Moves"))
        return fail(QObject::tr("The MXQ file has no valid Moves section."));

    static const QRegularExpression movePattern(QStringLiteral("^([0-8])([A-J])-([0-8])([A-J])$"));
    CbrGameData parsed;
    parsed.mxqMetadataFields.reserve(metadataFields.size());
    for (const QByteArray& metadata : metadataFields)
        parsed.mxqMetadataFields.append(decodeMxqText(metadata));
    parsed.event = parsed.mxqMetadataFields.at(0);
    parsed.date = parsed.mxqMetadataFields.at(1);
    parsed.title = parsed.mxqMetadataFields.at(2);
    parsed.result = parsed.mxqMetadataFields.at(10);
    static const QRegularExpression playerNames(QStringLiteral("^(.*)-(?:胜|负|和)-(.*)$"));
    const QRegularExpressionMatch playerMatch = playerNames.match(parsed.title);
    if (playerMatch.hasMatch())
    {
        parsed.redPlayer = playerMatch.captured(1).trimmed();
        parsed.blackPlayer = playerMatch.captured(2).trimmed();
    }
    parsed.startingBoard = standardXiangqiBoard();
    constexpr int maximumMoveCount = 200000;
    bool foundEnd = false;
    while (offset < data.size())
    {
        if (!readMxqField(data, offset, field))
            return fail(QObject::tr("The MXQ move list is truncated."));
        if (field == QByteArrayLiteral("Ends"))
        {
            foundEnd = true;
            break;
        }
        const QRegularExpressionMatch match = movePattern.match(QString::fromLatin1(field));
        if (!match.hasMatch())
            return fail(QObject::tr("The MXQ file contains an invalid move record."));
        const int fromCol = match.captured(1).at(0).digitValue();
        const int fromRank = 9 - (match.captured(2).at(0).unicode() - QLatin1Char('A').unicode());
        const int toCol = match.captured(3).at(0).digitValue();
        const int toRank = 9 - (match.captured(4).at(0).unicode() - QLatin1Char('A').unicode());
        if (parsed.mainLineMoves.isEmpty())
        {
            const Piece& firstMover = parsed.startingBoard[9 - fromRank][fromCol];
            if (firstMover.isEmpty())
                return fail(QObject::tr("The first MXQ move starts from an empty square."));
            parsed.redToMove = firstMover.isRed;
        }
        parsed.mainLineMoves.append(QString(QChar('a' + fromCol)) + QString::number(fromRank) +
                                    QString(QChar('a' + toCol)) + QString::number(toRank));
        if (parsed.mainLineMoves.size() > maximumMoveCount)
            return fail(QObject::tr("The MXQ file has too many moves."));
    }
    if (!foundEnd || parsed.mainLineMoves.isEmpty())
        return fail(QObject::tr("The MXQ file contains no complete game record."));
    if (!readMxqField(data, offset, field) || field != QByteArrayLiteral("CommentsEnd"))
        return fail(QObject::tr("The MXQ file has no valid CommentsEnd marker."));
    game = std::move(parsed);
    if (errorOut)
        errorOut->clear();
    qDebug() << "Loaded MXQ game:" << fileName << "moves:" << game.mainLineMoves.size();
    return true;
}

bool BoardGameText::loadChe(const QString& fileName, CbrGameData& game, QString* errorOut)
{
    auto fail = [errorOut](const QString& message)
    {
        if (errorOut)
            *errorOut = message;
        return false;
    };

    QFile file(fileName);
    if (!file.open(QIODevice::ReadOnly))
        return fail(QObject::tr("Could not open the CHE file: %1").arg(file.errorString()));
    constexpr qint64 maximumCheBytes = 32ll * 1024 * 1024;
    if (file.size() < 0 || file.size() > maximumCheBytes)
        return fail(QObject::tr("The CHE file is too large to read safely."));

    const QByteArray data = file.readAll();
    if (file.error() != QFileDevice::NoError)
        return fail(QObject::tr("Failed while reading the CHE file: %1").arg(file.errorString()));

    // XQStudio's CHE importer reads five leading integers, then fixed records
    // of ten integers. In each record the first four are fromY, fromX, toY,
    // toX; the remaining six are per-move fields not needed by this viewer.
    const QString text = QString::fromLatin1(data);
    static const QRegularExpression whitespace(QStringLiteral("\\s+"));
    const QStringList tokens = text.split(whitespace, Qt::SkipEmptyParts);
    if (tokens.size() < 5)
        return fail(QObject::tr("The CHE file is truncated before its five-field header."));

    QVector<int> values;
    values.reserve(tokens.size());
    for (const QString& token : tokens)
    {
        bool ok = false;
        const int value = token.toInt(&ok);
        if (!ok || value < 0)
            return fail(QObject::tr("The CHE file contains a non-numeric or negative field: %1")
                            .arg(token.left(40)));
        values.append(value);
    }

    constexpr int cheHeaderFieldCount = 5;
    constexpr int cheMoveRecordFieldCount = 10;
    const int moveFields = values.size() - cheHeaderFieldCount;
    if (moveFields % cheMoveRecordFieldCount != 0)
        return fail(QObject::tr("The CHE file ends with an incomplete move record."));

    CbrGameData parsed;
    parsed.title = QFileInfo(fileName).completeBaseName();
    parsed.startingBoard = standardXiangqiBoard();
    parsed.redToMove = true;
    parsed.mainLineMoves.reserve(moveFields / cheMoveRecordFieldCount);
    parsed.mainLineComments.reserve(moveFields / cheMoveRecordFieldCount);
    for (int offset = cheHeaderFieldCount; offset < values.size();
         offset += cheMoveRecordFieldCount)
    {
        const int fromY = values.at(offset);
        const int fromX = values.at(offset + 1);
        const int toY = values.at(offset + 2);
        const int toX = values.at(offset + 3);
        if (fromY > 9 || toY > 9 || fromX > 8 || toX > 8)
            return fail(QObject::tr("The CHE file contains an out-of-board coordinate at move %1.")
                            .arg(parsed.mainLineMoves.size() + 1));

        // CHE uses numeric columns and top-origin rows. ICCS uses a-i and
        // rank 9-0, so invert only the row values as XQStudio does.
        QString move;
        move.reserve(4);
        move.append(QChar(QLatin1Char('a').unicode() + fromX));
        move.append(QChar(QLatin1Char('0').unicode() + (9 - fromY)));
        move.append(QChar(QLatin1Char('a').unicode() + toX));
        move.append(QChar(QLatin1Char('0').unicode() + (9 - toY)));
        parsed.mainLineMoves.append(move);
        parsed.mainLineComments.append(QString());
    }

    game = std::move(parsed);
    if (errorOut)
        errorOut->clear();
    qDebug() << "Loaded CHE game:" << fileName << "main-line moves:" << game.mainLineMoves.size();
    return true;
}

bool BoardGameText::loadPfc(const QString& fileName, CbrGameData& game, QString* errorOut)
{
    auto fail = [errorOut](const QString& message)
    {
        if (errorOut)
            *errorOut = message;
        return false;
    };
    QFile file(fileName);
    if (!file.open(QIODevice::ReadOnly))
        return fail(QObject::tr("Could not open the PFC file: %1").arg(file.errorString()));
    constexpr qint64 maximumPfcBytes = 64ll * 1024 * 1024;
    if (file.size() < 0 || file.size() > maximumPfcBytes)
        return fail(QObject::tr("The PFC file is too large to read safely."));

    QXmlStreamReader xml(&file);
    if (!xml.readNextStartElement() || xml.name() != QLatin1String("n"))
        return fail(QObject::tr("The PFC file has no valid game root element."));

    CbrGameData parsed;
    const auto rootAttributes = xml.attributes();
    const QString position = rootAttributes.value(QLatin1String("m")).toString();
    if (position.isEmpty())
        return fail(QObject::tr("The PFC game has no starting position."));
    parsed.startingBoard = QVector<QVector<Piece>>(10, QVector<Piece>(9, Piece::empty()));
    if (!BoardPositionData::setPositionData(position, parsed.startingBoard, parsed.redToMove))
        return fail(QObject::tr("The PFC game contains an invalid starting position."));

    parsed.event = rootAttributes.value(QLatin1String("Event")).toString();
    parsed.title = parsed.event;
    parsed.redPlayer = rootAttributes.value(QLatin1String("Red")).toString();
    parsed.blackPlayer = rootAttributes.value(QLatin1String("Black")).toString();
    parsed.result = rootAttributes.value(QLatin1String("win")).toString();
    parsed.rootComment = rootAttributes.value(QLatin1String("c")).toString();

    static const QRegularExpression iccs(QStringLiteral("^[a-iA-I][0-9][a-iA-I][0-9]$"));
    constexpr int maximumPfcMainLinePly = 2048;
    constexpr int maximumPfcTreeDepth = 2048;
    std::function<bool(int)> readMainLineNode = [&](int depth)
    {
        if (depth > maximumPfcTreeDepth)
            return fail(QObject::tr("The PFC game tree is nested too deeply."));

        const auto attributes = xml.attributes();
        const QString move = attributes.value(QLatin1String("m")).toString();
        // The root node's `m` attribute stores the starting FEN; only child
        // nodes use `m` for ICCS moves.
        if (depth > 0 && !move.isEmpty())
        {
            if (!iccs.match(move).hasMatch())
                return fail(QObject::tr("The PFC file contains an invalid move: %1").arg(move));
            if (parsed.mainLineMoves.size() >= maximumPfcMainLinePly)
                return fail(QObject::tr("The PFC main line contains too many moves."));
            parsed.mainLineMoves.append(move.toLower());
            parsed.mainLineComments.append(attributes.value(QLatin1String("c")).toString());
        }

        bool followedMainChild = false;
        while (xml.readNextStartElement())
        {
            if (xml.name() != QLatin1String("n"))
            {
                xml.skipCurrentElement();
                continue;
            }

            if (followedMainChild)
            {
                // PFC stores variations as sibling child nodes. Keep the first
                // child as the main continuation and skip the other branches.
                xml.skipCurrentElement();
                continue;
            }
            followedMainChild = true;
            if (!readMainLineNode(depth + 1))
                return false;
        }
        return !xml.hasError();
    };

    if (!readMainLineNode(0))
    {
        if (xml.hasError())
            return fail(QObject::tr("The PFC XML is malformed: %1").arg(xml.errorString()));
        return false;
    }
    if (xml.hasError())
        return fail(QObject::tr("The PFC XML is malformed: %1").arg(xml.errorString()));

    game = std::move(parsed);
    if (errorOut)
        errorOut->clear();
    qDebug() << "Loaded PFC game:" << fileName << "main-line moves:" << game.mainLineMoves.size()
             << "variations: skipped";
    return true;
}

bool BoardGameText::savePfc(const QString& fileName, const BoardGameExportData& game,
                            QString* errorOut)
{
    if (!validIccsMoves(game))
    {
        if (errorOut)
            *errorOut = QObject::tr("The board or move list cannot be represented as PFC.");
        return false;
    }
    QFile file(fileName);
    if (!file.open(QIODevice::WriteOnly | QIODevice::Text))
    {
        if (errorOut)
            *errorOut = file.errorString();
        qWarning() << "PFC save failed:" << fileName << file.errorString();
        return false;
    }

    QXmlStreamWriter xml(&file);
    xml.setAutoFormatting(false);
    xml.writeStartDocument("1.0");
    xml.writeStartElement(QStringLiteral("n"));
    xml.writeAttribute(QStringLiteral("version"), QStringLiteral("2"));
    xml.writeAttribute(QStringLiteral("win"), QStringLiteral("*"));
    xml.writeAttribute(QStringLiteral("m"), boardToFen(game.startingBoard, game.redToMove));
    xml.writeAttribute(QStringLiteral("c"), QString());
    xml.writeAttribute(QStringLiteral("Event"), QStringLiteral("Chinese Chess Game"));
    xml.writeAttribute(QStringLiteral("Red"), QStringLiteral("Player 1"));
    xml.writeAttribute(QStringLiteral("Black"), QStringLiteral("Player 2"));
    for (const QString& move : game.moves)
    {
        xml.writeStartElement(QStringLiteral("n"));
        xml.writeAttribute(QStringLiteral("m"), move);
        xml.writeAttribute(QStringLiteral("c"), QString());
    }
    // Pengfei PFC v2 stores each main-line continuation as the first nested
    // child of the previous move node. Close the chain in reverse by ending
    // every opened move element after all moves have been written.
    for (qsizetype i = 0; i < game.moves.size(); ++i)
        xml.writeEndElement();
    xml.writeEndElement();
    xml.writeEndDocument();
    if (xml.hasError() || file.error() != QFileDevice::NoError)
    {
        if (errorOut)
            *errorOut = file.errorString().isEmpty()
                            ? QObject::tr("An error occurred while writing the PFC file.")
                            : file.errorString();
        qWarning() << "PFC write failed:" << fileName << file.errorString();
        return false;
    }
    if (errorOut)
        errorOut->clear();
    qDebug() << "Saved PFC game:" << fileName << "moves:" << game.moves.size();
    return true;
}

static bool appendMxqField(QByteArray& output, const QByteArray& field)
{
    if (field.size() > 255)
        return false;
    output.append(static_cast<char>(field.size()));
    output.append(field);
    return true;
}

bool BoardGameText::saveMxq(const QString& fileName, const BoardGameExportData& game,
                            QString* errorOut)
{
    if (!validIccsMoves(game) || game.moves.isEmpty())
    {
        if (errorOut)
            *errorOut = game.moves.isEmpty()
                            ? QObject::tr("MXQ export requires at least one ICCS move.")
                            : QObject::tr("The move list cannot be represented as MXQ.");
        return false;
    }
    if (!isStandardXiangqiBoard(game.startingBoard))
    {
        if (errorOut)
            *errorOut =
                QObject::tr("MXQ files in this format require the standard starting position.");
        return false;
    }
    const QString& firstMove = game.moves.first();
    const Piece& firstMover =
        game.startingBoard[9 - firstMove.at(1).digitValue()]
                          [firstMove.at(0).unicode() - QLatin1Char('a').unicode()];
    if (firstMover.isEmpty() || firstMover.isRed != game.redToMove)
    {
        if (errorOut)
            *errorOut = QObject::tr(
                "MXQ cannot encode a move list whose first move disagrees with the starting side.");
        return false;
    }

    QByteArray data;
    QStringList metadata = game.mxqMetadataFields;
    if (metadata.size() != 11)
    {
        metadata = {decodeMxqText(QByteArray::fromHex("bbaac9bd")),
                    QDate::currentDate().toString("yyyy-MM-dd"),
                    QStringLiteral("Saved game"),
                    QStringLiteral("1500"),
                    QStringLiteral("1500"),
                    QStringLiteral("10"),
                    QStringLiteral("5"),
                    QStringLiteral("0"),
                    QStringLiteral("600"),
                    QStringLiteral("600"),
                    QStringLiteral("Unknown")};
    }

    for (const QString& metadataField : std::as_const(metadata))
    {
        const QByteArray field = encodeMxqText(metadataField);
        if (!appendMxqField(data, field))
        {
            if (errorOut)
                *errorOut = QObject::tr("An MXQ metadata field exceeds its size limit.");
            return false;
        }
    }

    appendMxqField(data, QByteArrayLiteral("Moves"));
    for (const QString& move : game.moves)
    {
        const int fromCol = move.at(0).unicode() - QLatin1Char('a').unicode();
        const int fromRank = move.at(1).digitValue();
        const int toCol = move.at(2).unicode() - QLatin1Char('a').unicode();
        const int toRank = move.at(3).digitValue();
        const QByteArray encodedMove = QByteArray::number(fromCol) + char('A' + (9 - fromRank)) +
                                       '-' + QByteArray::number(toCol) + char('A' + (9 - toRank));
        if (!appendMxqField(data, encodedMove))
        {
            if (errorOut)
                *errorOut = QObject::tr("An MXQ move record exceeds its size limit.");
            return false;
        }
    }
    appendMxqField(data, QByteArrayLiteral("Ends"));
    appendMxqField(data, QByteArrayLiteral("CommentsEnd"));

    QFile file(fileName);
    if (!file.open(QIODevice::WriteOnly))
    {
        if (errorOut)
            *errorOut = file.errorString();
        qWarning() << "MXQ save failed:" << fileName << file.errorString();
        return false;
    }
    if (file.write(data) != data.size() || file.error() != QFileDevice::NoError)
    {
        if (errorOut)
            *errorOut = file.errorString().isEmpty()
                            ? QObject::tr("An error occurred while writing the MXQ file.")
                            : file.errorString();
        qWarning() << "MXQ write failed:" << fileName << file.errorString();
        return false;
    }
    if (errorOut)
        errorOut->clear();
    qDebug() << "Saved MXQ main line:" << fileName << "moves:" << game.moves.size();
    return true;
}
