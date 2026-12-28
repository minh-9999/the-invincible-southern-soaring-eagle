#include "BoardAssetManager.h"
#include <QDebug>
#include <QDir>
#include <QFileInfo>
#include <QImage>
#include <QRegularExpression>

BoardAssetState BoardAssetManager::load(ChessBoardWidget::BoardSize size,
                                        const QString& customBoard, const QString& customPieces,
                                        const QString& basePath)
{
    ChessBoardWidget::PieceSize pieceSize = ChessBoardWidget::PieceSize::Medium;
    switch (size)
    {
    case ChessBoardWidget::BoardSize::Small:
        pieceSize = ChessBoardWidget::PieceSize::Small;
        break;
    case ChessBoardWidget::BoardSize::Large:
        pieceSize = ChessBoardWidget::PieceSize::Large;
        break;
    default:
        break;
    }
    return {loadBoard(size, customBoard, basePath), loadPieces(customPieces, basePath, pieceSize),
            pieceSize};
}

QPixmap BoardAssetManager::loadBoard(ChessBoardWidget::BoardSize size,
                                     const QString& customBoardPath, const QString& baseImagePath)
{
    if (!customBoardPath.isEmpty())
    {
        QPixmap customBg(customBoardPath);
        if (!customBg.isNull())
        {
            // Scale the custom board to match the expected dimensions of the selected board size
            // This ensures our hardcoded grid metrics still perfectly align!
            if (size == ChessBoardWidget::BoardSize::Large)
                return customBg.scaled(572, 626, Qt::IgnoreAspectRatio, Qt::SmoothTransformation);
            else if (size == ChessBoardWidget::BoardSize::Medium)
                return customBg.scaled(432, 473, Qt::IgnoreAspectRatio, Qt::SmoothTransformation);
            else if (size == ChessBoardWidget::BoardSize::Small)
                return customBg.scaled(292, 318, Qt::IgnoreAspectRatio, Qt::SmoothTransformation);
            else
                return customBg;

            return QPixmap();
        }
        else
        {
            qWarning() << "Failed to load custom board image:" << customBoardPath;
        }
    }

    QString folder;

    switch (size)
    {
    case ChessBoardWidget::BoardSize::Small:
        folder = "small";
        break;
    case ChessBoardWidget::BoardSize::Medium:
        folder = "middle";
        break;
    case ChessBoardWidget::BoardSize::Large:
        folder = "large";
        break;
    case ChessBoardWidget::BoardSize::Mini:
        folder = "mini";
        break;
    }

    QString fullPath = baseImagePath + "/" + folder + "/board.bmp";
    QPixmap boardImage(fullPath);

    if (boardImage.isNull())
    {
        qWarning() << "Failed to load board image:" << fullPath;
    }
    return boardImage;
}

QMap<QString, QPixmap> BoardAssetManager::loadPieces(const QString& customPieceDir,
                                                     const QString& baseImagePath,
                                                     ChessBoardWidget::PieceSize pieceSize)
{
    QMap<QString, QPixmap> piecePixmaps;
    QStringList colors = {"r", "b"};
    QStringList types = {"a", "b", "c", "k", "n", "p", "r"};

    if (!customPieceDir.isEmpty())
    {
        QDir rootDir(customPieceDir);

        // 1. SPRITESHEET HANDLING (for sets like Plastic with chessred.png / chessblack.png)
        QPixmap redSprite(rootDir.filePath("chessred.png"));
        QPixmap blackSprite(rootDir.filePath("chessblack.png"));

        if (!redSprite.isNull() && !blackSprite.isNull())
        {
            qDebug() << "[ChessBoardWidget] Phát hiện Spritesheet, đang cắt ảnh...";
            int pieceW = redSprite.width() / 7;
            int pieceH = redSprite.height();

            // Common spritesheet piece order: Rook, Knight, Bishop, Advisor, King, Cannon, Pawn
            QStringList spriteOrder = {"r", "n", "b", "a", "k", "c", "p"};

            for (int i = 0; i < 7; ++i)
            {
                piecePixmaps["r" + spriteOrder[i]] = redSprite.copy(i * pieceW, 0, pieceW, pieceH);
                piecePixmaps["b" + spriteOrder[i]] =
                    blackSprite.copy(i * pieceW, 0, pieceW, pieceH);
            }
            return piecePixmaps; // Done slicing spritesheet
        }

        // 2. INDIVIDUAL IMAGE FILES (supports large / medium / middle / small, nested subfolders,
        // and w* prefix for Red)
        QStringList preferredSizes;
        switch (pieceSize)
        {
        case ChessBoardWidget::PieceSize::Small:
            preferredSizes = {"small", "medium", "middle", "large"};
            break;
        case ChessBoardWidget::PieceSize::Medium:
            preferredSizes = {"medium", "middle", "large", "small"};
            break;
        case ChessBoardWidget::PieceSize::Large:
            preferredSizes = {"large", "medium", "middle", "small"};
            break;
        default:
            preferredSizes = {"large", "medium", "middle", "small"};
            break;
        }

        auto tryLoadFromDir = [&](const QDir& candidateDir) -> int
        {
            if (!candidateDir.exists())
                return 0;

            const QStringList extensions = {".png",  ".bmp", ".jpg", ".jpeg",
                                            ".webp", ".gif", ".svg"};
            QMap<QString, QString> fileMap; // lowercase baseName -> full path
            const QFileInfoList entries = candidateDir.entryInfoList(QDir::Files);
            for (const QFileInfo& fi : std::as_const(entries))
            {
                const QString ext = "." + fi.suffix().toLower();
                if (!extensions.contains(ext))
                    continue;
                const QString key = fi.completeBaseName().toLower();
                if (!fileMap.contains(key))
                {
                    fileMap.insert(key, fi.absoluteFilePath());
                }
            }

            if (fileMap.isEmpty())
                return 0;

            int loadedCount = 0;
            QMap<QString, QPixmap> found;
            for (const auto& pieceType : types)
            {
                for (const auto& color : colors)
                {
                    const QString targetKey = color + pieceType;
                    QString path = fileMap.value(targetKey);
                    // Fallback: some SVG sets name red pieces "wa..wr" instead of "ra..rr"
                    if (path.isEmpty() && color == "r")
                    {
                        path = fileMap.value("w" + pieceType);
                    }
                    if (!path.isEmpty())
                    {
                        QPixmap pm(path);
                        if (!pm.isNull())
                        {
                            found[targetKey] = pm;
                            ++loadedCount;
                        }
                    }
                }
            }

            if (loadedCount >= 7)
            {
                piecePixmaps = found;
                qDebug() << "[ChessBoardWidget] Loaded" << loadedCount << "pieces from"
                         << candidateDir.absolutePath();
                return loadedCount;
            }
            return 0;
        };

        // 2a. Check root directory directly (in case user selected .../large or .../medium or SVG
        // folder)
        if (tryLoadFromDir(rootDir) > 0)
            return piecePixmaps;

        // 2b. Check preferred size subfolders directly under rootDir
        for (const QString& sz : std::as_const(preferredSizes))
        {
            if (tryLoadFromDir(QDir(rootDir.filePath(sz))) > 0)
                return piecePixmaps;
        }

        // 2c. Check 1-level nested subfolders (e.g. Chessboard/PNG/large,
        // PIECE-Binghe/3D玉石/large)
        const QStringList subDirs = rootDir.entryList(QDir::Dirs | QDir::NoDotAndDotDot);
        for (const QString& sub : std::as_const(subDirs))
        {
            QDir subDir(rootDir.filePath(sub));
            if (tryLoadFromDir(subDir) > 0)
                return piecePixmaps;
            for (const QString& sz : std::as_const(preferredSizes))
            {
                if (tryLoadFromDir(QDir(subDir.filePath(sz))) > 0)
                    return piecePixmaps;
            }
        }

        qWarning() << "[ChessBoardWidget] Could not find valid piece images in:" << customPieceDir
                   << "— falling back to default pieces.";
    }

    // 3. DEFAULT BUILT-IN PIECES (used when customPieceDir is empty or no valid images were found)
    {
        QString folder;
        switch (pieceSize)
        {
        case ChessBoardWidget::PieceSize::Small:
            folder = baseImagePath + "/small/";
            break;
        case ChessBoardWidget::PieceSize::Medium:
            folder = baseImagePath + "/middle/";
            break;
        case ChessBoardWidget::PieceSize::Large:
            folder = baseImagePath + "/large/";
            break;
        default:
            folder = baseImagePath + "/small/";
            break;
        }

        for (const auto& pieceType : types)
        {
            for (const auto& color : colors)
            {
                QString fileName = QString(color) + QString(pieceType) + ".bmp";
                QString fullPath = folder + fileName;
                QPixmap pixmap(fullPath);
                if (!pixmap.isNull())
                {
                    piecePixmaps[QString(color) + QString(pieceType)] = pixmap;
                }
            }
        }
    }
    return piecePixmaps;
}

BoardGridInfo BoardAssetManager::builtinMetrics(ChessBoardWidget::BoardSize boardSize)
{
    int calculatedLeftMargin, calculatedTopMargin, calculatedCellWidth, calculatedCellHeight;
    BoardGridInfo currentGridInfo;
    switch (boardSize)
    {
    case ChessBoardWidget::BoardSize::Large:
        calculatedLeftMargin = 71;
        calculatedTopMargin = 68;
        calculatedCellWidth = 54;
        calculatedCellHeight = 54;
        break;
    case ChessBoardWidget::BoardSize::Medium:
        calculatedLeftMargin = 56;
        calculatedTopMargin = 56;
        calculatedCellWidth = 40;
        calculatedCellHeight = 40;
        break;
    case ChessBoardWidget::BoardSize::Small:
        calculatedLeftMargin = 42;
        calculatedTopMargin = 41;
        calculatedCellWidth = 26;
        calculatedCellHeight = 26;
        break;
    case ChessBoardWidget::BoardSize::Mini:
        calculatedLeftMargin = 10;
        calculatedTopMargin = 12;
        calculatedCellWidth = 16;
        calculatedCellHeight = 16;
        break;
    }

    const int calculatedPieceSize =
        static_cast<int>(qMin(calculatedCellWidth, calculatedCellHeight) * 0.90);

    currentGridInfo.hasGrid = true;
    currentGridInfo.needsDrawGrid = false;
    currentGridInfo.leftMargin = calculatedLeftMargin;
    currentGridInfo.topMargin = calculatedTopMargin;
    currentGridInfo.cellWidth = calculatedCellWidth;
    currentGridInfo.cellHeight = calculatedCellHeight;
    currentGridInfo.gridRect = QRectF(calculatedLeftMargin, calculatedTopMargin,
                                      calculatedCellWidth * 8.0, calculatedCellHeight * 9.0);
    currentGridInfo.recommendedPieceSize = calculatedPieceSize;
    currentGridInfo.confidence = 1.0;

    return currentGridInfo;
}

BoardGridInfo BoardAssetManager::metricsFromImage(const QPixmap& image, const QString& imagePath)
{
    return image.isNull() ? BoardGridInfo{} : BoardGridDetector::detect(image, imagePath);
}

#include <QCoreApplication>
#include <QFileDialog>

void BoardAssetManager::discover(QMap<QString, QString>& boardCategories,
                                 QMap<QString, QString>& pieceCategories)
{
    QString appDir = QCoreApplication::applicationDirPath();

    QString boardWithLinesPath = appDir + "/Board image co duong ke";
    QDir boardWithLinesDir(boardWithLinesPath);
    if (boardWithLinesDir.exists())
    {
        boardCategories["Board image co duong ke"] = boardWithLinesPath;
        qDebug() << "Found board category: Board image co duong ke at" << boardWithLinesPath;
    }

    QString boardSuuTamPath = appDir + "/Board suu tam";
    QDir boardSuuTamDir(boardSuuTamPath);
    if (boardSuuTamDir.exists())
    {
        boardCategories["Board suu tam"] = boardSuuTamPath;
        qDebug() << "Found board category: Board suu tam at" << boardSuuTamPath;
        QStringList subDirs = boardSuuTamDir.entryList(QDir::Dirs | QDir::NoDotAndDotDot);
        for (const QString& subDir : std::as_const(subDirs))
        {
            QString subDirPath = boardSuuTamDir.filePath(subDir);
            QString categoryName = "Board suu tam/" + subDir;
            boardCategories[categoryName] = subDirPath;
            qDebug() << "Found board subcategory:" << categoryName << "at" << subDirPath;
        }
    }

    QString pieceSetsPath = appDir + "/Background cho quan co";
    QDir pieceSetsDir(pieceSetsPath);
    if (pieceSetsDir.exists())
    {
        QStringList subDirs = pieceSetsDir.entryList(QDir::Dirs | QDir::NoDotAndDotDot);
        for (const QString& subDir : std::as_const(subDirs))
        {
            QString subDirPath = pieceSetsDir.filePath(subDir);
            QString categoryName = "Pieces/" + subDir;
            boardCategories[categoryName] = subDirPath;
            pieceCategories[subDir] = subDirPath;
            qDebug() << "Found piece set:" << categoryName << "at" << subDirPath;
        }
    }
}

QStringList BoardAssetManager::images(const QString& path)
{
    const QStringList filters = {"*.png", "*.jpg",  "*.jpeg", "*.bmp",
                                 "*.gif", "*.webp", "*.tiff", "*.svg"};
    QDir dir(path);
    QStringList result = dir.entryList(filters, QDir::Files);
    if (!result.isEmpty())
        return result;
    const QStringList subdirectories = dir.entryList(QDir::Dirs | QDir::NoDotAndDotDot);
    for (const QString& sub : std::as_const(subdirectories))
    {
        const QStringList nestedImages = QDir(dir.filePath(sub)).entryList(filters, QDir::Files);
        for (const QString& image : std::as_const(nestedImages))
            result.append(sub + "/" + image);
    }
    return result;
}

QString BoardAssetManager::firstImage(const QString& path)
{
    const QStringList found = images(path);
    return found.isEmpty() ? QString() : found.first();
}

QString BoardAssetManager::pickBoardImage(QWidget* parent)
{
    return QFileDialog::getOpenFileName(
        parent, QObject::tr("Select Board Image"), QString(),
        QObject::tr("Images (*.png *.jpg *.jpeg *.bmp);;All Files (*)"));
}

QString BoardAssetManager::pickPiecesFolder(QWidget* parent)
{
    return QFileDialog::getExistingDirectory(parent, QObject::tr("Select Pieces Folder"));
}

#include <QSettings>

BoardPreferences BoardPreferencesStore::load(int defaultSize)
{
    QSettings settings("XiangqiApp", "Preferences");
    BoardPreferences p;
    p.size = settings.value("board/size", defaultSize).toInt();
    p.customBoard = settings.value("board/customPath").toString();
    p.customPieces = settings.value("board/customPieceDir").toString();
    p.boardCategory = settings.value("board/currentCategory").toString();
    p.boardImage = settings.value("board/currentImage").toString();
    if (!QFileInfo::exists(p.customBoard))
        p.customBoard.clear();
    if (p.customPieces.isEmpty() || !QDir(p.customPieces).exists())
        p.customPieces.clear();
    p.turnLight = settings.value("board/showTurnLight", true).toBool();
    p.number = settings.value("board/showNumber", false).toBool();
    p.arrow = settings.value("board/showArrow", false).toBool();
    p.coordinate = settings.value("board/showCoordinate", false).toBool();
    settings.remove("board/showPieceShadow");
    return p;
}

void BoardPreferencesStore::save(const BoardPreferences& p)
{
    QSettings settings("XiangqiApp", "Preferences");
    settings.setValue("board/size", p.size);
    settings.setValue("board/customPath", p.customBoard);
    settings.setValue("board/customPieceDir", p.customPieces);
    settings.setValue("board/currentCategory", p.boardCategory);
    settings.setValue("board/currentImage", p.boardImage);
    settings.setValue("board/showTurnLight", p.turnLight);
    settings.setValue("board/showNumber", p.number);
    settings.setValue("board/showArrow", p.arrow);
    settings.setValue("board/showCoordinate", p.coordinate);
}

void BoardPreferencesStore::apply(const BoardPreferences& p, int& size, QString& board,
                                  QString& currentFile, QString& pieces, bool& light, bool& number,
                                  bool& arrow, bool& coordinate, QAction* arrowAction,
                                  QAction* coordinateAction)
{
    size = p.size;
    board = currentFile = p.customBoard;
    pieces = p.customPieces;
    light = p.turnLight;
    number = p.number;
    arrow = p.arrow;
    coordinate = p.coordinate;
    if (arrowAction)
        arrowAction->setChecked(arrow);
    if (coordinateAction)
        coordinateAction->setChecked(coordinate);
}
