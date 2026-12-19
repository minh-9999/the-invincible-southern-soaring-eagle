// CustomToolBar implementation: primary toolbar combining File, Move, Position, and Engine actions.
#include "CustomToolBar.h"
#include "menu_engine.h"
#include "menu_file.h"
#include "menu_move.h"
#include "menu_position.h"
#include <QMainWindow>

void CustomToolBar::addSpacer(QToolBar* toolbar, int width)
{
    QWidget* spacer = new QWidget(toolbar);
    spacer->setFixedWidth(width);
    spacer->setSizePolicy(QSizePolicy::Fixed, QSizePolicy::Preferred);
    toolbar->addWidget(spacer);
}

CustomToolBar::CustomToolBar(QWidget* parent, ChessBoardWidget* bWidget, MenuPosition* positionMenu,
                             MenuMove* moveMenu)
    : QToolBar(parent), boardWidget(bWidget)
{
    setMovable(true);
    setFloatable(true);
    setAllowedAreas(Qt::TopToolBarArea | Qt::BottomToolBarArea);

    auto* mainWindow = qobject_cast<QMainWindow*>(parent);

    addSpacer(this, 10);
    MenuFile* fileMenu = new MenuFile(mainWindow, bWidget);
    fileMenu->addFileActionsToToolBar(this);
    addSpacer(this, 10);

    addSeparator();
    addSeparator();

    addSpacer(this, 10);
    if (!moveMenu)
    {
        moveMenu = new MenuMove(mainWindow, bWidget);
    }
    moveMenu->addMoveActionsToToolBar(this, parent);
    addSpacer(this, 10);

    addSeparator();
    addSeparator();

    addSpacer(this, 10);
    if (!positionMenu)
    {
        positionMenu = new MenuPosition(mainWindow, bWidget);
    }
    positionMenu->addPositionActionsToToolBar(this, parent);
    addSpacer(this, 10);

    addSeparator();
    addSeparator();

    addSpacer(this, 10);
    MenuEngine* engineMenu = new MenuEngine(bWidget);
    engineMenu->addEngineActionsToToolBar(this, parent);
    addSpacer(this, 10);

    addSeparator();
    addSeparator();
}
