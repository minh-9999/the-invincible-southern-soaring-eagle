#ifndef MENU_UTILS_H
#define MENU_UTILS_H

#include <QMenu>
#include <QPainter>
#include <QProxyStyle>
#include <QStyle>
#include <QStyleOption>

/**
 * @brief Shared helper utilities for styling QMenu instances.
 */
class MenuUtils
{
public:
    /**
     * @brief Appends a full-width horizontal separator line to the given menu.
     * @param menu Target QMenu.
     * @param height Thickness of the separator line in pixels.
     */
    static void addFullWidthSeparator(QMenu* menu, int height = 2);
};

#endif // MENU_UTILS_H
