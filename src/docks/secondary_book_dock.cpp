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

void MenuView::createSecondaryBookDockWindow()
{
    if (!mMainWindow || m_secondaryBookDock)
        return;

    // --- SecondaryBook Dock ---
    m_secondaryBookDock = new QDockWidget(tr("SecondaryBook"), mMainWindow);
    m_secondaryBookDock->setObjectName("SecondaryBookDock");
    m_secondaryBookDock->setAllowedAreas(Qt::LeftDockWidgetArea | Qt::RightDockWidgetArea |
                                         Qt::BottomDockWidgetArea);
    applyAuxiliaryDockStyle(m_secondaryBookDock);

    QWidget* secondaryWidget = new QWidget(m_secondaryBookDock);
    QVBoxLayout* secondaryLayout = new QVBoxLayout(secondaryWidget);
    secondaryLayout->setContentsMargins(4, 4, 4, 4);
    secondaryLayout->setSpacing(4);

    QHBoxLayout* secTopRow = new QHBoxLayout();
    secTopRow->addWidget(new QLabel(tr("Query From"), secondaryWidget));
    QComboBox* secBookCombo = new QComboBox(secondaryWidget);
    secBookCombo->setMinimumWidth(140);
    secBookCombo->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Preferred);
    populateBookCombo(secBookCombo);
    secBookCombo->insertItem(0, tr("All (Show All Book)"));
    secBookCombo->setCurrentIndex(0);
    secBookCombo->insertItem(1, tr("All (Show One Book)"));
    secTopRow->addWidget(secBookCombo);
    secTopRow->addStretch();
    secondaryLayout->addLayout(secTopRow);
    m_secondaryBookTable = createBookTable(secondaryWidget);
    m_secondaryBookTable->setHorizontalHeaderItem(6, new QTableWidgetItem(tr("Valid")));
    secondaryLayout->addWidget(m_secondaryBookTable);

    m_secondaryBookDock->setWidget(secondaryWidget);
    mMainWindow->addDockWidget(Qt::RightDockWidgetArea, m_secondaryBookDock);
    m_secondaryBookDock->hide();

    connect(m_secondaryBookDock, &QDockWidget::visibilityChanged, this,
            [this](bool visible)
            {
                if (m_windowStateChanging)
                    return;
                if (m_secondaryBookAction && m_secondaryBookAction->isChecked() != visible)
                {
                    m_secondaryBookAction->setChecked(visible);
                }
            });
}
