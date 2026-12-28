#pragma once
#include "ChessBoardWidget.h"
#include <QMap>
#include <QPixmap>

struct BoardAssetState
{
    QPixmap board;
    QMap<QString, QPixmap> pieces;
    ChessBoardWidget::PieceSize pieceSize;
};

class BoardAssetManager
{
public:
    static QPixmap loadBoard(ChessBoardWidget::BoardSize size, const QString& customBoardPath,
                             const QString& baseImagePath);
    static QMap<QString, QPixmap> loadPieces(const QString& customPieceDir,
                                             const QString& baseImagePath,
                                             ChessBoardWidget::PieceSize pieceSize);
    static BoardAssetState load(ChessBoardWidget::BoardSize size, const QString& customBoard,
                                const QString& customPieces, const QString& basePath);

    // Geometry of built-in and custom board images (formerly BoardLayoutMetrics)
    static BoardGridInfo builtinMetrics(ChessBoardWidget::BoardSize size);
    static BoardGridInfo metricsFromImage(const QPixmap& image, const QString& imagePath);

    // Asset discovery & pickers (formerly BoardAssetCatalog / BoardAssetPicker)
    static void discover(QMap<QString, QString>& boards, QMap<QString, QString>& pieces);
    static QStringList images(const QString& path);
    static QString firstImage(const QString& path);
    static QString pickBoardImage(QWidget* parent);
    static QString pickPiecesFolder(QWidget* parent);
};

// Persistent board preferences (formerly BoardPreferencesStore.h)
struct BoardPreferences
{
    int size;
    QString customBoard;
    QString customPieces;
    QString boardCategory;
    QString boardImage;
    bool turnLight;
    bool number;
    bool arrow;
    bool coordinate;
};

class BoardPreferencesStore
{
public:
    static BoardPreferences load(int defaultSize);
    static void save(const BoardPreferences& preferences);
    static void apply(const BoardPreferences& preferences, int& boardSize, QString& customBoard,
                      QString& currentBoardFile, QString& customPieces, bool& turnLight,
                      bool& number, bool& arrow, bool& coordinate, QAction* arrowAction,
                      QAction* coordinateAction);
};
