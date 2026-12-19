#ifndef BOARDGRIDDETECTOR_H
#define BOARDGRIDDETECTOR_H

#include <QColor>
#include <QImage>
#include <QPainter>
#include <QPixmap>
#include <QPointF>
#include <QRectF>
#include <QString>

/**
 * @brief Result of analyzing a Xiangqi (Chinese Chess) board image.
 *
 * A standard Xiangqi board consists of 9 vertical lines (columns 0..8,
 * 8 intervals) and 10 horizontal lines (rows 0..9, 9 intervals).
 */
struct BoardGridInfo
{
    bool hasGrid = false; ///< True if an existing 9x10 grid was detected on the image
    bool needsDrawGrid =
        true;                ///< True if the app should draw horizontal/vertical lines below pieces
    QRectF gridRect;         ///< Exact bounding rect of intersections: (col0,row0) to (col8,row9)
    double leftMargin = 0.0; ///< X position of column 0
    double topMargin = 0.0;  ///< Y position of row 0
    double cellWidth = 0.0;  ///< Horizontal spacing between adjacent columns
    double cellHeight = 0.0; ///< Vertical spacing between adjacent rows
    int recommendedPieceSize = 0; ///< Suggested piece diameter in pixels
    double confidence = 0.0;      ///< Detection confidence in [0.0, 1.0]
    QColor lineColor = Qt::black; ///< Line color used when needsDrawGrid is true

    QPointF cellCenter(int row, int col) const
    {
        return QPointF(leftMargin + col * cellWidth, topMargin + row * cellHeight);
    }

    bool isValid() const
    {
        return cellWidth > 5.0 && cellHeight > 5.0;
    }
};

/**
 * @brief Detects whether a Xiangqi board image already contains grid lines.
 *
 * - If grid lines exist: locates the 9 vertical and 10 horizontal intersections
 *   (handling dark lines, bright lines, embossed lines, decorative frames,
 *   central artwork, and transparent outer shadows).
 * - If no grid lines exist: computes a clean default centered layout so the
 *   board widget can draw the horizontal/vertical lines, palace diagonals,
 *   and cannon/pawn markers underneath the pieces.
 * - If a companion `boardConfig.myconfig` exists beside the image, honors its
 *   `<NeedDrawBoardLine>` and `<BoardLineColorString>` values.
 */
class BoardGridDetector
{
public:
    /**
     * @brief Analyze a board QPixmap (and optional file path for boardConfig.myconfig).
     */
    static BoardGridInfo detect(const QPixmap& pixmap, const QString& imagePath = QString());

    /**
     * @brief Analyze a board QImage (and optional file path for boardConfig.myconfig).
     */
    static BoardGridInfo detect(const QImage& image, const QString& imagePath = QString());

    /**
     * @brief Compute a default centered 9x10 layout for a board without grid lines.
     */
    static BoardGridInfo computeDefaultLayout(const QImage& image,
                                              const QColor& lineColor = QColor());

    /**
     * @brief Draw complete Xiangqi grid lines (frame, horizontal/vertical lines,
     *        river gap, palace diagonals, cannon/pawn crosshairs) underneath pieces.
     */
    static void drawGrid(QPainter& painter, const BoardGridInfo& grid);

private:
    static QRect findOpaqueContentRect(const QImage& argbImage);
    static QColor pickContrastLineColor(const QImage& image, const QRect& contentRect);
    static bool tryLoadBoardConfig(const QString& imagePath, bool& hasNeedDrawFlag,
                                   bool& needDrawLine, bool& hasLineColor, QColor& lineColor);
    static void drawCrossMarker(QPainter& painter, const QPointF& center, double gap, double len,
                                bool drawLeft, bool drawRight);
};

#endif // BOARDGRIDDETECTOR_H
