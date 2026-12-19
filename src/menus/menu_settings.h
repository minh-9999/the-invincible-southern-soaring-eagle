#ifndef MENU_SETTINGS_H
#define MENU_SETTINGS_H

#include "../chess/clockwidget.h"

#include <QAction>
#include <QIcon>
#include <QLabel>
#include <QMainWindow>
#include <QMediaPlayer>
#include <QMenu>
#include <QObject>
#include <QSoundEffect>
#include <QWidget>

class ChessBoardWidget;
class BackgroundWidget;

/**
 * @brief Manages application settings, sound playback, clock visibility, and theme options.
 *
 * Persists user preferences (sound, clock visibility, always-on-top) via QSettings
 * and preloads all game sound effects with qrc fallback.
 */
class MenuSettings : public QObject
{
    Q_OBJECT

public:
    /**
     * @brief Constructs MenuSettings, restores persisted flags, and preloads sounds.
     * @param chessBoard Target chessboard widget.
     * @param backgroundWidget Central background widget providing theme actions.
     * @param clock Two-player clock widget controlled by "Show Clock".
     */
    explicit MenuSettings(ChessBoardWidget* chessBoard, BackgroundWidget* backgroundWidget,
                          ClockWidget* clock);

    /**
     * @brief Creates the Settings menu and appends it to the main window menu bar.
     * @param window Main window hosting the menu bar.
     * @param boardWidget Chessboard widget contributing board/theme actions.
     * @param backgroundWidget Background widget contributing background actions.
     */
    void settingsMenus(QMainWindow* window, ChessBoardWidget* boardWidget,
                       BackgroundWidget* backgroundWidget);

    /** @brief Ensures the clock widget stays at its fixed compact sizeHint(). */
    void setupClockGeometry();

    /** @brief Loads all game sound effects from local sound/ directory or embedded qrc resources.
     */
    void loadSounds();

private:
    ChessBoardWidget* m_chessBoard = nullptr;
    BackgroundWidget* m_backgroundWidget = nullptr;

    bool enableSound = true; ///< Whether sound effects are enabled.
    bool showClock = false;  ///< Whether the clock widget is visible.
    bool winTop = false;     ///< Whether the main window stays on top.

    QMap<QString, QMediaPlayer*>
        mediaPlayers; ///< Fallback players for unsupported QSoundEffect formats.
    QMap<QString, QSoundEffect*> soundEffects; ///< Low-latency preloaded sound effects.

    ClockWidget* clockWidget = nullptr;

    void onToggleArrow(bool checked);
    void onToggleCoordinate(bool checked);
    void onChangePieceSize(int size);
    void onToggleBackground(bool checked);
    void onChangeBackground();

public slots:
    /**
     * @brief Enables or disables sound playback and persists the choice.
     * @param enabled True to enable and reload sounds, false to mute and free resources.
     */
    void setEnableSound(bool enabled);

    /**
     * @brief Plays the named sound effect (e.g. "begin", "pick", "move", "eat", "check", "end",
     * "engine", "undo").
     * @param soundName Sound key without file extension.
     */
    void playSound(const QString& soundName);

    /**
     * @brief Shows or hides the clock widget, syncs menu checkmarks, and saves the preference.
     * @param enabled True to show the clock, false to hide it.
     */
    void setShowClock(bool enabled);

    /**
     * @brief Toggles the WindowStaysOnTopHint flag on the main window and saves the preference.
     * @param enabled True to keep the window on top.
     */
    void setWindowTopmost(bool enabled);

    /** @brief Opens the advanced/other settings dialog (placeholder). */
    void showOtherSettings();

    /** @brief Prompts the user to load a custom board image. */
    void onLoadCustomBoard();

    /** @brief Prompts the user to load a custom piece set folder. */
    void onLoadCustomPieces();

    /** @brief Resets board and piece themes back to defaults. */
    void onResetCustomTheme();
};

#endif // MENU_SETTINGS_H
