#pragma once
#include <QMap>
#include <QPoint>
#include <QString>
class QAction;
#include <functional>
class QMenu;
class QWidget;

class BoardSelectionMenuBuilder
{
public:
    static void populate(QMenu*& menu, const QMap<QString, QString>& categories, QWidget* parent,
                         std::function<void(QString, QString)> load, std::function<void()> reset);
};

class BoardPieceSetMenu
{
public:
    static void populate(QMenu* menu, const QMap<QString, QString>& categories, QWidget* parent,
                         std::function<void(QString)> loadPath, std::function<void()> loadFolder,
                         std::function<void()> loadCategory, std::function<void()> refresh);
};

// Builds the Settings > Change Board menu from bundled board images and themes.
class BoardChangeMenuBuilder
{
public:
    static void populate(QMenu* menu, const QMap<QString, QString>& categories,
                         const QString& currentBoardPath, QWidget* parent,
                         std::function<void(QString, QString, bool)> select);
};

struct BoardContextMenuActions
{
    QMenu* boardSize;
    QAction* arrow;
    QAction* coordinate;
    QAction* turnLight;
    QAction* showNumber;
    QAction* copyPosition;
    QAction* copyMoves;
    QAction* paste;
    QAction* analyze;
    QAction* changeMove;
    QAction* moveNow;
    QAction* edit;
    QMenu* themes;
    QMenu* changeBoard;
};

class BoardContextMenu
{
public:
    static void show(QWidget* parent, const QPoint& globalPos,
                     const BoardContextMenuActions& actions, bool editMode,
                     const std::function<void()>& exchangeTurn);
};
