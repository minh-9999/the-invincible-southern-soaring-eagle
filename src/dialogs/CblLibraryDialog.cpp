#include "CblLibraryDialog.h"

#include <QDialogButtonBox>
#include <QFileInfo>
#include <QHeaderView>
#include <QLineEdit>
#include <QPlainTextEdit>
#include <QSignalBlocker>
#include <QSplitter>
#include <QStringList>
#include <QTableWidget>
#include <QTreeWidget>
#include <QVBoxLayout>
#include <functional>

CblLibraryDialog::CblLibraryDialog(const QString& fileName, const QVector<CbrGameData>& games,
                                   QWidget* parent, int initialGameIndex,
                                   QVector<int> initialMoveTreePath)
    : QDialog(parent), m_games(games)
{
    setWindowTitle(tr("CBL Library — %1").arg(QFileInfo(fileName).fileName()));
    resize(1180, 760);

    auto* layout = new QVBoxLayout(this);
    m_search = new QLineEdit(this);
    m_search->setPlaceholderText(tr("Search games by title, event, or player"));
    layout->addWidget(m_search);

    auto* mainSplitter = new QSplitter(Qt::Horizontal, this);
    m_libraryTree = new QTreeWidget(mainSplitter);
    m_libraryTree->setHeaderLabel(tr("Library"));
    m_libraryTree->setMinimumWidth(220);
    auto* libraryRoot =
        new QTreeWidgetItem(m_libraryTree, {QFileInfo(fileName).completeBaseName()});
    libraryRoot->setExpanded(true);

    auto* detailsSplitter = new QSplitter(Qt::Vertical, mainSplitter);
    m_gameTable = new QTableWidget(detailsSplitter);
    m_gameTable->setColumnCount(4);
    m_gameTable->setHorizontalHeaderLabels({tr("Title"), tr("Event"), tr("Red"), tr("Black")});
    m_gameTable->setHorizontalScrollBarPolicy(Qt::ScrollBarAsNeeded);
    m_gameTable->setVerticalScrollBarPolicy(Qt::ScrollBarAsNeeded);
    m_gameTable->setHorizontalScrollMode(QAbstractItemView::ScrollPerPixel);
    m_gameTable->setVerticalScrollMode(QAbstractItemView::ScrollPerPixel);
    m_gameTable->horizontalHeader()->setSectionResizeMode(QHeaderView::Interactive);
    m_gameTable->horizontalHeader()->setStretchLastSection(false);
    m_gameTable->horizontalHeader()->setMinimumSectionSize(72);
    m_gameTable->setColumnWidth(0, 340);
    m_gameTable->setColumnWidth(1, 520);
    m_gameTable->setColumnWidth(2, 180);
    m_gameTable->setColumnWidth(3, 180);
    m_gameTable->verticalHeader()->hide();
    m_gameTable->setSelectionBehavior(QAbstractItemView::SelectRows);
    m_gameTable->setSelectionMode(QAbstractItemView::SingleSelection);
    m_gameTable->setEditTriggers(QAbstractItemView::NoEditTriggers);

    auto* lowerSplitter = new QSplitter(Qt::Horizontal, detailsSplitter);
    m_moveTree = new QTreeWidget(lowerSplitter);
    m_moveTree->setHeaderLabel(tr("Moves and Variations"));
    m_gameInfo = new QPlainTextEdit(lowerSplitter);
    m_gameInfo->setReadOnly(true);
    m_gameInfo->setPlaceholderText(tr("Select a game to view its information and comments."));
    lowerSplitter->setStretchFactor(0, 3);
    lowerSplitter->setStretchFactor(1, 2);
    detailsSplitter->setStretchFactor(0, 3);
    detailsSplitter->setStretchFactor(1, 2);
    mainSplitter->setStretchFactor(0, 1);
    mainSplitter->setStretchFactor(1, 4);
    layout->addWidget(mainSplitter, 1);

    for (int index = 0; index < games.size(); ++index)
    {
        const CbrGameData& game = games.at(index);
        const QString title = game.title.isEmpty() ? tr("Game %1").arg(index + 1) : game.title;
        auto* treeItem = new QTreeWidgetItem(libraryRoot, {title});
        treeItem->setData(0, Qt::UserRole, index);
        auto* titleItem = new QTableWidgetItem(title);
        titleItem->setData(Qt::UserRole, index);
        m_gameTable->insertRow(index);
        m_gameTable->setItem(index, 0, titleItem);
        m_gameTable->setItem(index, 1, new QTableWidgetItem(game.event));
        m_gameTable->setItem(index, 2, new QTableWidgetItem(game.redPlayer));
        m_gameTable->setItem(index, 3, new QTableWidgetItem(game.blackPlayer));
    }

    auto* buttons = new QDialogButtonBox(QDialogButtonBox::Open | QDialogButtonBox::Cancel, this);
    layout->addWidget(buttons);
    connect(buttons, &QDialogButtonBox::accepted, this,
            [this]
            {
                if (m_selectedGameIndex >= 0)
                    accept();
            });
    connect(buttons, &QDialogButtonBox::rejected, this, &QDialog::reject);
    connect(m_gameTable, &QTableWidget::cellClicked, this,
            [this](int row, int)
            {
                if (m_gameTable->item(row, 0))
                    selectGame(m_gameTable->item(row, 0)->data(Qt::UserRole).toInt());
            });
    connect(m_gameTable, &QTableWidget::cellDoubleClicked, this,
            [this](int row, int)
            {
                if (m_gameTable->item(row, 0))
                {
                    selectGame(m_gameTable->item(row, 0)->data(Qt::UserRole).toInt());
                    accept();
                }
            });
    connect(m_libraryTree, &QTreeWidget::currentItemChanged, this,
            [this](QTreeWidgetItem* current)
            {
                if (current && current->data(0, Qt::UserRole).isValid())
                    selectGame(current->data(0, Qt::UserRole).toInt());
            });
    connect(m_moveTree, &QTreeWidget::currentItemChanged, this,
            [this](QTreeWidgetItem* current)
            {
                m_selectedMoveTreePath.clear();
                for (QTreeWidgetItem* item = current; item && item->parent(); item = item->parent())
                {
                    const QVariant nodeIndex = item->data(0, Qt::UserRole);
                    if (nodeIndex.isValid())
                        m_selectedMoveTreePath.prepend(nodeIndex.toInt());
                }
            });
    connect(m_search, &QLineEdit::textChanged, this, &CblLibraryDialog::filterGames);

    if (!games.isEmpty())
    {
        const int selectedIndex = qBound(0, initialGameIndex, games.size() - 1);
        m_gameTable->selectRow(selectedIndex);
        m_libraryTree->setCurrentItem(libraryRoot->child(selectedIndex));
        selectGame(selectedIndex);
        if (!initialMoveTreePath.isEmpty())
        {
            const int wantedNode = initialMoveTreePath.last();
            std::function<QTreeWidgetItem*(QTreeWidgetItem*)> findNode;
            findNode = [&findNode, wantedNode](QTreeWidgetItem* parent) -> QTreeWidgetItem*
            {
                for (int child = 0; child < parent->childCount(); ++child)
                {
                    QTreeWidgetItem* item = parent->child(child);
                    if (item->data(0, Qt::UserRole).toInt() == wantedNode)
                        return item;
                    if (QTreeWidgetItem* found = findNode(item))
                        return found;
                }
                return nullptr;
            };
            if (QTreeWidgetItem* selected = findNode(m_moveTree->invisibleRootItem()))
                m_moveTree->setCurrentItem(selected);
        }
    }
}

int CblLibraryDialog::selectedGameIndex() const
{
    return m_selectedGameIndex;
}

QVector<int> CblLibraryDialog::selectedMoveTreePath() const
{
    QVector<int> path = m_selectedMoveTreePath;
    if (m_selectedGameIndex < 0 || m_selectedGameIndex >= m_games.size() || path.isEmpty())
        return path;

    const QVector<CbrGameData::MoveNode>& nodes = m_games.at(m_selectedGameIndex).moveTreeNodes;
    if (nodes.isEmpty())
    {
        const int moveCount = m_games.at(m_selectedGameIndex).mainLineMoves.size();
        for (int nodeIndex = path.isEmpty() ? 1 : path.last() + 1; nodeIndex <= moveCount;
             ++nodeIndex)
            path.append(nodeIndex);
        return path;
    }
    int nodeIndex = path.last();
    while (nodeIndex > 0 && nodeIndex < nodes.size() && !nodes.at(nodeIndex).children.isEmpty())
    {
        const int next = nodes.at(nodeIndex).children.first();
        if (next <= 0 || next >= nodes.size())
            break;
        path.append(next);
        nodeIndex = next;
    }
    return path;
}

void CblLibraryDialog::selectGame(int index)
{
    if (index < 0 || index >= m_games.size())
        return;
    m_selectedGameIndex = index;
    m_selectedMoveTreePath.clear();
    m_gameTable->selectRow(index);
    if (QTreeWidgetItem* root = m_libraryTree->topLevelItem(0))
    {
        if (QTreeWidgetItem* item = root->child(index))
        {
            const QSignalBlocker blocker(m_libraryTree);
            m_libraryTree->setCurrentItem(item);
        }
    }
    populateMoveTree(index);

    const CbrGameData& game = m_games.at(index);
    QStringList details;
    details << tr("Title: %1").arg(game.title) << tr("Event: %1").arg(game.event)
            << tr("Date: %1").arg(game.date) << tr("Red: %1").arg(game.redPlayer)
            << tr("Black: %1").arg(game.blackPlayer) << tr("Result: %1").arg(game.result);
    if (!game.rootComment.isEmpty())
        details << QString() << tr("Game comment:") << game.rootComment;
    if (!game.readWarning.isEmpty())
        details << QString() << tr("Import warning:") << game.readWarning;
    m_gameInfo->setPlainText(details.join(QLatin1Char('\n')));
}

void CblLibraryDialog::populateMoveTree(int gameIndex)
{
    m_moveTree->clear();
    const QVector<CbrGameData::MoveNode>& nodes = m_games.at(gameIndex).moveTreeNodes;
    if (nodes.isEmpty())
    {
        auto* root = new QTreeWidgetItem(m_moveTree, {tr("Game start")});
        for (int i = 0; i < m_games.at(gameIndex).mainLineMoves.size(); ++i)
        {
            const QString comment = i < m_games.at(gameIndex).mainLineComments.size()
                                        ? m_games.at(gameIndex).mainLineComments.at(i)
                                        : QString();
            auto* moveItem = new QTreeWidgetItem(root, {m_games.at(gameIndex).mainLineMoves.at(i)});
            moveItem->setData(0, Qt::UserRole, i + 1);
            moveItem->setToolTip(0, comment);
        }
        root->setExpanded(true);
        return;
    }

    auto* root = new QTreeWidgetItem(m_moveTree, {tr("Game start")});
    int renderedNodes = 0;
    std::function<void(QTreeWidgetItem*, int, int)> appendChildren;
    appendChildren = [&nodes, &appendChildren, &renderedNodes](QTreeWidgetItem* parent,
                                                               int parentIndex, int depth)
    {
        if (depth > 512 || renderedNodes >= 5000 || parentIndex < 0 || parentIndex >= nodes.size())
            return;
        const QVector<int>& children = nodes.at(parentIndex).children;
        for (int branch = 0; branch < children.size(); ++branch)
        {
            const int childIndex = children.at(branch);
            if (childIndex < 0 || childIndex >= nodes.size())
                continue;
            const CbrGameData::MoveNode& node = nodes.at(childIndex);
            const QString label =
                branch == 0 ? node.move : QObject::tr("Variation: %1").arg(node.move);
            auto* item = new QTreeWidgetItem(parent, {label});
            item->setData(0, Qt::UserRole, childIndex);
            ++renderedNodes;
            item->setToolTip(0, node.comment);
            appendChildren(item, childIndex, depth + 1);
        }
    };
    appendChildren(root, 0, 0);
    if (renderedNodes >= 5000)
        new QTreeWidgetItem(root, {tr("Move tree preview limited to 5000 nodes")});
    root->setExpanded(true);
}

void CblLibraryDialog::filterGames(const QString& text)
{
    int firstVisible = -1;
    for (int row = 0; row < m_gameTable->rowCount(); ++row)
    {
        bool matches = text.isEmpty();
        for (int column = 0; !matches && column < m_gameTable->columnCount(); ++column)
        {
            const QTableWidgetItem* item = m_gameTable->item(row, column);
            matches = item && item->text().contains(text, Qt::CaseInsensitive);
        }
        m_gameTable->setRowHidden(row, !matches);
        if (matches && firstVisible < 0)
            firstVisible = row;
        QTreeWidgetItem* treeItem = m_libraryTree->topLevelItem(0)->child(row);
        if (treeItem)
            treeItem->setHidden(!matches);
    }
    if (m_selectedGameIndex < 0 || m_gameTable->isRowHidden(m_selectedGameIndex))
    {
        if (firstVisible >= 0)
            selectGame(m_gameTable->item(firstVisible, 0)->data(Qt::UserRole).toInt());
        else
        {
            m_selectedGameIndex = -1;
            m_moveTree->clear();
            m_gameInfo->clear();
        }
    }
}
