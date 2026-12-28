#pragma once
#include "Piece.h"
#include <QList>
#include <QString>
#include <QStringList>
#include <QVector>

struct CbrGameData
{
    QString title;
    QString redPlayer;
    QString blackPlayer;
    QString event;
    QString date;
    QString result;
    QString rootComment;
    QString readWarning; // Non-fatal note when a supported container yielded only part of a record.
    bool rootCommentParsedAsMoves = false;
    QStringList mxqMetadataFields;
    QVector<QVector<Piece>> startingBoard;
    QVector<QString> mainLineMoves; // ICCS coordinate moves, for example a6a5.
    QStringList mainLineComments;   // Comment at each main-line move, aligned with mainLineMoves.
    struct MoveNode
    {
        QString move; // ICCS coordinate move.
        QString comment;
        QVector<int> children; // Indices into moveTreeNodes; first child is the main line.
    };
    QVector<MoveNode> moveTreeNodes; // Includes a synthetic root at index 0 for CBR/CBL records.
    bool redToMove = true;
};

struct BoardGameExportData
{
    QVector<QVector<Piece>> startingBoard;
    QList<QString> moves; // ICCS coordinate moves, in side-to-move order.
    bool redToMove = true;
    QStringList mxqMetadataFields;
};

class BoardGameText
{
public:
    static bool loadMoves(const QString& fileName, QVector<QString>& moves);
    static bool loadCbr(const QString& fileName, CbrGameData& game, QString* errorOut = nullptr);
    static bool loadCbl(const QString& fileName, QVector<CbrGameData>& games,
                        QString* errorOut = nullptr);
    static bool loadChe(const QString& fileName, CbrGameData& game, QString* errorOut = nullptr);
    static bool loadPgn(const QString& fileName, CbrGameData& game, QString* errorOut = nullptr);
    static bool loadPgnGames(const QString& fileName, QVector<CbrGameData>& games,
                             QString* errorOut = nullptr);
    static bool loadMxq(const QString& fileName, CbrGameData& game, QString* errorOut = nullptr);
    static bool loadPfc(const QString& fileName, CbrGameData& game, QString* errorOut = nullptr);
    static bool loadXqf(const QString& fileName, CbrGameData& game, QString* errorOut = nullptr);
    static bool savePgn(const QString& fileName, const BoardGameExportData& game,
                        QString* errorOut = nullptr);
    static bool savePfc(const QString& fileName, const BoardGameExportData& game,
                        QString* errorOut = nullptr);
    static bool saveCbr(const QString& fileName, const BoardGameExportData& game,
                        QString* errorOut = nullptr);
    static bool saveXqf(const QString& fileName, const BoardGameExportData& game,
                        QString* errorOut = nullptr);
    static bool saveMxq(const QString& fileName, const BoardGameExportData& game,
                        QString* errorOut = nullptr);
};

class BoardGameFileLoader
{
public:
    static bool loadPGN(const QString& path, QString* errorOut);
    static bool loadXQF(const QString& path, QString* errorOut);
    static bool loadCHE(const QString& path, QString* errorOut);
    static bool loadMXQ(const QString& path, QString* errorOut);
};
