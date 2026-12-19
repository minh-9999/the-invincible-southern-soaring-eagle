#ifndef MENU_ENGINE_H
#define MENU_ENGINE_H

#include <QAction>
#include <QMainWindow>
#include <QMenu>
#include <QObject>
#include <QWidget>

class ChessBoardWidget;

/**
 * @brief Manages the Engine menu, engine selection dialogs, and toolbar shortcuts.
 */
class MenuEngine : public QObject
{
    Q_OBJECT

public:
    /**
     * @brief Constructs a MenuEngine controller bound to a chessboard widget.
     * @param bWidget Target ChessBoardWidget used for engine requests and sound signals.
     */
    explicit MenuEngine(ChessBoardWidget* bWidget);

    /**
     * @brief Creates the Engine menu and appends it to the main window menu bar.
     * @param window Main window receiving the menu.
     */
    void engineMenus(QMainWindow* window);

    /**
     * @brief Adds engine-related actions to the specified toolbar.
     * @param toolbar Toolbar to populate.
     * @param parent Parent widget for the created QAction objects.
     */
    void addEngineActionsToToolBar(QToolBar* toolbar, QWidget* parent);

private slots:
    /** @brief Opens the EngineSettingsDialog and connects its engineLoaded signal. */
    void onEngineSetting();

    /** @brief Opens the engine selector for the Black side. */
    void onEngineBlack();

    /** @brief Opens the engine selector for the Red side. */
    void onEngineRed();

    /** @brief Requests analysis mode on the chessboard widget. */
    void onAnalyzeMode();

private:
    /**
     * @brief Displays a combo-box dialog listing saved UCI engines and plays the engine sound on
     * selection.
     * @param title Dialog window title.
     */
    void selectEngine(const QString& title);

    ChessBoardWidget* boardWidget = nullptr; ///< Reference to the target ChessBoardWidget.
};

#endif // MENU_ENGINE_H
