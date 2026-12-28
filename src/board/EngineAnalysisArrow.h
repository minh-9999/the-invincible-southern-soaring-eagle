#pragma once

#include <QColor>
#include <QPoint>

struct EngineAnalysisArrow
{
    QPoint from;
    QPoint to;
    QColor color;
    int ply = 0;
};
