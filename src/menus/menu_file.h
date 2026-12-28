#ifndef MENU_FILE_H
#define MENU_FILE_H

#include <QMainWindow>
#include <QMenu>
#include <QObject>
#include <QToolBar>

class ChessBoardWidget;

/**
 * @brief Manages the File menu, file toolbar actions, game I/O, and recent files history.
 */
class MenuFile : public QObject
{
    Q_OBJECT

public:
    /**
     * @brief Constructs a MenuFile controller.
     * @param mainWindow Parent main window hosting menus and file dialogs.
     * @param chessBoard Target ChessBoardWidget for loading and saving games.
     */
    explicit MenuFile(QMainWindow* mainWindow, ChessBoardWidget* chessBoard);

    /**
     * @brief Creates the File menu, populates Recent Files, and appends it to the menu bar.
     * @return Pointer to the created QMenu.
     */
    QMenu* fileMenus();

    /**
     * @brief Adds New, Open, Save, and Save As actions to the given toolbar.
     * @param toolBar Toolbar to populate.
     */
    void addFileActionsToToolBar(QToolBar* toolBar);

    /** @brief Loads a game file selected by the user or passed from a file association. */
    bool openFile(const QString& fileName);

    /** @brief Refreshes the Recent Files submenu from QSettings. */
    void updateRecentFiles();

    /**
     * @brief Prepends a file path to the persisted Recent Files list.
     * @param fileName Full path to the opened or saved game file.
     */
    void addRecentFile(const QString& fileName);

signals:
    /** @brief Emitted when a new game is started via the File menu or toolbar. */
    void newGameStarted();

    /**
     * @brief Emitted after a game file has been opened.
     * @param fileName Full path to the opened file.
     */
    void fileOpened(const QString& fileName);

private slots:
    /** @brief Resets the board for a new game and emits newGameStarted(). */
    void newGame();

    /** @brief Prompts the user to select and open a game file. */
    void openGame();

    /** @brief Saves to the current file path, or calls saveGameAs() if none is set. */
    void saveGame();

    /** @brief Prompts for a destination file path and saves the game. */
    void saveGameAs();

    /** @brief Opens the Game Properties dialog. */
    void showGameProperties();

    /** @brief Opens the File Association dialog. */
    void showFileAssociation();

    /** @brief Loads the file associated with the triggered recent-file action. */
    void openRecentFile();

private:
    QMainWindow* m_mainWindow = nullptr;
    ChessBoardWidget* m_chessBoard = nullptr;

    QString currentFileName; ///< Path of the currently active game file.

    QMenu* recentFilesMenu = nullptr;
    QList<QAction*> recentFileActions;
    QStringList recentFiles;
    enum
    {
        MaxRecentFiles = 10
    };
};

#endif // MENU_FILE_H
