#ifndef MENU_MOVE_H
#define MENU_MOVE_H

#include "../game/game_state.h"

#include <QMainWindow>
#include <QObject>
#include <QTimer>
#include <QToolBar>

class ChessBoardWidget;

/**
 * @brief Manages move navigation, automated playback, and undo operations.
 *
 * Owns the GameState history and playback QTimer shared between the Move menu
 * and the main toolbar.
 */
class MenuMove : public QObject
{
    Q_OBJECT

public:
    /**
     * @brief Constructs a MenuMove controller and initializes the playback timer.
     * @param mainWindow Parent main window hosting the menu bar.
     * @param chessBoard Target chessboard widget updated on navigation events.
     */
    explicit MenuMove(QMainWindow* mainWindow, ChessBoardWidget* chessBoard);

    /**
     * @brief Creates the Move menu and appends it to the main window menu bar.
     */
    void moveMenus();

    /**
     * @brief Adds move navigation and playback actions to the specified toolbar.
     * @param toolbar Toolbar to populate with actions.
     * @param parent Parent widget for the created QAction objects.
     */
    void addMoveActionsToToolBar(QToolBar* toolbar, QWidget* parent);

public slots:
    /** @brief Jumps to the initial position (before the first move). */
    void goToFirst();

    /** @brief Jumps to the final position (after the last recorded move). */
    void goToLast();

    /** @brief Steps backward by one move in history. */
    void stepBack();

    /** @brief Steps forward by one move in history. */
    void stepForward();

    /** @brief Starts or stops automatic move playback at a fixed interval. */
    void togglePlayback();

    /** @brief Undoes the last move and requests the undo sound effect. */
    void undoMove();

    /** @brief Rebuilds the chessboard state up to the current history index and repaints. */
    void updateBoardUI();

private:
    QMainWindow* m_mainWindow = nullptr;
    ChessBoardWidget* m_chessBoard = nullptr;
    GameState m_game;
    QTimer* m_playbackTimer = nullptr;
};

#endif // MENU_MOVE_H
