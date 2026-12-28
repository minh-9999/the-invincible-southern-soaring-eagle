#include "BoardRenderer.h"
#include "BoardImageEffects.h"
#include <QDebug>
#include <QLineF>
#include <QPainter>
#include <QRadialGradient>
#include <algorithm>

void BoardRenderer::draw(QPainter& painter, const QPixmap& boardImage,
                         const BoardGridInfo& currentGridInfo, const QVector<QVector<Piece>>& board,
                         const QMap<QString, QPixmap>& piecePixmaps, QPoint selectedCell,
                         const QVector<QPoint>& validMoves, int calculatedCellWidth,
                         int calculatedCellHeight, int calculatedPieceSize, bool showPieceShadow,
                         bool showTurnLight, bool showNumber, bool isRedTurn,
                         const QVector<EngineAnalysisArrow>& engineArrows,
                         const std::function<QPoint(int, int)>& cellToPixel)
{
    /*
    qDebug() << "BoardRenderer begin: image:" << boardImage.size()
             << "boardRows:" << board.size() << "piecePixmapKeys:" << piecePixmaps.keys();
    */

    painter.setRenderHint(QPainter::Antialiasing);
    painter.setRenderHint(QPainter::SmoothPixmapTransform);

    // Draw the board at actual size (since widget is sized to match board image)
    painter.drawPixmap(0, 0, boardImage);

    // If the board image has no grid lines, draw horizontal/vertical lines,
    // palace diagonals, and cannon/pawn markers underneath the pieces.
    if (currentGridInfo.needsDrawGrid && currentGridInfo.isValid())
    {
        BoardRenderer::drawGrid(painter, currentGridInfo);
    }

    // Draw valid move indicators if a piece is selected
    if (selectedCell != QPoint(-1, -1) && !validMoves.isEmpty())
    {
        painter.setPen(QPen(QColor(0, 255, 0, 180), 3));
        painter.setBrush(QBrush(QColor(0, 255, 0, 100)));

        for (const QPoint& move : std::as_const(validMoves))
        {
            int col = move.x();
            int row = move.y();
            QPoint center = cellToPixel(row, col);
            int radius = qMin(calculatedCellWidth, calculatedCellHeight) / 3;
            painter.drawEllipse(center, radius, radius);
        }
    }

    // Draw pieces from the array board[row][col]
    int occupiedSquares = 0;
    int drawnPieces = 0;
    int missingPiecePixmaps = 0;
    for (int row = 0; row < 10; ++row)
    {
        // qDebug() << "BoardRenderer row:" << row;
        if (row >= board.size() || board[row].size() < 9)
        {
            qWarning() << "Skipping board rendering because row is missing or incomplete:" << row
                       << "row count:" << board.size();
            return;
        }
        for (int col = 0; col < 9; ++col)
        {
            const Piece& piece = board[row][col];

            if (piece.type == PieceType::None)
                continue;
            ++occupiedSquares;

            // Get the center position for this cell using detected grid
            QPoint center = cellToPixel(row, col);

            QPixmap pixmap = piecePixmap(piece, piecePixmaps);

            if (pixmap.isNull())
            {
                ++missingPiecePixmaps;
                continue;
            }

            // Remove border from piece image
            pixmap = BoardImageEffects::autoRemoveBorder(pixmap);

            // Use the calculated piece size for scaling
            int pieceSize = calculatedPieceSize;
            if (pieceSize == 0)
            {
                // Fallback to default if not calculated
                pieceSize = qMin(calculatedCellWidth, calculatedCellHeight);
                if (pieceSize == 0)
                    pieceSize = 35;
            }

            // Get original dimensions
            int originalWidth = pixmap.width();
            int originalHeight = pixmap.height();

            // Calculate scale factor to fit within the piece size while maintaining aspect ratio
            double scale =
                qMin(double(pieceSize) / originalWidth, double(pieceSize) / originalHeight);

            int scaledWidth = static_cast<int>(originalWidth * scale);
            int scaledHeight = static_cast<int>(originalHeight * scale);

            // Scale maintaining original aspect ratio
            QPixmap scaled = pixmap.scaled(scaledWidth, scaledHeight, Qt::IgnoreAspectRatio,
                                           Qt::SmoothTransformation);

            // Center the scaled image
            int imgW = scaled.width();
            int imgH = scaled.height();

            // Highlight selected piece
            if (selectedCell == QPoint(col, row))
            {
                painter.setPen(QPen(QColor(255, 255, 0, 200), 4));
                painter.setBrush(Qt::NoBrush);
                painter.drawEllipse(center, imgW / 2 + 5, imgH / 2 + 5);
            }

            // A small offset ellipse keeps the shadow aligned at every board size.
            if (showPieceShadow)
            {
                painter.setPen(Qt::NoPen);
                painter.setBrush(QColor(0, 0, 0, 85));
                painter.drawEllipse(center + QPoint(2, 3), imgW / 2, imgH / 2);
            }
            // Draw piece shadow if enabled.
            painter.drawPixmap(center.x() - imgW / 2, center.y() - imgH / 2, scaled);
            ++drawnPieces;
        }
    }

    // Draw corner turn-light LEDs: two glowing green beads on the active side,
    // two metallic silver/gray beads on the waiting side.
    if (showTurnLight && !boardImage.isNull())
    {
        const bool redAtBottom = cellToPixel(9, 0).y() > cellToPixel(0, 0).y();
        const bool bottomActive = (isRedTurn == redAtBottom);
        const bool topActive = !bottomActive;

        const qreal w = boardImage.width();
        const qreal h = boardImage.height();
        const qreal radius = qBound(6.0, qMin(w, h) * 0.016, 11.0);
        const qreal margin = radius + 6.0;

        auto drawLed = [&painter, radius](const QPointF& pos, bool active)
        {
            QRadialGradient grad(pos - QPointF(radius * 0.3, radius * 0.3), radius * 1.3);
            if (active)
            {
                grad.setColorAt(0.0, QColor(235, 255, 235));
                grad.setColorAt(0.35, QColor(72, 225, 82));
                grad.setColorAt(0.85, QColor(20, 155, 40));
                grad.setColorAt(1.0, QColor(12, 95, 25));
                painter.setPen(QPen(QColor(18, 90, 30, 220), 1.2));
            }
            else
            {
                grad.setColorAt(0.0, QColor(255, 255, 255));
                grad.setColorAt(0.4, QColor(205, 210, 215));
                grad.setColorAt(0.85, QColor(130, 136, 142));
                grad.setColorAt(1.0, QColor(85, 90, 96));
                painter.setPen(QPen(QColor(75, 80, 86, 200), 1.2));
            }
            painter.setBrush(grad);
            painter.drawEllipse(pos, radius, radius);
        };

        drawLed(QPointF(margin, margin), topActive);
        drawLed(QPointF(w - margin, margin), topActive);
        drawLed(QPointF(margin, h - margin), bottomActive);
        drawLed(QPointF(w - margin, h - margin), bottomActive);
    }

    // Draw column numbers along the top and bottom edges of the board.
    if (showNumber && !boardImage.isNull())
    {
        static const QStringList kArabic = {
            QStringLiteral("1"), QStringLiteral("2"), QStringLiteral("3"),
            QStringLiteral("4"), QStringLiteral("5"), QStringLiteral("6"),
            QStringLiteral("7"), QStringLiteral("8"), QStringLiteral("9")};
        static const QStringList kChinese = {
            QStringLiteral("九"), QStringLiteral("八"), QStringLiteral("七"),
            QStringLiteral("六"), QStringLiteral("五"), QStringLiteral("四"),
            QStringLiteral("三"), QStringLiteral("二"), QStringLiteral("一")};

        const bool redAtBottom = cellToPixel(9, 0).y() > cellToPixel(0, 0).y();
        const int pieceHalf =
            (calculatedPieceSize > 0 ? calculatedPieceSize
                                     : qMin(calculatedCellWidth, calculatedCellHeight)) /
            2;
        const int fontSize = qBound(8, qMin(calculatedCellWidth, calculatedCellHeight) / 4, 15);
        QFont numFont = painter.font();
        numFont.setPointSize(fontSize);
        numFont.setBold(true);
        painter.setFont(numFont);

        const QFontMetrics fm(numFont);
        const int topRow = redAtBottom ? 0 : 9;
        const int botRow = redAtBottom ? 9 : 0;

        for (int col = 0; col < 9; ++col)
        {
            const QPoint topPt = cellToPixel(topRow, col);
            const QPoint botPt = cellToPixel(botRow, col);
            const int screenIndex = redAtBottom ? col : (8 - col);
            const QString topText = redAtBottom ? kArabic[screenIndex] : kChinese[8 - screenIndex];
            const QString botText = redAtBottom ? kChinese[screenIndex] : kArabic[8 - screenIndex];

            const int topY = qMax(fm.ascent() + 2, topPt.y() - pieceHalf - 4);
            const int botY = qMin(boardImage.height() - fm.descent() - 2,
                                  botPt.y() + pieceHalf + fm.ascent() + 3);

            const int topW = fm.horizontalAdvance(topText);
            const int botW = fm.horizontalAdvance(botText);

            painter.setPen(QColor(255, 255, 255, 210));
            painter.drawText(topPt.x() - topW / 2 + 1, topY + 1, topText);
            painter.drawText(botPt.x() - botW / 2 + 1, botY + 1, botText);

            painter.setPen(QColor(30, 30, 30));
            painter.drawText(topPt.x() - topW / 2, topY, topText);
            painter.drawText(botPt.x() - botW / 2, botY, botText);
        }
    }

    // Draw analysis arrows above the pieces to keep their arrowheads visible.
    for (const EngineAnalysisArrow& arrow : engineArrows)
    {
        if (arrow.from == arrow.to || !arrow.color.isValid())
            continue;
        const QPoint start = cellToPixel(arrow.from.y(), arrow.from.x());
        const QPoint end = cellToPixel(arrow.to.y(), arrow.to.x());
        const QLineF line(start, end);
        if (line.length() < 1.0)
            continue;

        QColor color = arrow.color;
        color.setAlpha(qMax(90, 220 - qMax(0, arrow.ply) * 18));
        const qreal width =
            qMax<qreal>(3.0, qMin(calculatedCellWidth, calculatedCellHeight) * 0.075);
        painter.setPen(QPen(color, width, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
        painter.drawLine(line);

        const qreal headLength = qMax<qreal>(10.0, width * 3.2);
        const QPointF tip(line.x2(), line.y2());
        const QPointF direction(line.dx() / line.length(), line.dy() / line.length());
        const QPointF base = tip - direction * headLength;
        const QPointF perpendicular(-direction.y(), direction.x());
        painter.setBrush(color);
        painter.drawPolygon(QPolygonF{tip, base + perpendicular * (headLength * 0.48),
                                      base - perpendicular * (headLength * 0.48)});
    }

    /*
    qDebug() << "BoardRenderer pieces:" << "occupied:" << occupiedSquares
             << "drawn:" << drawnPieces << "missingPixmaps:" << missingPiecePixmaps;
    */
}

QPixmap BoardRenderer::piecePixmap(const Piece& piece, const QMap<QString, QPixmap>& piecePixmaps)
{
    if (piece.type == PieceType::None)
        return QPixmap(); // Draw nothing

    QString colorPrefix = piece.isRed ? "r" : "b";
    QString typeStr;

    switch (piece.type)
    {
    case PieceType::Advisor:
        typeStr = "a";
        break;
    case PieceType::Bishop:
        typeStr = "b";
        break;
    case PieceType::Cannon:
        typeStr = "c";
        break;
    case PieceType::King:
        typeStr = "k";
        break;
    case PieceType::Knight:
        typeStr = "n";
        break;
    case PieceType::Pawn:
        typeStr = "p";
        break;
    case PieceType::Rook:
        typeStr = "r";
        break;
    case PieceType::None:
    default:
        return QPixmap();
    }

    QString key = colorPrefix + typeStr;
    return piecePixmaps.value(key);
}

void BoardRenderer::drawCrossMarker(QPainter& painter, const QPointF& center, double gap,
                                    double len, bool drawLeft, bool drawRight)
{
    const double cx = center.x();
    const double cy = center.y();

    if (drawLeft)
    {
        painter.drawLine(QPointF(cx - gap, cy - gap), QPointF(cx - gap - len, cy - gap));
        painter.drawLine(QPointF(cx - gap, cy - gap), QPointF(cx - gap, cy - gap - len));
        painter.drawLine(QPointF(cx - gap, cy + gap), QPointF(cx - gap - len, cy + gap));
        painter.drawLine(QPointF(cx - gap, cy + gap), QPointF(cx - gap, cy + gap + len));
    }

    if (drawRight)
    {
        painter.drawLine(QPointF(cx + gap, cy - gap), QPointF(cx + gap + len, cy - gap));
        painter.drawLine(QPointF(cx + gap, cy - gap), QPointF(cx + gap, cy - gap - len));
        painter.drawLine(QPointF(cx + gap, cy + gap), QPointF(cx + gap + len, cy + gap));
        painter.drawLine(QPointF(cx + gap, cy + gap), QPointF(cx + gap, cy + gap + len));
    }
}

void BoardRenderer::drawGrid(QPainter& painter, const BoardGridInfo& grid)
{
    if (!grid.isValid())
        return;

    constexpr int kCols = 9;
    constexpr int kRows = 10;
    constexpr int kColIntervals = kCols - 1;
    constexpr int kRowIntervals = kRows - 1;

    painter.save();
    painter.setRenderHint(QPainter::Antialiasing, true);

    const double minCell = std::min(grid.cellWidth, grid.cellHeight);
    const double basePenW = std::clamp(minCell * 0.025, 1.0, 2.2);
    const double framePenW = basePenW * 1.9;
    const double frameGap = std::clamp(minCell * 0.09, 3.0, 7.0);

    const QColor col = grid.lineColor.isValid() ? grid.lineColor : Qt::black;

    QPen framePen(col, framePenW, Qt::SolidLine, Qt::SquareCap, Qt::MiterJoin);
    painter.setPen(framePen);
    painter.setBrush(Qt::NoBrush);
    painter.drawRect(grid.gridRect.adjusted(-frameGap, -frameGap, frameGap, frameGap));

    QPen linePen(col, basePenW, Qt::SolidLine, Qt::SquareCap, Qt::MiterJoin);
    painter.setPen(linePen);

    const double x0 = grid.leftMargin;
    const double y0 = grid.topMargin;
    const double x8 = x0 + kColIntervals * grid.cellWidth;
    const double y4 = y0 + 4 * grid.cellHeight;
    const double y5 = y0 + 5 * grid.cellHeight;
    const double y9 = y0 + kRowIntervals * grid.cellHeight;

    for (int r = 0; r < kRows; ++r)
    {
        const double y = y0 + r * grid.cellHeight;
        painter.drawLine(QPointF(x0, y), QPointF(x8, y));
    }

    for (int c = 0; c < kCols; ++c)
    {
        const double x = x0 + c * grid.cellWidth;
        if (c == 0 || c == kCols - 1)
        {
            painter.drawLine(QPointF(x, y0), QPointF(x, y9));
        }
        else
        {
            painter.drawLine(QPointF(x, y0), QPointF(x, y4));
            painter.drawLine(QPointF(x, y5), QPointF(x, y9));
        }
    }

    painter.drawLine(grid.cellCenter(0, 3), grid.cellCenter(2, 5));
    painter.drawLine(grid.cellCenter(0, 5), grid.cellCenter(2, 3));
    painter.drawLine(grid.cellCenter(7, 3), grid.cellCenter(9, 5));
    painter.drawLine(grid.cellCenter(7, 5), grid.cellCenter(9, 3));

    const double gap = std::clamp(minCell * 0.08, 2.5, 5.5);
    const double len = std::clamp(minCell * 0.20, 6.0, 14.0);

    drawCrossMarker(painter, grid.cellCenter(2, 1), gap, len, true, true);
    drawCrossMarker(painter, grid.cellCenter(2, 7), gap, len, true, true);
    drawCrossMarker(painter, grid.cellCenter(7, 1), gap, len, true, true);
    drawCrossMarker(painter, grid.cellCenter(7, 7), gap, len, true, true);

    for (int row : {3, 6})
    {
        for (int c = 0; c < kCols; c += 2)
        {
            drawCrossMarker(painter, grid.cellCenter(row, c), gap, len, c > 0, c < kCols - 1);
        }
    }

    painter.restore();
}
