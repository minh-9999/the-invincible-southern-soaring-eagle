#pragma once

#include "BoardGameIO.h"
#include "Piece.h"
#include <QByteArray>
#include <QString>
#include <QStringList>
#include <QVector>

// Internal helpers shared across the split BoardGameIO translation units.
namespace BoardGameIOInternal
{
QVector<QVector<Piece>> standardXiangqiBoard();
bool isStandardXiangqiBoard(const QVector<QVector<Piece>>& board);
QString boardToFen(const QVector<QVector<Piece>>& board, bool redToMove);
bool validIccsMoves(const BoardGameExportData& game);
void writeLittleEndian(QByteArray& data, int offset, quint32 value, int byteCount);
QString xiangqiNotationToIccs(const QString& raw, const QVector<QVector<Piece>>& board,
                              bool redToMove);
QStringList parseCblRootCommentMoves(const QString& comment,
                                     const QVector<QVector<Piece>>& startingBoard, bool redToMove);
QString decodeMxqText(const QByteArray& bytes);
} // namespace BoardGameIOInternal
