#ifndef CUSTOMTOOLBAR_H
#define CUSTOMTOOLBAR_H

#include <QToolBar>

class ChessBoardWidget;
class MenuPosition;
class MenuMove;
class MenuEngine;

/**
 * @brief Primary toolbar aggregating File, Move, Position, and Engine actions.
 */
class CustomToolBar : public QToolBar
{
    Q_OBJECT

public:
    /**
     * @brief Constructs the primary toolbar.
     * @param parent Parent main window or widget.
     * @param bWidget Target chessboard widget used by actions.
     * @param positionMenu Shared MenuPosition instance (created locally if null).
     * @param moveMenu Shared MenuMove instance (created locally if null).
     */
    explicit CustomToolBar(QWidget* parent = nullptr, ChessBoardWidget* bWidget = nullptr,
                           MenuPosition* positionMenu = nullptr, MenuMove* moveMenu = nullptr,
                           MenuEngine* engineMenu = nullptr);

    /**
     * @brief Inserts a fixed-width empty spacer widget into the given toolbar.
     * @param toolbar Toolbar to append the spacer to.
     * @param width Spacer width in pixels.
     */
    void addSpacer(QToolBar* toolbar, int width);

private:
    ChessBoardWidget* boardWidget = nullptr;
};

#endif // CUSTOMTOOLBAR_H
