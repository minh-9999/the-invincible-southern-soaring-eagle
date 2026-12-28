#pragma once
#include "BoardGridDetector.h"
#include "EngineAnalysisArrow.h"
#include "Piece.h"
#include <QMap>
#include <QVector>
#include <functional>

class QPainter;

class BoardRenderer
{
public:
    static QPixmap piecePixmap(const Piece& piece, const QMap<QString, QPixmap>& piecePixmaps);
    static void draw(QPainter& painter, const QPixmap& boardImage, const BoardGridInfo& grid,
                     const QVector<QVector<Piece>>& board,
                     const QMap<QString, QPixmap>& piecePixmaps, QPoint selectedCell,
                     const QVector<QPoint>& validMoves, int cellWidth, int cellHeight,
                     int pieceSize, bool showPieceShadow, bool showTurnLight, bool showNumber,
                     bool redTurn, const QVector<EngineAnalysisArrow>& engineArrows,
                     const std::function<QPoint(int, int)>& cellToPixel);
    static void drawGrid(QPainter& painter, const BoardGridInfo& grid);

private:
    static void drawCrossMarker(QPainter& painter, const QPointF& center, double gap, double len,
                                bool drawLeft, bool drawRight);
};
