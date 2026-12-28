#ifndef MENU_VIEW_H
#define MENU_VIEW_H

#include "../xiangqi/MoveNotation.h"
#include <QAction>
#include <QColor>
#include <QDockWidget>
#include <QEvent>
#include <QHash>
#include <QMainWindow>
#include <QMenu>
#include <QMenuBar>
#include <QObject>
#include <QTabWidget>
#include <QVector>

class QPlainTextEdit;
class QPushButton;
class QTableWidget;
class QTreeWidget;
class QComboBox;
class QLabel;
class ChessBoardWidget;

#include "../widgets/CustomToolBar.h"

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
    explicit MenuView(QMainWindow* mWindow, ChessBoardWidget* chessBoard,
                      QWidget* parent = nullptr);

    /**
     * @brief Creates the View menu and appends it to the main window menu bar.
     * @param window Main window receiving the menu.
     */
    void viewMenus(QMainWindow* window);

    /**
     * @brief Binds the primary and secondary toolbars so they can be toggled together.
     * @param tbar1 Primary CustomToolBar.
     */
    void bindToolBar(CustomToolBar* toolbar, QToolBar* connectionToolbar);

    /** @brief Clears or enables move display in book/SecondaryBook windows. */
    void setBookEnabled(bool enabled);

signals:
    void notationChanged(MoveNotation notation);

protected:
    bool eventFilter(QObject* watched, QEvent* event) override;

private slots:
    /** @brief Shows or hides the bound toolbars. */
    void toggleToolBar(bool checked);

    /** @brief Shows or hides the main window status bar. */
    void toggleStatusBar(bool checked);

    /** @brief Shows or hides the move list pane. */
    void toggleMoveListWindow(bool checked);

    /** @brief Shows or hides the engine output pane. */
    void toggleEngineWindow(bool checked);

    /** @brief Shows or hides the secondary engine output pane. */
    void toggleSecondaryEngineWindow(bool checked);

    /** @brief Shows or hides the opening book pane. */
    void togglebookWindow(bool checked);

    /** @brief Shows or hides the secondary book pane. */
    void toggleSecondaryBookWindow(bool checked);

    /** @brief Shows or hides the cloud book pane. */
    void toggleCloudBookWindow(bool checked);

    /** @brief Shows or hides the tournament pane. */
    void toggleTournamentWindow(bool checked);

    /** @brief Shows or hides the score trend graph pane. */
    void toggleTrendWindow(bool checked);

    /** @brief Saves the current UI layout scheme. */
    void saveCurrentScheme();

    /** @brief Deletes the selected UI layout scheme. */
    void deleteScheme();

    /** @brief Restores the default UI layout scheme. */
    void restoreDefaultScheme();

private:
    CustomToolBar* mtoolbar_1 = nullptr;
    QToolBar* m_connectionToolBar = nullptr;
    QMainWindow* mMainWindow = nullptr;
    ChessBoardWidget* mChessBoard = nullptr;
    QDockWidget* m_moveListDock = nullptr;
    QAction* m_moveListAction = nullptr;
    QPushButton* m_backToCblExplorerButton = nullptr;
    QTableWidget* m_moveListTable = nullptr;
    QTreeWidget* m_moveListBranchTree = nullptr;
    QPlainTextEdit* m_moveListComment = nullptr;
    QDockWidget* m_engineDock = nullptr;
    QAction* m_engineAction = nullptr;
    QDockWidget* m_secondaryEngineDock = nullptr;
    QAction* m_secondaryEngineAction = nullptr;
    MoveNotation m_moveNotation = MoveNotation::Chinese;
    struct AnalysisStatus
    {
        int depth = 0;
        QString move;
        QColor color;
        QString score;
        QString time;
        QString nps;
    };
    QHash<const QObject*, AnalysisStatus> m_analysisStatuses;
    QWidget* m_analysisStatusWidget = nullptr;
    QList<QLabel*> m_analysisStatusFields;
    void updateAnalysisStatus(const QObject* session, const QString& depth, const QString& score,
                              const QString& time, const QString& nps, const QString& move,
                              const QColor& color);
    void clearAnalysisStatus(const QObject* session);
    void refreshAnalysisStatusLabel();
    bool m_windowStateChanging = false;
    bool m_isClosing = false;

    // Book dock windows
    QDockWidget* m_bookDock = nullptr;
    QDockWidget* m_secondaryBookDock = nullptr;
    QTabWidget* m_bookTabs = nullptr;
    QWidget* m_cloudBookTab = nullptr;
    class QTableWidget* m_bookTable = nullptr;
    class QTableWidget* m_secondaryBookTable = nullptr;
    QAction* m_bookAction = nullptr;
    QAction* m_secondaryBookAction = nullptr;
    QAction* m_cloudBookAction = nullptr;
    QDockWidget* m_tournamentDock = nullptr;
    QAction* m_tournamentAction = nullptr;
    QDockWidget* m_trendDock = nullptr;
    QAction* m_trendAction = nullptr;

    void createBookDockWindows();
    void createSecondaryBookDockWindow();
    void createEngineDockWindow();
    void createSecondaryEngineDockWindow();
    void createMoveListDockWindow();
    void refreshMoveListDock();
    void createTournamentDockWindow();
    void createTrendDockWindow();
};

#endif // MENU_VIEW_H
