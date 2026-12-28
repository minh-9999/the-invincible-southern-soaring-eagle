#include "../menus/menu_view.h"
#include "../xiangqi/ChessBoardWidget.h"
#include "dock_style.h"

#include <QDebug>
#include <QFrame>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QIcon>
#include <QLabel>
#include <QPlainTextEdit>
#include <QPushButton>
#include <QRegularExpression>
#include <QSignalBlocker>
#include <QSplitter>
#include <QTableWidget>
#include <QToolButton>
#include <QTreeWidget>
#include <QVBoxLayout>
#include <functional>

void MenuView::createMoveListDockWindow()
{
    if (!mMainWindow || m_moveListDock)
        return;

    m_moveListDock = new QDockWidget(tr("MoveList"), mMainWindow);
    m_moveListDock->setObjectName("moveListDock");
    m_moveListDock->setMinimumSize(280, 160);
    m_moveListDock->setFeatures(QDockWidget::DockWidgetClosable | QDockWidget::DockWidgetMovable |
                                QDockWidget::DockWidgetFloatable);
    m_moveListDock->setAllowedAreas(Qt::LeftDockWidgetArea | Qt::RightDockWidgetArea |
                                    Qt::BottomDockWidgetArea);
    m_moveListDock->setStyleSheet(R"(
        QDockWidget#moveListDock {
            background: #f2f2f2;
            border: 1px solid #8796a8;
        }
        QDockWidget#moveListDock::title {
            background: #b2c4da;
            color: #24384f;
            padding: 5px 9px;
            border-bottom: 1px solid #899bad;
            font-weight: 600;
        }
        QDockWidget#moveListDock QTableWidget {
            background: #ffffff;
            alternate-background-color: #fafafa;
            color: #171717;
            gridline-color: #d8d8d8;
            border: 1px solid #aeb5bc;
            selection-background-color: #d2d2d2;
            selection-color: #111111;
        }
        QDockWidget#moveListDock QHeaderView::section {
            background: #f6f6f6;
            color: #1d1d1d;
            border: 1px solid #d5d5d5;
            padding: 5px 7px;
            font-weight: 600;
        }
        QDockWidget#moveListDock QPlainTextEdit,
        QDockWidget#moveListDock QTreeWidget {
            background: #ffffff;
            color: #171717;
            border: 1px solid #aeb5bc;
            selection-background-color: #1677c8;
            selection-color: #ffffff;
        }
        QDockWidget#moveListDock QLabel {
            color: #242424;
            padding: 2px 5px;
        }
    )");
    applyAuxiliaryDockStyle(m_moveListDock);
    QWidget* content = new QWidget(m_moveListDock);
    QVBoxLayout* layout = new QVBoxLayout(content);
    layout->setContentsMargins(4, 4, 4, 4);
    layout->setSpacing(4);

    auto* explorerBar = new QHBoxLayout;
    m_backToCblExplorerButton = new QPushButton(content);
    m_backToCblExplorerButton->setIcon(QIcon(QStringLiteral(":/icons/back.png")));
    m_backToCblExplorerButton->setIconSize(QSize(28, 28));
    m_backToCblExplorerButton->setFixedSize(40, 40);
    m_backToCblExplorerButton->setAccessibleName(tr("Back to explorer tree"));
    m_backToCblExplorerButton->setToolTip(
        tr("Return to the loaded CBL library to choose another game or variation"));
    m_backToCblExplorerButton->setEnabled(false);
    explorerBar->addWidget(m_backToCblExplorerButton);
    explorerBar->addStretch(1);
    layout->addLayout(explorerBar);

    m_moveListTable = new QTableWidget(0, 5, content);
    m_moveListTable->setHorizontalHeaderLabels(
        {tr("No."), tr("Move"), tr("Time"), tr("Score(Depth)"), tr("Comment")});
    m_moveListTable->verticalHeader()->hide();
    m_moveListTable->setEditTriggers(QAbstractItemView::NoEditTriggers);
    m_moveListTable->setSelectionBehavior(QAbstractItemView::SelectRows);
    m_moveListTable->setSelectionMode(QAbstractItemView::SingleSelection);
    m_moveListTable->horizontalHeader()->setSectionResizeMode(0, QHeaderView::ResizeToContents);
    m_moveListTable->horizontalHeader()->setSectionResizeMode(1, QHeaderView::ResizeToContents);
    m_moveListTable->horizontalHeader()->setSectionResizeMode(2, QHeaderView::ResizeToContents);
    m_moveListTable->horizontalHeader()->setSectionResizeMode(3, QHeaderView::ResizeToContents);
    m_moveListTable->horizontalHeader()->setSectionResizeMode(4, QHeaderView::Stretch);
    m_moveListTable->verticalHeader()->setDefaultSectionSize(30);
    m_moveListTable->horizontalHeader()->setMinimumHeight(34);
    layout->addWidget(m_moveListTable, 7);

    QSplitter* lower = new QSplitter(Qt::Horizontal, content);
    QWidget* branchPane = new QWidget(lower);
    QVBoxLayout* branchLayout = new QVBoxLayout(branchPane);
    branchLayout->setContentsMargins(0, 0, 0, 0);
    auto* branchHeaderFrame = new QFrame(branchPane);
    branchHeaderFrame->setObjectName(QStringLiteral("branchHeaderFrame"));
    branchHeaderFrame->setStyleSheet(QStringLiteral(
        "QFrame#branchHeaderFrame { background:#f6f6f6; border:1px solid #aeb5bc; }"));
    auto* branchHeaderRow = new QHBoxLayout(branchHeaderFrame);
    branchHeaderRow->setContentsMargins(6, 3, 6, 3);
    branchHeaderRow->setSpacing(8);
    auto* branchLabel = new QLabel(tr("Branch:"), branchHeaderFrame);
    branchLabel->setStyleSheet(QStringLiteral("QLabel { border:none; background:transparent; }"));
    auto* deleteBranchBtn = new QToolButton(branchHeaderFrame);
    deleteBranchBtn->setIcon(QIcon(QStringLiteral(":/icons/delete.png")));
    deleteBranchBtn->setIconSize(QSize(28, 28));
    deleteBranchBtn->setAutoRaise(true);
    deleteBranchBtn->setToolTip(tr("Delete Branch"));
    branchHeaderRow->addWidget(branchLabel);
    branchHeaderRow->addWidget(deleteBranchBtn);
    branchHeaderRow->addStretch(1);
    branchLayout->addWidget(branchHeaderFrame);
    m_moveListBranchTree = new QTreeWidget(branchPane);
    m_moveListBranchTree->setHeaderHidden(true);
    m_moveListBranchTree->setSelectionMode(QAbstractItemView::SingleSelection);
    branchLayout->addWidget(m_moveListBranchTree, 1);
    m_moveListComment = new QPlainTextEdit(lower);
    m_moveListComment->setReadOnly(true);
    m_moveListComment->setPlaceholderText(tr("Edit Comment Here..."));
    lower->addWidget(branchPane);
    lower->addWidget(m_moveListComment);
    branchPane->setMinimumWidth(130);
    branchPane->setMaximumWidth(190);
    lower->setStretchFactor(0, 1);
    lower->setStretchFactor(1, 4);
    layout->addWidget(lower, 3);

    m_moveListDock->setWidget(content);
    mMainWindow->addDockWidget(Qt::RightDockWidgetArea, m_moveListDock);
    m_moveListDock->setVisible(m_moveListAction && m_moveListAction->isChecked());
    connect(m_moveListDock, &QDockWidget::visibilityChanged, this,
            [this](bool visible)
            {
                if (m_windowStateChanging)
                    return;
                if (m_moveListAction && m_moveListAction->isChecked() != visible)
                    m_moveListAction->setChecked(visible);
            });
    qDebug() << "Move-list dock created:" << "visible:" << m_moveListDock->isVisible()
             << "geometry:" << m_moveListDock->geometry();

    if (mChessBoard)
    {
        connect(mChessBoard, &ChessBoardWidget::moveListChanged, this,
                &MenuView::refreshMoveListDock);
        connect(mChessBoard, &ChessBoardWidget::movePerformed, this,
                &MenuView::refreshMoveListDock);
        connect(m_moveListTable, &QTableWidget::itemSelectionChanged, this,
                [this]()
                {
                    const int row = m_moveListTable->currentRow();
                    if (row < 0)
                        return;
                    if (row != mChessBoard->currentGameMoveIndex())
                        mChessBoard->goToMoveIndex(row);
                    const QStringList comments = mChessBoard->getMoveComments();
                    const int moveIndex = row - 1;
                    if (row == 0)
                        m_moveListComment->setPlainText(mChessBoard->getRootComment());
                    else
                        m_moveListComment->setPlainText(
                            moveIndex < comments.size() ? comments.at(moveIndex) : QString());
                });
        connect(m_moveListBranchTree, &QTreeWidget::itemClicked, this,
                [this](QTreeWidgetItem* item, int)
                {
                    QVector<int> path;
                    for (QTreeWidgetItem* current = item; current && current->parent();
                         current = current->parent())
                        path.prepend(current->data(0, Qt::UserRole).toInt());
                    mChessBoard->selectMoveTreePath(path);
                });
        connect(m_backToCblExplorerButton, &QPushButton::clicked, this,
                [this]() { mChessBoard->returnToCblExplorer(); });
        connect(mChessBoard, &ChessBoardWidget::moveIndexChanged, this,
                [this](int moveIndex)
                {
                    if (!m_moveListTable)
                        return;
                    const QSignalBlocker blocker(m_moveListTable);
                    const int row = qBound(0, moveIndex, m_moveListTable->rowCount() - 1);
                    m_moveListTable->selectRow(row);
                    if (row == 0)
                    {
                        m_moveListComment->setPlainText(mChessBoard->getRootComment());
                    }
                    else
                    {
                        const QStringList comments = mChessBoard->getMoveComments();
                        const int commentIndex = row - 1;
                        m_moveListComment->setPlainText(
                            commentIndex < comments.size() ? comments.at(commentIndex) : QString());
                    }
                });
        refreshMoveListDock();
    }
}

void MenuView::refreshMoveListDock()
{
    if (!mChessBoard || !m_moveListTable)
        return;

    const QStringList lines = mChessBoard->getMoveList().split('\n', Qt::SkipEmptyParts);
    const QStringList comments = mChessBoard->getMoveComments();
    QStringList moves;
    for (const QString& line : lines)
    {
        const QStringList tokens =
            line.split(QRegularExpression(QStringLiteral("\\s+")), Qt::SkipEmptyParts);
        for (const QString& token : tokens)
        {
            if (!token.endsWith(QLatin1Char('.')))
                moves.append(token);
        }
    }

    m_moveListTable->setRowCount(moves.size() + 1);
    m_moveListTable->setItem(0, 1, new QTableWidgetItem(QStringLiteral("== Begin ==")));
    m_moveListTable->setItem(0, 2, new QTableWidgetItem(QString()));
    m_moveListTable->setItem(0, 3, new QTableWidgetItem(QString()));
    m_moveListTable->setItem(0, 4, new QTableWidgetItem(mChessBoard->getRootComment()));
    for (int index = 0; index < moves.size(); ++index)
    {
        const int row = index + 1;
        const QString moveNumber = index % 2 == 0 ? QString::number(index / 2 + 1) : QString();
        const QString comment = index < comments.size() ? comments.at(index) : QString();
        m_moveListTable->setItem(row, 0, new QTableWidgetItem(moveNumber));
        m_moveListTable->setItem(row, 1, new QTableWidgetItem(mChessBoard->moveNotationAt(index)));
        m_moveListTable->setItem(row, 2, new QTableWidgetItem(QStringLiteral("0")));
        m_moveListTable->setItem(row, 3, new QTableWidgetItem(QStringLiteral("0(0)")));
        m_moveListTable->setItem(row, 4, new QTableWidgetItem(comment));
    }
    {
        const QSignalBlocker blocker(m_moveListTable);
        m_moveListTable->selectRow(moves.size());
    }
    if (moves.isEmpty())
    {
        m_moveListComment->setPlainText(mChessBoard->getRootComment());
    }
    else
    {
        const int commentIndex = moves.size() - 1;
        m_moveListComment->setPlainText(commentIndex < comments.size() ? comments.at(commentIndex)
                                                                       : QString());
    }
    m_moveListBranchTree->clear();
    if (m_backToCblExplorerButton)
        m_backToCblExplorerButton->setEnabled(mChessBoard->hasLoadedCblLibrary());
    const QVector<CbrGameData::MoveNode>& nodes = mChessBoard->getMoveTreeNodes();
    if (!nodes.isEmpty())
    {
        QSignalBlocker treeBlocker(m_moveListBranchTree);
        auto* root = new QTreeWidgetItem(m_moveListBranchTree, {tr("Game start")});
        root->setToolTip(0, mChessBoard->getRootComment());
        int renderedNodes = 0;
        std::function<void(QTreeWidgetItem*, int, int)> appendChildren;
        appendChildren = [&nodes, &appendChildren, &renderedNodes](QTreeWidgetItem* parent,
                                                                   int parentIndex, int depth)
        {
            if (depth > 2048 || renderedNodes >= 100000 || parentIndex < 0 ||
                parentIndex >= nodes.size())
                return;
            const QVector<int>& children = nodes.at(parentIndex).children;
            for (int branchIndex = 0; branchIndex < children.size(); ++branchIndex)
            {
                const int nodeIndex = children.at(branchIndex);
                if (nodeIndex <= 0 || nodeIndex >= nodes.size())
                    continue;
                const CbrGameData::MoveNode& node = nodes.at(nodeIndex);
                const QString label =
                    branchIndex == 0 ? node.move : QObject::tr("Variation: %1").arg(node.move);
                auto* item = new QTreeWidgetItem(parent, {label});
                item->setData(0, Qt::UserRole, nodeIndex);
                item->setToolTip(0, node.comment);
                ++renderedNodes;
                appendChildren(item, nodeIndex, depth + 1);
            }
        };
        appendChildren(root, 0, 0);
        if (renderedNodes >= 100000)
            new QTreeWidgetItem(root, {tr("Move tree preview limited to 100000 nodes")});
        root->setExpanded(true);

        if (!mChessBoard->getActiveMoveTreePath().isEmpty())
        {
            const int wantedNode = mChessBoard->getActiveMoveTreePath().last();
            std::function<QTreeWidgetItem*(QTreeWidgetItem*)> findNode;
            findNode = [&findNode, wantedNode](QTreeWidgetItem* parent) -> QTreeWidgetItem*
            {
                for (int childIndex = 0; childIndex < parent->childCount(); ++childIndex)
                {
                    QTreeWidgetItem* child = parent->child(childIndex);
                    if (child->data(0, Qt::UserRole).toInt() == wantedNode)
                        return child;
                    if (QTreeWidgetItem* found = findNode(child))
                        return found;
                }
                return nullptr;
            };
            if (QTreeWidgetItem* selected = findNode(root))
            {
                selected->setSelected(true);
                m_moveListBranchTree->setCurrentItem(selected);
            }
        }
    }
    if (moves.isEmpty())
    {
        m_moveListComment->setPlainText(mChessBoard->getRootComment());
    }
    qDebug() << "Move-list table refreshed:" << "moves:" << moves.size()
             << "comments:" << comments.size();
}
