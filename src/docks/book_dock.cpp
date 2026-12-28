#include "../menus/menu_view.h"
#include "book_dock_helpers.h"
#include "dock_style.h"

#include <QCheckBox>
#include <QComboBox>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QLabel>
#include <QMenu>
#include <QSettings>
#include <QTabBar>
#include <QTableWidget>
#include <QVBoxLayout>

using BookDockDetail::createBookTable;
using BookDockDetail::populateBookCombo;

namespace BookDockDetail
{
// Helper to load saved local book names into a Query From combo box.
void populateBookCombo(QComboBox* combo)
{
    QSettings settings("XiangqiApp", "BookSettings");
    int count = settings.beginReadArray("LocalBooks");
    for (int i = 0; i < count; ++i)
    {
        settings.setArrayIndex(i);
        QString name = settings.value("Name").toString();
        if (!name.isEmpty())
        {
            combo->addItem(name, settings.value("FilePath").toString());
        }
    }
    settings.endArray();
    if (combo->count() == 0)
        combo->addItem(QObject::tr("BeginnerBook"));
}

// Helper to create the standard book/SecondaryBook move table.
QTableWidget* createBookTable(QWidget* parent)
{
    QTableWidget* table = new QTableWidget(0, 9, parent);
    table->setHorizontalHeaderLabels(
        {MenuView::tr("Move"), MenuView::tr("Score"), MenuView::tr("Win %"), MenuView::tr("Win"),
         MenuView::tr("Draw"), MenuView::tr("Lost"), MenuView::tr("Valid"), MenuView::tr("Comment"),
         MenuView::tr("Source")});
    table->setSelectionBehavior(QAbstractItemView::SelectRows);
    table->setSelectionMode(QAbstractItemView::SingleSelection);
    table->setEditTriggers(QAbstractItemView::NoEditTriggers);
    table->setAlternatingRowColors(true);
    table->verticalHeader()->setDefaultSectionSize(30);
    table->horizontalHeader()->setMinimumHeight(34);
    table->verticalHeader()->setVisible(false);
    table->horizontalHeader()->setStretchLastSection(true);
    table->setContextMenuPolicy(Qt::CustomContextMenu);

    QObject::connect(table, &QTableWidget::customContextMenuRequested, table,
                     [table](const QPoint& pos)
                     {
                         QMenu menu(table);
                         menu.addAction(MenuView::tr("Take Move"));
                         menu.addAction(MenuView::tr("Edit Move"));
                         menu.addAction(MenuView::tr("Delete Move"));
                         QAction* hintAct = menu.addAction(
                             MenuView::tr("Add Move? Pressing Ctrl And Click Piece To Move"));
                         hintAct->setEnabled(false);
                         menu.exec(table->viewport()->mapToGlobal(pos));
                     });
    return table;
}

} // namespace BookDockDetail

void MenuView::createBookDockWindows()
{
    if (!mMainWindow || m_bookDock)
        return;

    // --- Book Dock (contains Book tab + CloudBook tab) ---
    m_bookDock = new QDockWidget(tr("Book"), mMainWindow);
    m_bookDock->setObjectName("bookDock");
    m_bookDock->setAllowedAreas(Qt::LeftDockWidgetArea | Qt::RightDockWidgetArea |
                                Qt::BottomDockWidgetArea);
    applyAuxiliaryDockStyle(m_bookDock);

    m_bookTabs = new QTabWidget(m_bookDock);
    m_bookTabs->setTabPosition(QTabWidget::South);
    m_bookTabs->tabBar()->hide();

    // Tab 1: Book
    QWidget* bookTab = new QWidget(m_bookTabs);
    QVBoxLayout* bookLayout = new QVBoxLayout(bookTab);
    bookLayout->setContentsMargins(4, 4, 4, 4);
    bookLayout->setSpacing(4);

    QHBoxLayout* topRow = new QHBoxLayout();
    topRow->addWidget(new QLabel(tr("Query From"), bookTab));
    QComboBox* bookCombo = new QComboBox(bookTab);
    bookCombo->setMinimumWidth(140);
    bookCombo->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Preferred);
    populateBookCombo(bookCombo);
    topRow->addWidget(bookCombo);
    topRow->addSpacing(30);
    topRow->addWidget(new QLabel(tr("Ranged Type"), bookTab));
    QComboBox* rangedCombo = new QComboBox(bookTab);
    rangedCombo->addItems({tr("None"), tr("By Score"), tr("By Win %"), tr("By Count")});
    topRow->addWidget(rangedCombo);
    topRow->addStretch();
    bookLayout->addLayout(topRow);
    m_bookTable = createBookTable(bookTab);
    bookLayout->addWidget(m_bookTable);

    m_bookTabs->addTab(bookTab, tr("Book"));

    // Tab 2: CloudBook
    m_cloudBookTab = new QWidget(m_bookTabs);
    QVBoxLayout* cloudLayout = new QVBoxLayout(m_cloudBookTab);
    cloudLayout->setContentsMargins(4, 4, 4, 4);
    cloudLayout->setSpacing(4);

    QHBoxLayout* cloudTopRow = new QHBoxLayout();
    QCheckBox* getMovesCheck = new QCheckBox(tr("Get Moves"), m_cloudBookTab);
    QCheckBox* autoTakeCheck = new QCheckBox(tr("Auto Take"), m_cloudBookTab);
    cloudTopRow->addWidget(getMovesCheck);
    cloudTopRow->addSpacing(16);
    cloudTopRow->addWidget(autoTakeCheck);
    cloudTopRow->addStretch();
    cloudLayout->addLayout(cloudTopRow);

    QTableWidget* cloudTable = new QTableWidget(0, 4, m_cloudBookTab);
    cloudTable->setHorizontalHeaderLabels({tr("Move"), tr("Rank"), tr("Score"), tr("Comment")});
    cloudTable->setSelectionBehavior(QAbstractItemView::SelectRows);
    cloudTable->setEditTriggers(QAbstractItemView::NoEditTriggers);
    cloudTable->verticalHeader()->setVisible(false);
    cloudTable->horizontalHeader()->setStretchLastSection(true);
    cloudLayout->addWidget(cloudTable);

    m_bookTabs->addTab(m_cloudBookTab, tr("CloudBook"));
    m_bookTabs->setTabVisible(1, false);

    // The dock owns the tab widget; hide it until the corresponding view action is enabled.
    m_bookDock->setWidget(m_bookTabs);
    mMainWindow->addDockWidget(Qt::RightDockWidgetArea, m_bookDock);
    if (m_bookAction && m_bookAction->isChecked())
        m_bookDock->show();
    else
        m_bookDock->hide();

    // Sync menu checkmark if user closes dock via its X button.
    connect(m_bookDock, &QDockWidget::visibilityChanged, this,
            [this](bool visible)
            {
                if (m_windowStateChanging)
                    return;
                if (m_bookAction && m_bookAction->isChecked() != visible)
                {
                    m_bookAction->setChecked(visible);
                }
            });

    createSecondaryBookDockWindow();
}
