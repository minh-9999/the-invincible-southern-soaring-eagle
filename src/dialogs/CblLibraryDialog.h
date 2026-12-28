#pragma once

#include "BoardGameIO.h"
#include <QDialog>
#include <QVector>

class QLineEdit;
class QPlainTextEdit;
class QTableWidget;
class QTreeWidget;

class CblLibraryDialog final : public QDialog
{
    Q_OBJECT

public:
    explicit CblLibraryDialog(const QString& fileName, const QVector<CbrGameData>& games,
                              QWidget* parent = nullptr, int initialGameIndex = 0,
                              QVector<int> initialMoveTreePath = {});

    int selectedGameIndex() const;
    QVector<int> selectedMoveTreePath() const;

private:
    void selectGame(int index);
    void populateMoveTree(int gameIndex);
    void filterGames(const QString& text);

    const QVector<CbrGameData>& m_games;
    int m_selectedGameIndex = -1;
    QVector<int> m_selectedMoveTreePath;
    QLineEdit* m_search = nullptr;
    QTreeWidget* m_libraryTree = nullptr;
    QTableWidget* m_gameTable = nullptr;
    QTreeWidget* m_moveTree = nullptr;
    QPlainTextEdit* m_gameInfo = nullptr;
};
