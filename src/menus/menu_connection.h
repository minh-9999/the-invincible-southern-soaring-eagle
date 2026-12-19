#ifndef MENU_CONNECTION_H
#define MENU_CONNECTION_H

#include <QMainWindow>
#include <QObject>

/**
 * @brief Manages external board/game connection actions in both the menu bar and toolbar.
 */
class MenuConnection : public QObject
{
    Q_OBJECT

public:
    /**
     * @brief Constructs a MenuConnection controller.
     * @param parent Optional parent QObject.
     */
    explicit MenuConnection(QObject* parent = nullptr);

    /**
     * @brief Creates the Connection menu and appends it to the main window menu bar.
     * @param window Main window receiving the menu.
     */
    void connectionMenus(QMainWindow* window);

    /**
     * @brief Adds connection-related actions to the given toolbar.
     * @param toolBar Toolbar to populate.
     * @param parent Parent widget for the created QAction objects.
     */
    void addConnectActionsToToolBar(QToolBar* toolBar, QWidget* parent);

private slots:
    /** @brief Opens connection settings. */
    void onConnectionSettings();

    /** @brief Creates a new connection profile. */
    void onNewConnection();

    /** @brief Edits the selected connection profile. */
    void onEditConnection();

    /** @brief Connects to the configured external target. */
    void onConnectTo();

    /** @brief Displays connection debug information. */
    void onShowDebugInfo();

    /** @brief Switches to manual synchronization mode. */
    void onManualMode();

    /** @brief Transmits the current position/move to the linked game. */
    void onTransmitToGame();

    /** @brief Toggles automated click forwarding. */
    void onAutoClick();
};

#endif // MENU_CONNECTION_H
