#ifndef MENU_VIEW_H
#define MENU_VIEW_H

#include <QAction>
#include <QMainWindow>
#include <QMenu>
#include <QMenuBar>
#include <QObject>

#include "../chess/CustomToolBar_2.h"

/**
 * @brief Manages the View menu, toggling visibility of toolbars, status bar, and auxiliary panes.
 */
class MenuView : public QObject
{
    Q_OBJECT

public:
    /**
     * @brief Constructs a MenuView controller.
     * @param mWindow Main window whose UI elements are controlled.
     * @param parent Optional parent QObject.
     */
    explicit MenuView(QMainWindow* mWindow, QWidget* parent = nullptr);

    /**
     * @brief Creates the View menu and appends it to the main window menu bar.
     * @param window Main window receiving the menu.
     */
    void viewMenus(QMainWindow* window);

    /**
     * @brief Binds the primary and secondary toolbars so they can be toggled together.
     * @param tbar1 Primary CustomToolBar.
     * @param tbar2 Secondary CustomToolBar_2.
     */
    void bindToolBars(CustomToolBar* tbar1, CustomToolBar_2* tbar2);

private slots:
    /** @brief Shows or hides the bound toolbars. */
    void toggleToolBar(bool checked);

    /** @brief Shows or hides the main window status bar. */
    void toggleStatusBar(bool checked);

    /** @brief Shows or hides the move list pane. */
    void toggleMoveListWindow(bool checked);

    /** @brief Shows or hides the engine output pane. */
    void toggleEngineWindow(bool checked);

    /** @brief Shows or hides the opening book pane. */
    void toggleOpenBookWindow(bool checked);

    /** @brief Shows or hides the secondary book pane. */
    void toggleSecondaryBookWindow(bool checked);

    /** @brief Shows or hides the cloud book pane. */
    void toggleCloudBookWindow(bool checked);

    /** @brief Saves the current UI layout scheme. */
    void saveCurrentScheme();

    /** @brief Deletes the selected UI layout scheme. */
    void deleteScheme();

    /** @brief Restores the default UI layout scheme. */
    void restoreDefaultScheme();

private:
    CustomToolBar* mtoolbar_1 = nullptr;
    CustomToolBar_2* mtoolbar_2 = nullptr;
    QMainWindow* mMainWindow = nullptr;
};

#endif // MENU_VIEW_H
