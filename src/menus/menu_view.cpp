// MenuView implementation: toggles visibility of toolbars, status bar, and auxiliary panes.
#include "menu_view.h"
#include "../dialogs/engine_branch_settings_dialog.h"
#include "../docks/dock_style.h"
#include "../widgets/BackgroundWidget.h"
#include "../xiangqi/ChessBoardWidget.h"
#include "menu_utils.h"

#include "../widgets/CustomToolBar.h"
#include <QActionGroup>
#include <QCheckBox>
#include <QColorDialog>
#include <QComboBox>
#include <QDebug>
#include <QFrame>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QIcon>
#include <QIntValidator>
#include <QLabel>
#include <QMessageBox>
#include <QMouseEvent>
#include <QPainter>
#include <QPlainTextEdit>
#include <QPushButton>
#include <QRegularExpression>
#include <QScrollArea>
#include <QSettings>
#include <QSignalBlocker>
#include <QSpinBox>
#include <QSplitter>
#include <QStatusBar>
#include <QTabBar>
#include <QTableWidget>
#include <QTimer>
#include <QToolBar>
#include <QToolButton>
#include <QTreeWidget>
#include <QUuid>
#include <QVBoxLayout>

MenuView::MenuView(QMainWindow* mWindow, ChessBoardWidget* chessBoard, QWidget* parent)
    : QObject(parent), mMainWindow(mWindow), mChessBoard(chessBoard)
{
    if (mChessBoard)
        connect(mChessBoard, &ChessBoardWidget::analysisModeChanged, this,
                [this](bool enabled)
                {
                    if (enabled)
                    {
                        m_analysisStatuses.clear();
                        refreshAnalysisStatusLabel();
                    }
                });
}

void MenuView::viewMenus(QMainWindow* window)
{
    // Let users place docks beside one another in nested splits instead of
    // making every drop onto an occupied dock area replace/stack its contents.
    window->setDockOptions(QMainWindow::AllowNestedDocks | QMainWindow::AllowTabbedDocks |
                           QMainWindow::AnimatedDocks);
    window->setDockNestingEnabled(true);
    QMenu* viewMenu = new QMenu(tr("View"), window);

    QAction* toolbarAction = viewMenu->addAction(tr("ToolBar"));
    toolbarAction->setCheckable(true);
    toolbarAction->setChecked(true);

    QAction* statusBarAction = viewMenu->addAction(tr("StatusBar"));
    statusBarAction->setCheckable(true);
    statusBarAction->setChecked(true);

    // viewMenu->addSeparator();
    MenuUtils::addFullWidthSeparator(viewMenu, 2);

    QAction* moveListAction = viewMenu->addAction(tr("MoveList Window"));
    moveListAction->setCheckable(true);
    QSettings viewSettings(QStringLiteral("XiangqiApp"), QStringLiteral("Preferences"));
    moveListAction->setChecked(
        viewSettings.value(QStringLiteral("view/moveListVisible"), false).toBool());
    m_moveListAction = moveListAction;

    QAction* engineWindowAction = viewMenu->addAction(tr("Engine Window"));
    engineWindowAction->setCheckable(true);
    engineWindowAction->setChecked(
        viewSettings.value(QStringLiteral("view/engineVisible"), false).toBool());
    m_engineAction = engineWindowAction;

    QAction* secondaryEngineWindowAction = viewMenu->addAction(tr("SecondaryEngine Window"));
    secondaryEngineWindowAction->setCheckable(true);
    secondaryEngineWindowAction->setChecked(
        viewSettings.value(QStringLiteral("view/secondaryEngineVisible"), false).toBool());
    m_secondaryEngineAction = secondaryEngineWindowAction;

    QAction* bookWindowAction = viewMenu->addAction(tr("Book Window"));
    bookWindowAction->setCheckable(true);
    bookWindowAction->setChecked(
        viewSettings.value(QStringLiteral("view/bookVisible"), false).toBool());
    m_bookAction = bookWindowAction;

    QAction* secondaryBookWindowAction = viewMenu->addAction(tr("SecondaryBook Window"));
    secondaryBookWindowAction->setCheckable(true);
    secondaryBookWindowAction->setChecked(
        viewSettings.value(QStringLiteral("view/secondaryBookVisible"), false).toBool());
    m_secondaryBookAction = secondaryBookWindowAction;

    QAction* cloudBookWindowAction = viewMenu->addAction(tr("CloudBook Window"));
    cloudBookWindowAction->setCheckable(true);
    cloudBookWindowAction->setChecked(
        viewSettings.value(QStringLiteral("view/cloudBookVisible"), false).toBool());
    m_cloudBookAction = cloudBookWindowAction;

    QAction* tournamentWindowAction = viewMenu->addAction(tr("Tournament Window"));
    tournamentWindowAction->setCheckable(true);
    tournamentWindowAction->setChecked(
        viewSettings.value(QStringLiteral("view/tournamentVisible"), false).toBool());
    m_tournamentAction = tournamentWindowAction;

    QAction* trendWindowAction = viewMenu->addAction(tr("Trend Window"));
    trendWindowAction->setIcon(QIcon(QStringLiteral(":/icons/trend_window.png")));
    trendWindowAction->setCheckable(true);
    trendWindowAction->setChecked(
        viewSettings.value(QStringLiteral("view/trendVisible"), false).toBool());
    m_trendAction = trendWindowAction;

    // viewMenu->addSeparator();
    MenuUtils::addFullWidthSeparator(viewMenu, 2);

    QMenu* notationMenu = viewMenu->addMenu(tr("Notation"));
    notationMenu->setIcon(QIcon(QStringLiteral(":/icons/notation.png")));
    auto* notationGroup = new QActionGroup(notationMenu);
    notationGroup->setExclusive(true);
    const int savedNotation = viewSettings.value(QStringLiteral("view/notation"), 0).toInt();
    m_moveNotation = savedNotation >= 0 && savedNotation <= 2
                         ? static_cast<MoveNotation>(savedNotation)
                         : MoveNotation::Chinese;
    const auto addNotation =
        [this, notationMenu, notationGroup](const QString& text, MoveNotation mode)
    {
        QAction* action = notationMenu->addAction(text);
        action->setCheckable(true);
        notationGroup->addAction(action);
        action->setChecked(m_moveNotation == mode);
        connect(action, &QAction::triggered, this,
                [this, mode]()
                {
                    m_moveNotation = mode;
                    QSettings settings(QStringLiteral("XiangqiApp"), QStringLiteral("Preferences"));
                    settings.setValue(QStringLiteral("view/notation"), static_cast<int>(mode));
                    refreshAnalysisStatusLabel();
                    emit notationChanged(mode);
                });
    };
    addNotation(tr("Chinese (中文)"), MoveNotation::Chinese);
    addNotation(tr("English / WXF"), MoveNotation::Wxf);
    addNotation(tr("Coordinate / ICCS"), MoveNotation::Coordinate);

    QMenu* schemeMenu = viewMenu->addMenu(tr("Window Scheme"));

    QAction* saveSchemeAction = schemeMenu->addAction(tr("Save Current Scheme"));
    QAction* deleteSchemeAction = schemeMenu->addAction(tr("Delete A Scheme"));
    QAction* restoreDefaultSchemeAction = schemeMenu->addAction(tr("Restore Default Scheme"));

    // Default shortcuts for actions without an existing binding.
    toolbarAction->setShortcut(QKeySequence("Ctrl+Alt+1"));
    statusBarAction->setShortcut(QKeySequence("Ctrl+Alt+2"));
    moveListAction->setShortcut(QKeySequence("Ctrl+Alt+3"));
    engineWindowAction->setShortcut(QKeySequence("Ctrl+Alt+4"));
    secondaryEngineWindowAction->setShortcut(QKeySequence("Ctrl+Alt+5"));
    bookWindowAction->setShortcut(QKeySequence("Ctrl+Alt+6"));
    secondaryBookWindowAction->setShortcut(QKeySequence("Ctrl+Alt+7"));
    cloudBookWindowAction->setShortcut(QKeySequence("Ctrl+Alt+8"));
    tournamentWindowAction->setShortcut(QKeySequence("Ctrl+Alt+9"));
    trendWindowAction->setShortcut(QKeySequence("Ctrl+Alt+0"));
    saveSchemeAction->setShortcut(QKeySequence("Ctrl+Alt+Shift+S"));
    deleteSchemeAction->setShortcut(QKeySequence("Ctrl+Alt+Shift+D"));
    restoreDefaultSchemeAction->setShortcut(QKeySequence("Ctrl+Alt+Shift+R"));

    window->menuBar()->addMenu(viewMenu);
    window->installEventFilter(this);

    connect(toolbarAction, &QAction::toggled, this, &MenuView::toggleToolBar);
    connect(statusBarAction, &QAction::toggled, this, &MenuView::toggleStatusBar);
    connect(moveListAction, &QAction::toggled, this, &MenuView::toggleMoveListWindow);
    connect(engineWindowAction, &QAction::toggled, this, &MenuView::toggleEngineWindow);
    connect(secondaryEngineWindowAction, &QAction::toggled, this,
            &MenuView::toggleSecondaryEngineWindow);
    connect(bookWindowAction, &QAction::toggled, this, &MenuView::togglebookWindow);
    connect(secondaryBookWindowAction, &QAction::toggled, this,
            &MenuView::toggleSecondaryBookWindow);
    connect(cloudBookWindowAction, &QAction::toggled, this, &MenuView::toggleCloudBookWindow);
    connect(tournamentWindowAction, &QAction::toggled, this, &MenuView::toggleTournamentWindow);
    connect(trendWindowAction, &QAction::toggled, this, &MenuView::toggleTrendWindow);
    const auto persistDockVisibility = [this](QAction* action, const QString& key)
    {
        connect(action, &QAction::toggled, this,
                [this, key](bool visible)
                {
                    if (m_windowStateChanging || m_isClosing)
                        return;
                    QSettings settings(QStringLiteral("XiangqiApp"), QStringLiteral("Preferences"));
                    settings.setValue(key, visible);
                });
    };
    persistDockVisibility(moveListAction, QStringLiteral("view/moveListVisible"));
    persistDockVisibility(engineWindowAction, QStringLiteral("view/engineVisible"));
    persistDockVisibility(secondaryEngineWindowAction,
                          QStringLiteral("view/secondaryEngineVisible"));
    persistDockVisibility(bookWindowAction, QStringLiteral("view/bookVisible"));
    persistDockVisibility(secondaryBookWindowAction, QStringLiteral("view/secondaryBookVisible"));
    persistDockVisibility(cloudBookWindowAction, QStringLiteral("view/cloudBookVisible"));
    persistDockVisibility(tournamentWindowAction, QStringLiteral("view/tournamentVisible"));
    persistDockVisibility(trendWindowAction, QStringLiteral("view/trendVisible"));
    if (auto* background = qobject_cast<BackgroundWidget*>(window->centralWidget()))
        background->setContextMenuActionGroups(
            {}, {moveListAction, engineWindowAction, secondaryEngineWindowAction, bookWindowAction,
                 secondaryBookWindowAction, cloudBookWindowAction, tournamentWindowAction,
                 trendWindowAction, notationMenu->menuAction()});
    connect(saveSchemeAction, &QAction::triggered, this, &MenuView::saveCurrentScheme);
    connect(deleteSchemeAction, &QAction::triggered, this, &MenuView::deleteScheme);
    connect(restoreDefaultSchemeAction, &QAction::triggered, this, &MenuView::restoreDefaultScheme);

    m_windowStateChanging = true;
    createMoveListDockWindow();
    createBookDockWindows();
    createEngineDockWindow();
    createSecondaryEngineDockWindow();
    createTournamentDockWindow();
    createTrendDockWindow();

    // Apply the user's saved visibility after every dock has been created and
    // the deferred initial dock layout has run.
    QTimer::singleShot(0, mMainWindow,
                       [this]()
                       {
                           if (!mMainWindow)
                               return;
                           if (m_moveListDock && m_moveListAction)
                               m_moveListDock->setVisible(m_moveListAction->isChecked());
                           if (m_engineDock && m_engineAction)
                               m_engineDock->setVisible(m_engineAction->isChecked());
                           if (m_secondaryEngineDock && m_secondaryEngineAction)
                               m_secondaryEngineDock->setVisible(
                                   m_secondaryEngineAction->isChecked());
                           if (m_bookDock && m_bookAction)
                               m_bookDock->setVisible(m_bookAction->isChecked());
                           if (m_secondaryBookDock && m_secondaryBookAction)
                               m_secondaryBookDock->setVisible(m_secondaryBookAction->isChecked());
                           if (m_tournamentDock && m_tournamentAction)
                               m_tournamentDock->setVisible(m_tournamentAction->isChecked());
                           if (m_trendDock && m_trendAction)
                               m_trendDock->setVisible(m_trendAction->isChecked());
                           m_windowStateChanging = false;
                       });
}

bool MenuView::eventFilter(QObject* watched, QEvent* event)
{
    if (watched == mMainWindow && event->type() == QEvent::Close)
    {
        // Ignore transient dock hide events emitted by Qt while closing the window
        // so saved View menu check states are not overwritten with false.
        m_isClosing = true;
        m_windowStateChanging = true;
    }
    if (watched == mMainWindow && event->type() == QEvent::WindowStateChange)
    {
        // Qt can report dock visibility changes while the main window is
        // switching between maximized and restored states. Keep those
        // transient notifications from unchecking the user's pane actions.
        m_windowStateChanging = true;
        QTimer::singleShot(
            0, this,
            [this]()
            {
                if (!mMainWindow)
                    return;
                if (m_moveListDock)
                    m_moveListDock->setVisible(m_moveListAction && m_moveListAction->isChecked());
                if (m_engineDock)
                    m_engineDock->setVisible(m_engineAction && m_engineAction->isChecked());
                if (m_bookDock && m_bookAction && m_bookAction->isChecked())
                    m_bookDock->show();
                if (m_secondaryBookDock && m_secondaryBookAction &&
                    m_secondaryBookAction->isChecked())
                    m_secondaryBookDock->show();
                if (m_bookDock && m_engineDock && m_moveListDock)
                    mMainWindow->resizeDocks({m_bookDock, m_engineDock, m_moveListDock},
                                             {300, 360, 460}, Qt::Vertical);
                m_windowStateChanging = false;
            });
    }
    return QObject::eventFilter(watched, event);
}

void MenuView::createTournamentDockWindow()
{
    if (!mMainWindow || m_tournamentDock)
        return;

    m_tournamentDock = new QDockWidget(tr("Tournament"), mMainWindow);
    m_tournamentDock->setObjectName("TournamentDock");

    QWidget* container = new QWidget(m_tournamentDock);
    QVBoxLayout* mainLayout = new QVBoxLayout(container);
    mainLayout->setContentsMargins(4, 4, 4, 4);
    mainLayout->setSpacing(6);

    // Toolbar row: action icons + After End combobox
    QToolBar* toolBar = new QToolBar(container);
    toolBar->setIconSize(QSize(18, 18));
    toolBar->setStyleSheet("QToolBar { spacing: 8px; }");
    QAction* continueAct = toolBar->addAction(QIcon(":/icons/play.png"), tr("Continue Tournament"));
    continueAct->setToolTip(tr("Continue Tournament"));
    QAction* openFolderAct =
        toolBar->addAction(QIcon(":/icons/open.png"), tr("Open Tournament Folder"));
    openFolderAct->setToolTip(tr("Open Tournament Folder"));
    QAction* openReportAct =
        toolBar->addAction(QIcon(":/icons/new.png"), tr("Open Tournament Report"));
    openReportAct->setToolTip(tr("Open Tournament Report"));
    QAction* manualJudgeAct = toolBar->addAction(QIcon(":/icons/manual.png"), tr("Manual Judge"));
    manualJudgeAct->setToolTip(tr("Manual Judge"));

    toolBar->addSeparator();
    QWidget* spacer = new QWidget(toolBar);
    spacer->setFixedWidth(8);
    toolBar->addWidget(spacer);
    toolBar->addWidget(new QLabel(tr("After End: "), toolBar));

    QComboBox* afterEndCombo = new QComboBox(toolBar);
    afterEndCombo->addItems({tr("No Action"), tr("Exit App"), tr("Shut Down")});
    toolBar->addWidget(afterEndCombo);
    mainLayout->addWidget(toolBar);

    // Standings table
    QTableWidget* standingsTable = new QTableWidget(0, 7, container);
    standingsTable->setHorizontalHeaderLabels(
        {tr("Rank"), tr("Engine"), tr("Win"), tr("Draw"), tr("Lost"), tr("Win %"), tr("ΔElo")});
    standingsTable->setSelectionBehavior(QAbstractItemView::SelectRows);
    standingsTable->setEditTriggers(QAbstractItemView::NoEditTriggers);
    standingsTable->verticalHeader()->setVisible(false);
    standingsTable->horizontalHeader()->setStretchLastSection(true);
    mainLayout->addWidget(standingsTable, 1);

    // Bottom tabs: Matches & Statistics
    QTabWidget* tabs = new QTabWidget(container);

    QTableWidget* matchesTable = new QTableWidget(0, 4, tabs);
    matchesTable->setHorizontalHeaderLabels({tr("No."), tr("Red"), tr("Black"), tr("Status")});
    matchesTable->setSelectionBehavior(QAbstractItemView::SelectRows);
    matchesTable->setEditTriggers(QAbstractItemView::NoEditTriggers);
    matchesTable->verticalHeader()->setVisible(false);
    matchesTable->horizontalHeader()->setStretchLastSection(true);
    tabs->addTab(matchesTable, tr("Matches"));

    QTableWidget* statsTable = new QTableWidget(0, 6, tabs);
    statsTable->setHorizontalHeaderLabels(
        {tr("Engine"), tr("Engine"), tr("Win"), tr("Draw"), tr("Lost"), tr("Win %")});
    statsTable->setSelectionBehavior(QAbstractItemView::SelectRows);
    statsTable->setEditTriggers(QAbstractItemView::NoEditTriggers);
    statsTable->verticalHeader()->setVisible(false);
    statsTable->horizontalHeader()->setStretchLastSection(true);
    tabs->addTab(statsTable, tr("Statistics"));

    mainLayout->addWidget(tabs, 1);

    m_tournamentDock->setWidget(container);
    mMainWindow->addDockWidget(Qt::RightDockWidgetArea, m_tournamentDock);
    m_tournamentDock->hide();

    connect(m_tournamentDock, &QDockWidget::visibilityChanged, this,
            [this](bool visible)
            {
                if (m_tournamentAction && m_tournamentAction->isChecked() != visible)
                {
                    m_tournamentAction->setChecked(visible);
                }
            });
}

namespace
{
class TrendGraphWidget : public QWidget
{
public:
    explicit TrendGraphWidget(QWidget* parent = nullptr) : QWidget(parent)
    {
        setMinimumSize(220, 160);
    }

protected:
    void paintEvent(QPaintEvent* /*event*/) override
    {
        QPainter p(this);
        p.fillRect(rect(), Qt::white);

        // Border frame
        p.setPen(QColor(160, 160, 160));
        p.drawRect(rect().adjusted(0, 0, -1, -1));

        // Center zero line (magenta)
        const int midY = height() / 2;
        p.setPen(QPen(QColor(255, 0, 255), 1.5));
        p.drawLine(1, midY, width() - 2, midY);

        // +500 / -500 scale labels
        QFont f = font();
        f.setPointSize(20);
        p.setFont(f);
        p.setPen(QColor(165, 165, 165));
        p.drawText(QPoint(8, 30), QStringLiteral("+500"));
        p.drawText(QPoint(8, height() - 10), QStringLiteral("-500"));
    }
};
} // namespace

void MenuView::createTrendDockWindow()
{
    if (!mMainWindow || m_trendDock)
        return;

    m_trendDock = new QDockWidget(tr("Trend"), mMainWindow);
    m_trendDock->setObjectName("TrendDock");

    TrendGraphWidget* graph = new TrendGraphWidget(m_trendDock);
    m_trendDock->setWidget(graph);

    mMainWindow->addDockWidget(Qt::RightDockWidgetArea, m_trendDock);
    m_trendDock->hide();

    connect(m_trendDock, &QDockWidget::visibilityChanged, this,
            [this](bool visible)
            {
                if (!m_windowStateChanging && !m_isClosing && m_trendAction &&
                    m_trendAction->isChecked() != visible)
                {
                    m_trendAction->setChecked(visible);
                }
            });
}

void MenuView::bindToolBar(CustomToolBar* toolbar, QToolBar* connectionToolbar)
{
    mtoolbar_1 = toolbar;
    m_connectionToolBar = connectionToolbar;
}

void MenuView::toggleToolBar(bool checked)
{
    if (mtoolbar_1)
        mtoolbar_1->setVisible(checked);
    if (m_connectionToolBar)
        m_connectionToolBar->setVisible(checked);
}

void MenuView::toggleStatusBar(bool checked)
{
    if (!mMainWindow)
        return;

    checked ? mMainWindow->statusBar()->show() : mMainWindow->statusBar()->hide();
}

void MenuView::toggleMoveListWindow(bool checked)
{
    if (m_moveListDock)
        m_moveListDock->setVisible(checked);
}

void MenuView::toggleEngineWindow(bool checked)
{
    if (m_engineDock)
        m_engineDock->setVisible(checked);
}

void MenuView::toggleSecondaryEngineWindow(bool checked)
{
    if (m_secondaryEngineDock)
        m_secondaryEngineDock->setVisible(checked);
}

void MenuView::togglebookWindow(bool checked)
{
    if (m_bookDock)
    {
        m_bookDock->setVisible(checked);
    }
}

void MenuView::toggleSecondaryBookWindow(bool checked)
{
    if (m_secondaryBookDock)
    {
        m_secondaryBookDock->setVisible(checked);
    }
}

void MenuView::toggleCloudBookWindow(bool checked)
{
    if (m_bookTabs && m_cloudBookTab)
    {
        int idx = m_bookTabs->indexOf(m_cloudBookTab);
        if (idx >= 0)
        {
            m_bookTabs->setTabVisible(idx, checked);
            if (checked && m_bookDock)
            {
                m_bookDock->show();
                m_bookTabs->setCurrentIndex(idx);
            }
        }
    }
}

void MenuView::toggleTournamentWindow(bool checked)
{
    if (m_tournamentDock)
    {
        m_tournamentDock->setVisible(checked);
    }
}

void MenuView::toggleTrendWindow(bool checked)
{
    if (m_trendDock)
    {
        m_trendDock->setVisible(checked);
    }
}

void MenuView::saveCurrentScheme()
{
    QMessageBox::information(nullptr, tr("Window Scheme"),
                             tr("Save Scheme is not yet implemented."));
}

void MenuView::deleteScheme()
{
    QMessageBox::information(nullptr, tr("Window Scheme"),
                             tr("Delete Scheme is not yet implemented."));
}

void MenuView::restoreDefaultScheme()
{
    QMessageBox::information(nullptr, tr("Window Scheme"),
                             tr("Restore Default Scheme is not yet implemented."));
}

void MenuView::setBookEnabled(bool enabled)
{
    if (!enabled)
    {
        if (m_bookTable)
            m_bookTable->setRowCount(0);
        if (m_secondaryBookTable)
            m_secondaryBookTable->setRowCount(0);
    }
}

void MenuView::updateAnalysisStatus(const QObject* session, const QString& depth,
                                    const QString& score, const QString& time, const QString& nps,
                                    const QString& move, const QColor& color)
{
    bool ok = false;
    const int value = depth.toInt(&ok);
    if (!ok || value < 0)
        return;
    AnalysisStatus& status = m_analysisStatuses[session];
    if (value < status.depth)
        return;
    status = {value, move, color, score, time, nps};
    refreshAnalysisStatusLabel();
}

void MenuView::clearAnalysisStatus(const QObject* session)
{
    if (m_analysisStatuses.remove(session))
        refreshAnalysisStatusLabel();
}

void MenuView::refreshAnalysisStatusLabel()
{
    if (!mMainWindow)
        return;
    if (!m_analysisStatusWidget)
    {
        m_analysisStatusWidget = new QWidget(mMainWindow);
        auto* layout = new QHBoxLayout(m_analysisStatusWidget);
        layout->setContentsMargins(0, 0, 0, 0);
        layout->setSpacing(10);
        for (int i = 0; i < 5; ++i)
        {
            if (i > 0)
            {
                auto* separator = new QFrame(m_analysisStatusWidget);
                separator->setFrameShape(QFrame::VLine);
                separator->setFrameShadow(QFrame::Sunken);
                layout->addWidget(separator);
            }
            auto* label = new QLabel(m_analysisStatusWidget);
            m_analysisStatusFields.append(label);
            layout->addWidget(label);
        }
        mMainWindow->statusBar()->addWidget(m_analysisStatusWidget);
    }
    const AnalysisStatus* best = nullptr;
    for (auto it = m_analysisStatuses.cbegin(); it != m_analysisStatuses.cend(); ++it)
        if (!best || it.value().depth > best->depth)
            best = &it.value();
    if (!best)
    {
        for (QLabel* label : m_analysisStatusFields)
            label->clear();
        m_analysisStatusWidget->hide();
        return;
    }
    const auto display = [](const QString& value)
    {
        return value.isEmpty() ? QStringLiteral("—") : value;
    };
    const QStringList fields = {
        display(mChessBoard && !best->move.isEmpty()
                    ? mChessBoard->analysisMoveNotation(best->move, m_moveNotation)
                    : best->move),
        tr("Depth: %1").arg(best->depth), tr("Score: %1").arg(display(best->score)),
        tr("Time: %1").arg(display(best->time)), tr("NPS: %1K").arg(display(best->nps))};
    const QString colorStyle = QStringLiteral("color: %1;").arg(best->color.name());
    for (int i = 0; i < fields.size(); ++i)
    {
        m_analysisStatusFields.at(i)->setText(fields.at(i));
        m_analysisStatusFields.at(i)->setStyleSheet(colorStyle);
    }
    m_analysisStatusWidget->show();
}
