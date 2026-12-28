// Stateless helpers for preparing and decorating piece images.
#pragma once

#include <QColor>
#include <QPixmap>

class BoardImageEffects
{
public:
    static QPixmap removeBorder(const QPixmap& pixmap);
    static QPixmap autoRemoveBorder(const QPixmap& pixmap, int tolerance = 20);
    static QPixmap addGlowEffect(const QPixmap& src, QColor glowColor = Qt::white);
    static QPixmap addDropShadowEffect(const QPixmap& src);
};
