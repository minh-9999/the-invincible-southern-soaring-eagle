#ifndef BACKGROUNDWIDGET_H
#define BACKGROUNDWIDGET_H

#include <QAction>
#include <QActionGroup>
#include <QList>
#include <QMenu>
#include <QPixmap>
#include <QStringList>
#include <QWidget>

/**
 * @brief Central container widget that renders a customizable background behind the board.
 *
 * Supports Normal, Stretch, and Tile display modes, visibility toggling, cycling
 * through local or embedded background images, and persisting preferences via QSettings.
 */
class BackgroundWidget : public QWidget
{
    Q_OBJECT

public:
    /** @brief Display scaling mode for the background image. */
    enum class BackgroundMode
    {
        Normal = 0,  ///< Draw the image at its original resolution from the top-left corner.
        Stretch = 1, ///< Stretch the image to fill the entire widget area.
        Tile = 2     ///< Repeat the image as tiles across the widget area.
    };

private:
    QString baseImagePath;
    QString currentBackgroundPath;

public:
    QAction* showClockAction = nullptr;
    QAction* toggleBackgroundAction = nullptr;
    QAction* changeBackgroundAction = nullptr;
    QMenu* backgroundModeMenu = nullptr;
    QActionGroup* backgroundModeGroup = nullptr;
    QAction* modeNormalAction = nullptr;
    QAction* modeStretchAction = nullptr;
    QAction* modeTileAction = nullptr;
    QList<QAction*> m_settingsContextActions;
    QList<QAction*> m_viewContextActions;

    /**
     * @brief Constructs the BackgroundWidget, initializes actions/menus, and restores settings.
     * @param parent Optional parent widget.
     */
    explicit BackgroundWidget(QWidget* parent = nullptr);

    bool isBackgroundVisible = true; ///< Whether the background image is currently drawn.
    BackgroundMode backgroundMode = BackgroundMode::Stretch; ///< Active rendering mode.
    QPixmap backgroundImage;        ///< Currently loaded background pixmap.
    QStringList backgroundImages;   ///< List of available background image paths.
    int currentBackgroundIndex = 0; ///< Index of the next image to load when cycling.

    /**
     * @brief Changes the background rendering mode, updates checkmarks, and saves settings.
     * @param mode Desired BackgroundMode.
     */
    void setBackgroundMode(BackgroundMode mode);

    /** @brief Shares Settings and View actions with the background context menu. */
    void setContextMenuActionGroups(const QList<QAction*>& settingsActions,
                                    const QList<QAction*>& viewActions);

    /**
     * @brief Shows or hides the background image and saves settings.
     * @param visible True to show the background, false to hide it.
     */
    void setBackgroundVisible(bool visible);

    /** @brief Restores background visibility, mode, and image path from QSettings. */
    void loadSettings();

    /** @brief Persists background visibility, mode, and image path to QSettings. */
    void saveSettings() const;

protected:
    /** @brief Draws the background image according to the active BackgroundMode. */
    void paintEvent(QPaintEvent* event) override;

    /**
     * @brief Displays the right-click context menu for clock and background options.
     * @param pos Click position in widget coordinates.
     */
    void showContextMenu(const QPoint& pos);

    /** @brief Cycles to the next available background image and saves it. */
    void changeBackground();

    /**
     * @brief Scans the specified folder for supported image files (with qrc fallback).
     * @param folderPath Directory path to scan for background images.
     */
    void initBackgroundImages(const QString& folderPath);

    /** @brief Toggles background visibility on or off. */
    void toggleBackground();

signals:
    /**
     * @brief Emitted when background visibility changes.
     * @param visible New visibility state.
     */
    void backgroundToggled(bool visible);

    /**
     * @brief Emitted when the background display mode changes.
     * @param mode New BackgroundMode.
     */
    void backgroundModeChanged(BackgroundMode mode);

    /**
     * @brief Emitted when the user toggles "Show Clock" from the background context menu.
     * @param visible Desired clock visibility state.
     */
    void showClockToggled(bool visible);
};

#endif // BACKGROUNDWIDGET_H
