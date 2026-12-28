// Image processing for board pieces, independent of the widget.
#include "BoardImageEffects.h"

#include <QImage>
#include <QList>
#include <QPainter>
#include <algorithm>
#include <cmath>

QPixmap BoardImageEffects::removeBorder(const QPixmap& pixmap)
{
    // Convert QPixmap to QImage for easy manipulation
    QImage image = pixmap.toImage();

    int top = 0, bottom = image.height() - 1, left = 0, right = image.width() - 1;
    const int minAlpha = 10; // Only crop if alpha is lower than this level

    // Crop top and bottom borders
    for (int y = 0; y < image.height(); ++y)
    {
        for (int x = 0; x < image.width(); ++x)
        {
            if (image.pixelColor(x, y).alpha() > minAlpha)
            {
                top = std::min(top, y);
                bottom = std::max(bottom, y);
            }
        }
    }

    // Cut the left and right borders
    for (int x = 0; x < image.width(); ++x)
    {
        for (int y = 0; y < image.height(); ++y)
        {
            if (image.pixelColor(x, y).alpha() > minAlpha)
            {
                left = std::min(left, x);
                right = std::max(right, x);
            }
        }
    }

    // Crop the image
    image = image.copy(left, top, right - left + 1, bottom - top + 1);

    return QPixmap::fromImage(image); // Convert back to QPixmap
}

QPixmap BoardImageEffects::autoRemoveBorder(const QPixmap& pixmap, int tolerance)
{
    QImage image = pixmap.toImage().convertToFormat(QImage::Format_ARGB32);
    QSize size = image.size();
    if (size.isEmpty())
    {
        return pixmap;
    }

    // If corners are already transparent (e.g. PNG/SVG pieces with alpha channel),
    // keep the image untouched so we don't erase dark text/outlines matching (0,0,0).
    QList<QColor> corners = {image.pixelColor(0, 0), image.pixelColor(size.width() - 1, 0),
                             image.pixelColor(0, size.height() - 1),
                             image.pixelColor(size.width() - 1, size.height() - 1)};

    bool hasTransparentCorner = false;
    for (const QColor& c : std::as_const(corners))
    {
        if (c.alpha() < 128)
        {
            hasTransparentCorner = true;
            break;
        }
    }
    if (hasTransparentCorner)
    {
        return pixmap;
    }

    for (int y = 0; y < size.height(); ++y)
    {
        for (int x = 0; x < size.width(); ++x)
        {
            QColor pixelColor = image.pixelColor(x, y);

            for (const QColor& borderColor : std::as_const(corners))
            {
                int dr = abs(pixelColor.red() - borderColor.red());
                int dg = abs(pixelColor.green() - borderColor.green());
                int db = abs(pixelColor.blue() - borderColor.blue());

                if (dr <= tolerance && dg <= tolerance && db <= tolerance)
                {
                    image.setPixelColor(x, y, QColor(0, 0, 0, 0)); // Transparent
                    break;
                }
            }
        }
    }

    return QPixmap::fromImage(image);
}

QPixmap BoardImageEffects::addGlowEffect(const QPixmap& src, QColor glowColor)
{
    const int glowSize = 6; // thickness of glow border
    QSize newSize = src.size() + QSize(glowSize * 2, glowSize * 2);

    // Create a new image larger to accommodate the border
    QImage glowImage(newSize, QImage::Format_ARGB32_Premultiplied);
    glowImage.fill(Qt::transparent);

    // Create a painter to draw on the glowImage
    QPainter painter(&glowImage);
    painter.setRenderHint(QPainter::Antialiasing);
    painter.setRenderHint(QPainter::SmoothPixmapTransform);

    // Create a mask from the alpha of the chess piece
    QImage alphaMask = src.toImage().convertToFormat(QImage::Format_ARGB32);
    for (int y = 0; y < alphaMask.height(); ++y)
    {
        QRgb* line = reinterpret_cast<QRgb*>(alphaMask.scanLine(y));
        for (int x = 0; x < alphaMask.width(); ++x)
        {
            int alpha = qAlpha(line[x]);
            line[x] = qRgba(glowColor.red(), glowColor.green(), glowColor.blue(), alpha);
        }
    }

    // Create blurred edges by drawing multiple offset layers
    for (int dx = -glowSize; dx <= glowSize; ++dx)
    {
        for (int dy = -glowSize; dy <= glowSize; ++dy)
        {
            if (dx * dx + dy * dy <= glowSize * glowSize) // to make rounded edges
            {
                painter.drawImage(glowSize + dx, glowSize + dy, alphaMask);
            }
        }
    }

    // Redraw the chess piece on top
    painter.drawPixmap(glowSize, glowSize, src);
    return QPixmap::fromImage(glowImage);
}

QPixmap BoardImageEffects::addDropShadowEffect(const QPixmap& src)
{
    const int offsetX = 3;            // Offset right
    const int offsetY = 3;            // Offset down
    const int blurRadius = 2;         // Shadow spread
    QColor shadowColor(0, 0, 0, 120); // Shadow color black, moderate transparency

    QSize newSize = src.size() + QSize(offsetX + blurRadius, offsetY + blurRadius);
    QImage result(newSize, QImage::Format_ARGB32_Premultiplied);
    result.fill(Qt::transparent);

    QPainter painter(&result);
    painter.setRenderHint(QPainter::Antialiasing);
    painter.setRenderHint(QPainter::SmoothPixmapTransform);

    // Create shadow mask from alpha
    QImage shadow = src.toImage().convertToFormat(QImage::Format_ARGB32);
    for (int y = 0; y < shadow.height(); ++y)
    {
        QRgb* line = reinterpret_cast<QRgb*>(shadow.scanLine(y));
        for (int x = 0; x < shadow.width(); ++x)
        {
            int alpha = qAlpha(line[x]);
            line[x] = qRgba(shadowColor.red(), shadowColor.green(), shadowColor.blue(), alpha);
        }
    }

    // Draw shadows by drawing multiple layers of blur to simulate a slight blur
    for (int dx = -blurRadius; dx <= blurRadius; ++dx)
    {
        for (int dy = -blurRadius; dy <= blurRadius; ++dy)
        {
            if (dx * dx + dy * dy <= blurRadius * blurRadius) // to make rounded edges
            {
                painter.drawImage(offsetX + dx, offsetY + dy, shadow);
            }
        }
    }

    // Redraw the chess piece on top
    painter.drawPixmap(0, 0, src);

    return QPixmap::fromImage(result);
}
