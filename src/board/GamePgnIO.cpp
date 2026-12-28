#include "BoardGameIO.h"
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

#ifdef Q_OS_WIN
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#endif

using namespace BoardGameIOInternal;

static bool parsePgnContent(const QString& fileName, const QString& text, CbrGameData& game,
                            QString* errorOut)
{
    auto fail = [errorOut](const QString& message)
    {
        if (errorOut)
            *errorOut = message;
        return false;
    };
    CbrGameData parsed;
    static QRegularExpression tagRe(
        QStringLiteral("^\\s*\\[([^\\s]+)\\s+\"((?:\\\\.|[^\"])*)\"\\]\\s*$"));
    QStringList moveLines;
    QString gameKind;
    QString variant;
    const QList<QString> lines = text.split('\n');

    for (const QString& line : lines)
    {
        const auto tag = tagRe.match(line);
        if (tag.hasMatch())
        {
            const QString key = tag.captured(1).toLower();
            QString value = tag.captured(2);
            value.replace(QStringLiteral("\\\""), QStringLiteral("\""));
            value.replace(QStringLiteral("\\\\"), QStringLiteral("\\"));
            if (key == "event")
                parsed.event = value;
            else if (key == "game")
                gameKind = value;
            else if (key == "variant")
                variant = value;
            else if (key == "date")
                parsed.date = value;
            else if (key == "red" || key == "white")
                parsed.redPlayer = value;
            else if (key == "black")
                parsed.blackPlayer = value;
            else if (key == "result")
                parsed.result = value;
            else if (key == "fen")
            {
                // setPositionData validates against the destination board's
                // dimensions, so provide the Xiangqi 10x9 grid before loading
                // a PGN FEN. A default CbrGameData has an empty board here.
                parsed.startingBoard = QVector<QVector<Piece>>(10, QVector<Piece>(9));
                bool turn = true;
                if (!BoardPositionData::setPositionData(value, parsed.startingBoard, turn))
                    return fail(QObject::tr("The PGN contains an invalid FEN position."));
                parsed.redToMove = turn;
            }
        }
        else
        {
            moveLines.append(line);
        }
    }

    if (!gameKind.isEmpty() &&
        gameKind.compare(QStringLiteral("Chinese Chess"), Qt::CaseInsensitive) != 0 &&
        gameKind.compare(QStringLiteral("Xiangqi"), Qt::CaseInsensitive) != 0)
        return fail(QObject::tr("This PGN is not a Xiangqi game."));

    if (!variant.isEmpty() &&
        variant.compare(QStringLiteral("xiangqi"), Qt::CaseInsensitive) != 0 &&
        variant.compare(QStringLiteral("chinese chess"), Qt::CaseInsensitive) != 0)
        return fail(QObject::tr("This PGN variant is not supported."));

    if (parsed.startingBoard.isEmpty())
        parsed.startingBoard = standardXiangqiBoard();
    parsed.title = parsed.event;
    const QString source = moveLines.join('\n');
    QString movetext;

    int variationDepth = 0;
    bool inComment = false;
    bool lineComment = false;
    bool lineStart = true;
    bool keepComment = false;
    QString commentText;
    auto storeComment = [&]()
    {
        const QString comment = commentText.trimmed();
        commentText.clear();
        if (!keepComment || comment.isEmpty())
            return;
        if (parsed.mainLineMoves.isEmpty())
        {
            if (!parsed.rootComment.isEmpty())
                parsed.rootComment += QLatin1Char('\n');
            parsed.rootComment += comment;
            return;
        }
        const qsizetype index = parsed.mainLineMoves.size() - 1;
        while (parsed.mainLineComments.size() <= index)
            parsed.mainLineComments.append(QString());
        if (!parsed.mainLineComments[index].isEmpty())
            parsed.mainLineComments[index] += QLatin1Char('\n');
        parsed.mainLineComments[index] += comment;
    };

    for (qsizetype i = 0; i < source.size(); ++i)
    {
        const QChar ch = source.at(i);
        if (lineComment)
        {
            if (ch == QLatin1Char('\n'))
            {
                lineComment = false;
                storeComment();
                movetext += QLatin1Char(' ');
                lineStart = true;
            }
            else
                commentText += ch;
            continue;
        }
        if (inComment)
        {
            if (ch == QLatin1Char('}'))
            {
                inComment = false;
                storeComment();
                movetext += QLatin1Char(' ');
            }
            else
                commentText += ch;
            continue;
        }
        if (ch == QLatin1Char('%') && lineStart)
        {
            keepComment = variationDepth == 0;
            lineComment = true;
            movetext += QLatin1Char(' ');
            continue;
        }
        if (ch == QLatin1Char(';'))
        {
            keepComment = variationDepth == 0;
            lineComment = true;
            movetext += QLatin1Char(' ');
            continue;
        }
        if (ch == QLatin1Char('{'))
        {
            keepComment = variationDepth == 0;
            inComment = true;
            movetext += QLatin1Char(' ');
            continue;
        }
        if (ch == QLatin1Char('('))
        {
            ++variationDepth;
            movetext += QLatin1Char(' ');
            continue;
        }
        if (ch == QLatin1Char(')'))
        {
            if (variationDepth == 0)
                return fail(QObject::tr("The PGN contains an unmatched closing variation marker."));
            --variationDepth;
            movetext += QLatin1Char(' ');
            continue;
        }
        if (variationDepth == 0)
            movetext += ch;
        lineStart = ch == QLatin1Char('\n') || ch == QLatin1Char('\r');
    }
    if (lineComment)
        storeComment();
    if (inComment || variationDepth != 0)
        return fail(QObject::tr("The PGN has an unterminated comment or variation."));
    const QVector<QVector<Piece>> startingBoard = parsed.startingBoard;
    const bool startingRedToMove = parsed.redToMove;
    static const QRegularExpression tokenSplit(QStringLiteral("\\s+"));
    static const QRegularExpression moveNumber(QStringLiteral("^\\d+\\.(?:\\.\\.)?"));
    static const QRegularExpression iccs(QStringLiteral("^[a-iA-I][0-9][a-iA-I][0-9]$"));
    static const QRegularExpression hyphenatedIccs(QStringLiteral("^[a-iA-I][0-9]-[a-iA-I][0-9]$"));
    static const QRegularExpression resultToken(QStringLiteral("^(1-0|0-1|1/2-1/2|\\*)$"));

    const auto splitTokens = movetext.split(tokenSplit, Qt::SkipEmptyParts);
    for (QString token : splitTokens)
    {
        token.remove(moveNumber);
        if (token.startsWith('$'))
            continue;
        while (!token.isEmpty() && QStringLiteral("!?+#").contains(token.back()))
            token.chop(1);
        if (token.isEmpty())
            continue;
        if (resultToken.match(token).hasMatch())
        {
            if (parsed.result.isEmpty())
                parsed.result = token;
            // PGN game termination marks the end of movetext. Some Xiangqi
            // databases append separator bars, attribution text, or URLs after
            // the result; those are not part of the game and must not be parsed
            // as move tokens.
            break;
        }
        QString iccsMove = token.toLower();
        if (hyphenatedIccs.match(iccsMove).hasMatch())
            iccsMove.remove(QLatin1Char('-'));
        if (!iccs.match(iccsMove).hasMatch())
            iccsMove = xiangqiNotationToIccs(token, parsed.startingBoard, parsed.redToMove);
        if (iccsMove.isEmpty() || !iccs.match(iccsMove).hasMatch())
            return fail(QObject::tr("Unsupported PGN move notation: %1").arg(token));
        const int fromCol = iccsMove.at(0).unicode() - QLatin1Char('a').unicode();
        const int fromRow = 9 - iccsMove.at(1).digitValue();
        const int toCol = iccsMove.at(2).unicode() - QLatin1Char('a').unicode();
        const int toRow = 9 - iccsMove.at(3).digitValue();
        const Piece movingPiece = parsed.startingBoard[fromRow][fromCol];
        if (movingPiece.isEmpty() || movingPiece.isRed != parsed.redToMove)
            return fail(QObject::tr("The PGN move cannot be applied to the current position: %1")
                            .arg(token));
        parsed.startingBoard[toRow][toCol] = movingPiece;
        parsed.startingBoard[fromRow][fromCol] = Piece::empty();
        parsed.mainLineMoves.append(iccsMove);
        parsed.mainLineComments.append(QString());
        parsed.redToMove = !parsed.redToMove;
        if (parsed.mainLineMoves.size() > 200000)
            return fail(QObject::tr("The PGN contains too many moves."));
    }
    // Keep the initial side-to-move in game data; replay begins from the FEN.
    parsed.startingBoard = startingBoard;
    parsed.redToMove = startingRedToMove;
    game = std::move(parsed);
    if (errorOut)
        errorOut->clear();
    qDebug() << "Loaded PGN game:" << fileName << "moves:" << game.mainLineMoves.size();
    return true;
}

static bool readPgnText(const QString& fileName, QString& text, QString* errorOut)
{
    QFile file(fileName);
    if (!file.open(QIODevice::ReadOnly | QIODevice::Text))
    {
        if (errorOut)
            *errorOut = QObject::tr("Could not open the PGN file: %1").arg(file.errorString());
        return false;
    }
    if (file.size() < 0 || file.size() > 64ll * 1024 * 1024)
    {
        if (errorOut)
            *errorOut = QObject::tr("The PGN file is too large to read safely.");
        return false;
    }
    const QByteArray bytes = file.readAll();
    if (file.error() != QFileDevice::NoError)
    {
        if (errorOut)
            *errorOut =
                QObject::tr("Failed while reading the PGN file: %1").arg(file.errorString());
        return false;
    }
    if (bytes.startsWith("\xFF\xFE"))
    {
        QStringDecoder decoder(QStringConverter::Utf16LE);
        text = decoder(bytes.mid(2));
    }
    else if (bytes.startsWith("\xFE\xFF"))
    {
        QStringDecoder decoder(QStringConverter::Utf16BE);
        text = decoder(bytes.mid(2));
    }
    else
    {
        QByteArray utf8Bytes = bytes;
        if (utf8Bytes.startsWith("\xEF\xBB\xBF"))
            utf8Bytes.remove(0, 3);
        QStringDecoder decoder(QStringConverter::Utf8);
        text = decoder(utf8Bytes);
        if (decoder.hasError())
        {
            text = decodeMxqText(bytes);
            qInfo() << "PGN text was not UTF-8; decoded with the Windows Chinese code page:"
                    << fileName;
        }
    }
    if (errorOut)
        errorOut->clear();
    return true;
}

bool BoardGameText::loadPgn(const QString& fileName, CbrGameData& game, QString* errorOut)
{
    QVector<CbrGameData> games;
    if (!loadPgnGames(fileName, games, errorOut))
        return false;
    if (games.size() != 1)
    {
        if (errorOut)
            *errorOut =
                QObject::tr("The PGN file contains multiple games; use the game-list loader.");
        return false;
    }
    game = std::move(games.first());
    if (errorOut)
        errorOut->clear();
    return true;
}

bool BoardGameText::loadPgnGames(const QString& fileName, QVector<CbrGameData>& games,
                                 QString* errorOut)
{
    QString text;
    if (!readPgnText(fileName, text, errorOut))
        return false;

    static const QRegularExpression tagLine(
        QStringLiteral("^\\s*\\[[^\\s]+\\s+\"(?:\\\\.|[^\"])*\"\\]\\s*$"));
    QVector<QString> records;
    QString current;
    bool movetextStarted = false;
    const QStringList splits = text.split(QLatin1Char('\n'));

    for (const QString& line : splits)
    {
        const bool isTag = tagLine.match(line).hasMatch();
        if (isTag && movetextStarted)
        {
            records.append(current);
            current.clear();
            movetextStarted = false;
        }
        if (!isTag && !line.trimmed().isEmpty() && !line.trimmed().startsWith(QLatin1Char('%')) &&
            !line.trimmed().startsWith(QLatin1Char(';')))
            movetextStarted = true;
        current += line;
        current += QLatin1Char('\n');
    }
    if (!current.trimmed().isEmpty())
        records.append(current);

    QVector<CbrGameData> parsedGames;
    for (qsizetype index = 0; index < records.size(); ++index)
    {
        CbrGameData parsed;
        QString recordError;
        if (!parsePgnContent(fileName, records.at(index), parsed, &recordError))
        {
            if (errorOut)
                *errorOut = QObject::tr("PGN game %1 could not be read: %2")
                                .arg(index + 1)
                                .arg(recordError);
            qWarning() << "PGN game could not be read:" << fileName << "index:" << index
                       << "error:" << recordError;
            return false;
        }
        if (parsed.title.isEmpty())
            parsed.title = QObject::tr("Game %1").arg(index + 1);
        parsedGames.append(std::move(parsed));
    }

    if (parsedGames.isEmpty())
    {
        if (errorOut)
            *errorOut = QObject::tr("The PGN file contains no game records.");
        return false;
    }
    games = std::move(parsedGames);
    if (errorOut)
        errorOut->clear();
    qDebug() << "Loaded PGN file:" << fileName << "games:" << games.size();
    return true;
}

bool BoardGameText::savePgn(const QString& fileName, const BoardGameExportData& game,
                            QString* errorOut)
{
    if (!validIccsMoves(game))
    {
        if (errorOut)
            *errorOut = QObject::tr("The board or move list cannot be represented as ICCS PGN.");
        return false;
    }
    QFile file(fileName);
    if (!file.open(QIODevice::WriteOnly | QIODevice::Text))
    {
        if (errorOut)
            *errorOut = file.errorString();
        qWarning() << "PGN save failed:" << fileName << file.errorString();
        return false;
    }

    QTextStream out(&file);
    out << "[Event \"Chinese Chess Game\"]\n"
        << "[Site \"\"]\n"
        << "[Date \"" << QDateTime::currentDateTime().toString("yyyy.MM.dd") << "\"]\n"
        << "[Red \"Player 1\"]\n[Black \"Player 2\"]\n"
        << "[Format \"ICCS\"]\n"
        << "[SetUp \"1\"]\n[FEN \"" << boardToFen(game.startingBoard, game.redToMove) << "\"]\n\n";
    for (int i = 0; i < game.moves.size(); ++i)
    {
        if (i % 2 == 0)
            out << (i / 2 + 1) << ". ";
        out << game.moves.at(i) << (i + 1 == game.moves.size() ? '\n' : ' ');
    }
    if (game.moves.isEmpty())
        out << "*\n";
    out.flush();
    if (out.status() != QTextStream::Ok || file.error() != QFileDevice::NoError)
    {
        if (errorOut)
            *errorOut = file.errorString().isEmpty()
                            ? QObject::tr("An error occurred while writing the PGN file.")
                            : file.errorString();
        qWarning() << "PGN write failed:" << fileName << file.errorString();
        return false;
    }
    if (errorOut)
        errorOut->clear();
    qDebug() << "Saved PGN game:" << fileName << "moves:" << game.moves.size();
    return true;
}
