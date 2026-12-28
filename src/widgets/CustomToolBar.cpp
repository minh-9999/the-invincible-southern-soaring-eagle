// CustomToolBar implementation: primary toolbar combining File, Move, Position, and Engine actions.
#include "CustomToolBar.h"
#include "menu_engine.h"
#include "menu_file.h"
#include "menu_move.h"
#include "menu_position.h"
#include <QMainWindow>
#include <QTimer>
#include <QToolButton>

namespace
{
void tintActionRange(QToolBar* toolbar, int first, int last, const QString& color)
{
    for (int i = first; i < last && i < toolbar->actions().size(); ++i)
    {
        QWidget* widget = toolbar->widgetForAction(toolbar->actions().at(i));
        if (auto* button = qobject_cast<QToolButton*>(widget))
            button->setStyleSheet(
                QStringLiteral(
                    "QToolButton { background:%1; border:1px solid #d5dbe3; border-radius:4px; "
                    "margin:2px; }"
                    "QToolButton:hover { background:#ffffff; border-color:#9aa8b8; }"
                    "QToolButton:pressed { background:#e7edf4; }"
                    "QToolButton:checked { background:#c6e8ff; border:2px solid #4b9ddd; }")
                    .arg(color));
    }
}
} // namespace

void CustomToolBar::addSpacer(QToolBar* toolbar, int width)
{
    // Insert a fixed-width gap into the supplied toolbar.
    QWidget* spacer = new QWidget(toolbar);
    spacer->setFixedWidth(width);
    spacer->setSizePolicy(QSizePolicy::Fixed, QSizePolicy::Preferred);
    toolbar->addWidget(spacer);
}

CustomToolBar::CustomToolBar(QWidget* parent, ChessBoardWidget* bWidget, MenuPosition* positionMenu,
                             MenuMove* moveMenu, MenuEngine* engineMenu)
    : QToolBar(parent), boardWidget(bWidget)
{
    setMovable(true);
    setFloatable(true);
    setAllowedAreas(Qt::TopToolBarArea | Qt::BottomToolBarArea);

    auto* mainWindow = qobject_cast<QMainWindow*>(parent);

    addSpacer(this, 20);
    const int fileStart = actions().size();
    MenuFile* fileMenu = new MenuFile(mainWindow, bWidget);
    fileMenu->addFileActionsToToolBar(this);
    const int fileEnd = actions().size();
    addSpacer(this, 10);
    addSeparator();

    addSpacer(this, 10);
    if (!moveMenu)
    {
        moveMenu = new MenuMove(mainWindow, bWidget);
    }
    const int moveStart = actions().size();
    moveMenu->addMoveActionsToToolBar(this, parent);
    const int moveEnd = actions().size();
    addSpacer(this, 10);
    addSeparator();

    addSpacer(this, 10);
    if (!positionMenu)
    {
        positionMenu = new MenuPosition(mainWindow, bWidget);
    }
    const int positionStart = actions().size();
    positionMenu->addPositionActionsToToolBar(this);
    const int positionEnd = actions().size();
    addSpacer(this, 10);
    addSeparator();

    addSpacer(this, 10);
    if (!engineMenu)
        engineMenu = new MenuEngine(bWidget);
    const int engineStart = actions().size();
    engineMenu->addEngineActionsToToolBar(this, parent);
    addSpacer(this, 10);
    addSeparator();
    QTimer::singleShot(
        0, this,
        [this, fileStart, fileEnd, moveStart, moveEnd, positionStart, positionEnd, engineStart]()
        {
            tintActionRange(this, fileStart, fileEnd, QStringLiteral("#f2f7ff"));
            tintActionRange(this, moveStart, moveEnd, QStringLiteral("#f1faf5"));
            tintActionRange(this, positionStart, positionEnd, QStringLiteral("#fff8ed"));
            tintActionRange(this, engineStart, actions().size() - 1, QStringLiteral("#f6f2ff"));
        });
}
