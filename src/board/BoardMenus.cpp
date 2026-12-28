#include "BoardMenus.h"
#include "BoardAssetManager.h"
#include "menus/menu_utils.h"
#include <QAction>
#include <QCoreApplication>
#include <QDir>
#include <QFileInfo>
#include <QGuiApplication>
#include <QIcon>
#include <QMenu>
#include <QScreen>
#include <QSet>

namespace
{
QString boardImagePath(const QString& categoryPath, const QString& image)
{
    return QDir(categoryPath).filePath(image);
}

QString pairedPieceDirectory(const QString& boardPath)
{
    const QFileInfo info(boardPath);
    const QString directory = info.absolutePath();
    const QDir dir(directory);

    // Themes under Board/<name> carry their pieces beside board.png. Recognize
    // the supported sprite sheets and individual red/black piece filenames.
    if (QFileInfo::exists(dir.filePath("chessred.png")) &&
        QFileInfo::exists(dir.filePath("chessblack.png")))
        return directory;

    const QStringList files = dir.entryList(QDir::Files | QDir::Readable);
    QSet<QString> redPieceTypes;
    QSet<QString> blackPieceTypes;
    for (const QString& file : files)
    {
        const QString stem = QFileInfo(file).completeBaseName().toLower();
        const QString ext = QFileInfo(file).suffix().toLower();
        if ((ext == "png" || ext == "bmp") && stem.size() == 2 &&
            (stem[0] == QLatin1Char('r') || stem[0] == QLatin1Char('w') ||
             stem[0] == QLatin1Char('b')) &&
            QStringLiteral("abcknpr").contains(stem[1]))
        {
            if (stem[0] == QLatin1Char('r') || stem[0] == QLatin1Char('w'))
                redPieceTypes.insert(stem.mid(1, 1));
            else
                blackPieceTypes.insert(stem.mid(1, 1));
        }
    }
    if (redPieceTypes.size() == 7 && blackPieceTypes.size() == 7)
        return directory;
    return {};
}
} // namespace

void BoardChangeMenuBuilder::populate(QMenu* menu, const QMap<QString, QString>& categories,
                                      const QString& currentBoardPath, QWidget* parent,
                                      std::function<void(QString, QString, bool)> select)
{
    if (!menu)
        return;
    menu->clear();

    QAction* defaultBoard = menu->addAction(QObject::tr("Default Board (follows Board Size)"));
    QObject::connect(defaultBoard, &QAction::triggered, parent, [select] { select({}, {}, true); });
    menu->addSeparator();

    // The application's size-specific board images live under img/<size>/board.bmp.
    QMenu* builtInMenu = menu->addMenu(QObject::tr("Built-in Boards (img)"));
    const QString imgRoot = QDir(QCoreApplication::applicationDirPath()).filePath("img");
    const QStringList sizes = {"mini", "small", "middle", "large"};
    for (const QString& size : sizes)
    {
        const QString path = QDir(QDir(imgRoot).filePath(size)).filePath("board.bmp");
        if (!QFileInfo::exists(path))
            continue;
        QAction* action = builtInMenu->addAction(size);
        action->setData(path);
        action->setCheckable(true);
        action->setChecked(QFileInfo(currentBoardPath).canonicalFilePath() ==
                           QFileInfo(path).canonicalFilePath());
        QObject::connect(action, &QAction::triggered, parent, [select, path, size, imgRoot]
                         { select(path, QDir(imgRoot).filePath(size), true); });
    }
    if (builtInMenu->actions().isEmpty())
        menu->removeAction(builtInMenu->menuAction());

    // Show discovered board images; piece-set folders are deliberately excluded.
    for (auto it = categories.cbegin(); it != categories.cend(); ++it)
    {
        if (it.key().startsWith("Pieces/"))
            continue;
        QMenu* categoryMenu = menu->addMenu(it.key());
        const QStringList images = BoardAssetManager::images(it.value());
        for (const QString& image : images)
        {
            const QString path = boardImagePath(it.value(), image);
            const QString pairedPieces = pairedPieceDirectory(path);
            QAction* action = categoryMenu->addAction(QFileInfo(image).fileName());
            action->setData(path);
            action->setCheckable(true);
            action->setChecked(QFileInfo(currentBoardPath).canonicalFilePath() ==
                               QFileInfo(path).canonicalFilePath());
            QObject::connect(action, &QAction::triggered, parent, [select, path, pairedPieces]
                             { select(path, pairedPieces, !pairedPieces.isEmpty()); });
        }
        if (categoryMenu->actions().isEmpty())
            menu->removeAction(categoryMenu->menuAction());
    }

    // The Board directory stores complete themes (board image and, when present,
    // piece images in the same folder). Only offer its board.* image files.
    const QString themesRoot = QDir(QCoreApplication::applicationDirPath()).filePath("Board");
    QDir themesDir(themesRoot);
    const QStringList themeFolders =
        themesDir.entryList(QDir::Dirs | QDir::NoDotAndDotDot, QDir::Name);
    for (const QString& theme : themeFolders)
    {
        const QString themePath = themesDir.filePath(theme);
        QDir themeDir(themePath);
        QString boardFile;
        const QStringList files = themeDir.entryList(QDir::Files, QDir::Name);
        for (const QString& file : files)
        {
            if (QFileInfo(file).completeBaseName().compare("board", Qt::CaseInsensitive) == 0)
            {
                boardFile = file;
                break;
            }
        }
        if (boardFile.isEmpty())
            continue;

        QMenu* themeMenu = menu->addMenu(theme);
        const QString path = themeDir.filePath(boardFile);
        const QString pieces = pairedPieceDirectory(path);
        QAction* action = themeMenu->addAction(QFileInfo(boardFile).fileName());
        action->setData(path);
        action->setCheckable(true);
        action->setChecked(QFileInfo(currentBoardPath).canonicalFilePath() ==
                           QFileInfo(path).canonicalFilePath());
        QObject::connect(action, &QAction::triggered, parent,
                         [select, path, pieces] { select(path, pieces, !pieces.isEmpty()); });
    }

    // Some installations keep a complete board and its pieces directly in Board/.
    QDir rootTheme(themesRoot);
    const QStringList rootFiles = rootTheme.entryList(QDir::Files, QDir::Name);
    for (const QString& file : rootFiles)
    {
        if (QFileInfo(file).completeBaseName().compare("board", Qt::CaseInsensitive) != 0)
            continue;
        const QString path = rootTheme.filePath(file);
        const QString pieces = pairedPieceDirectory(path);
        QAction* action = menu->addAction(QObject::tr("Board (Root): %1").arg(file));
        action->setData(path);
        action->setCheckable(true);
        action->setChecked(QFileInfo(currentBoardPath).canonicalFilePath() ==
                           QFileInfo(path).canonicalFilePath());
        QObject::connect(action, &QAction::triggered, parent,
                         [select, path, pieces] { select(path, pieces, !pieces.isEmpty()); });
    }

    // Preserve manually loaded boards in the menu so their state remains visible.
    if (!currentBoardPath.isEmpty() && QFileInfo::exists(currentBoardPath))
    {
        bool listed = false;
        const QList<QAction*> childrens = menu->findChildren<QAction*>();
        for (QAction* action : childrens)
            listed |=
                action->isCheckable() && QFileInfo(action->data().toString()).canonicalFilePath() ==
                                             QFileInfo(currentBoardPath).canonicalFilePath();
        if (!listed)
        {
            menu->addSeparator();
            QAction* current = menu->addAction(
                QObject::tr("Loaded Board: %1").arg(QFileInfo(currentBoardPath).fileName()));
            current->setCheckable(true);
            current->setChecked(true);
            current->setData(currentBoardPath);
            const QString pieces = pairedPieceDirectory(currentBoardPath);
            QObject::connect(current, &QAction::triggered, parent,
                             [select, currentBoardPath, pieces]
                             { select(currentBoardPath, pieces, !pieces.isEmpty()); });
        }
    }
}

void BoardSelectionMenuBuilder::populate(QMenu*& menu, const QMap<QString, QString>& categories,
                                         QWidget* parent,
                                         std::function<void(QString, QString)> load,
                                         std::function<void()> reset)
{
    if (menu)
        menu->deleteLater();
    menu = new QMenu(QObject::tr("Select Board"), parent);
    for (auto it = categories.cbegin(); it != categories.cend(); ++it)
    {
        const QString category = it.key();
        QMenu* sub = menu->addMenu(category);
        const QStringList files = BoardAssetManager::images(it.value());
        for (const QString& image : files)
        {
            auto* action = sub->addAction(image);
            QObject::connect(action, &QAction::triggered, parent,
                             [load, category, image] { load(category, image); });
        }
    }
    menu->addSeparator();
    auto* resetAction = menu->addAction(QObject::tr("Reset to Default Board"));
    QObject::connect(resetAction, &QAction::triggered, parent, reset);
}

void BoardPieceSetMenu::populate(QMenu* menu, const QMap<QString, QString>& categories,
                                 QWidget* parent, std::function<void(QString)> loadPath,
                                 std::function<void()> loadFolder,
                                 std::function<void()> loadCategory, std::function<void()> refresh)
{
    if (!menu)
        return;
    menu->clear();
    auto* folder = menu->addAction(QIcon(":/icons/pieceset.png"),
                                   QObject::tr("Load Piece Set from Folder..."));
    QObject::connect(folder, &QAction::triggered, parent, loadFolder);
    auto* category = menu->addAction(QIcon(":/icons/pieceset_category.png"),
                                     QObject::tr("Load Piece Set from Category..."));
    QObject::connect(category, &QAction::triggered, parent, loadCategory);
    menu->addSeparator();
    for (auto it = categories.cbegin(); it != categories.cend(); ++it)
    {
        if (!it.key().startsWith("Pieces/"))
            continue;
        const QString path = it.value();
        auto* action = menu->addAction(it.key().mid(7));
        QObject::connect(action, &QAction::triggered, parent, [loadPath, path] { loadPath(path); });
    }
    menu->addSeparator();
    auto* reload = menu->addAction(QIcon(":/icons/refresh.png"), QObject::tr("Refresh Piece Sets"));
    QObject::connect(reload, &QAction::triggered, parent, refresh);
}

void BoardContextMenu::show(QWidget* parent, const QPoint& globalPos,
                            const BoardContextMenuActions& actions, bool editMode,
                            const std::function<void()>& exchangeTurn)
{
    QMenu menu(parent);
    menu.setStyleSheet(QStringLiteral("QMenu::item { padding: 5px 32px 5px 8px; }"));
    menu.addMenu(actions.boardSize);
    MenuUtils::addFullWidthSeparator(&menu, 2);
    menu.addAction(actions.arrow);
    menu.addAction(actions.coordinate);
    menu.addAction(actions.turnLight);
    menu.addAction(actions.showNumber);
    MenuUtils::addFullWidthSeparator(&menu, 2);
    menu.addAction(actions.copyPosition);
    menu.addAction(actions.copyMoves);
    menu.addAction(actions.paste);
    MenuUtils::addFullWidthSeparator(&menu, 2);
    menu.addAction(actions.analyze);
    menu.addAction(actions.changeMove);
    menu.addAction(actions.moveNow);
    MenuUtils::addFullWidthSeparator(&menu, 2);
    menu.addAction(actions.edit);

    QAction* exchange =
        menu.addAction(QIcon(":/icons/exchange_turn.png"), QObject::tr("Exchange Turn"));
    exchange->setShortcut(QKeySequence(Qt::Key_F4));
    exchange->setEnabled(!editMode);
    QObject::connect(exchange, &QAction::triggered, &menu, [exchangeTurn] { exchangeTurn(); });
    MenuUtils::addFullWidthSeparator(&menu, 2);
    menu.addMenu(actions.themes);
    menu.addMenu(actions.changeBoard);
    menu.ensurePolished();
    const int addedShortcutRoom = 40;
    menu.setMinimumWidth(menu.sizeHint().width() + addedShortcutRoom);
    QPoint popupPosition = globalPos;

    if (QScreen* screen = QGuiApplication::screenAt(globalPos))
    {
        const QRect area = screen->availableGeometry();
        const int menuWidth = menu.sizeHint().width();
        if (popupPosition.x() + menuWidth > area.right())
            popupPosition.setX(qMax(area.left(), area.right() - menuWidth + 1));
    }
    menu.exec(popupPosition);
}
