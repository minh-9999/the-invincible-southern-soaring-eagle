#ifndef MENU_MOVE_H
#define MENU_MOVE_H

#include <QMainWindow>
#include <QObject>
#include <QTimer>
#include <QToolBar>

class ChessBoardWidget;
class QAction;

/**
 * @brief Manages move navigation, automated playback, undo, and redo operations.
 *
 * Routes navigation, playback, undo, and redo commands to the active board history.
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

    /** @brief Restores the state before the last workspace change. */
    void undo();

    /** @brief Restores the state after the last undone change. */
    void redo();

private:
    QMainWindow* m_mainWindow = nullptr;
    ChessBoardWidget* m_chessBoard = nullptr;
    QTimer* m_playbackTimer = nullptr;
    QAction* m_undoAction = nullptr;
    QAction* m_redoAction = nullptr;
};

#endif // MENU_MOVE_H
