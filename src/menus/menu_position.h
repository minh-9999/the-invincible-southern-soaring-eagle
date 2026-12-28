#ifndef MENU_POSITION_H
#define MENU_POSITION_H

#include <QDockWidget>
#include <QMainWindow>
#include <QObject>
#include <QToolBar>

class ChessBoardWidget;

/**
 * @brief Manages the Position menu and its corresponding toolbar actions.
 *
 * Provides position editing, board reversal, and clipboard copy/paste
 * operations for board positions and move lists.
 */
class MenuPosition : public QObject
{
    Q_OBJECT

public:
    /**
     * @brief Constructs a MenuPosition controller.
     * @param mainWindow Parent main window hosting the menu bar and dialogs.
     * @param chessBoard Target chessboard widget operated on by position actions.
     */
    explicit MenuPosition(QMainWindow* mainWindow, ChessBoardWidget* chessBoard);

    /**
     * @brief Creates the Position menu and appends it to the main window menu bar.
     */
    void positionMenus();

    /**
     * @brief Adds position-related actions to the specified toolbar.
     * @param toolbar Toolbar to populate with actions.
     * @param parent Parent widget for the created QAction objects.
     */
    void addPositionActionsToToolBar(QToolBar* toolbar);

public slots:
    /** @brief Opens the position editing prompt. */
    void editPosition();

    /** @brief Toggles the active side to move (Red <-> Black). */
    void exchangeTurn();

    /** @brief Rotates/reverses the chessboard orientation. */
    void reverseBoard();

    /** @brief Copies the current board position data to the system clipboard. */
    void copyPosition();

    /** @brief Copies the current move list to the system clipboard. */
    void copyMoveList();

    /** @brief Pastes a position or move list from the system clipboard onto the board. */
    void pastePosition();

private:
    QMainWindow* m_mainWindow = nullptr;
    ChessBoardWidget* m_chessBoard = nullptr;
    QWidget* m_editPosPanel = nullptr;
    QList<class QPushButton*> m_editPieceButtons;
    QAction* m_editPosAction = nullptr;
    QAction* m_exchangeTurnAction = nullptr;
    QAction* m_reverseBoardAction = nullptr;
    QAction* m_copyPositionAction = nullptr;
    QAction* m_copyMovesAction = nullptr;
    QAction* m_pastePositionAction = nullptr;
    bool m_isEditing = false;

    void setEditMode(bool editing);
    void updateEditPaletteSizes();
    bool eventFilter(QObject* watched, QEvent* event) override;
};

#endif // MENU_POSITION_H
