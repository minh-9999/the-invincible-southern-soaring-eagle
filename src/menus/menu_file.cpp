// MenuFile implementation: handles New/Open/Save/Save As, Game Properties, and Recent Files.
#include "menu_file.h"
#include "../chess/ChessBoardWidget.h"
#include "menu_utils.h"

#include <QAction>
#include <QComboBox>
#include <QCoreApplication>
#include <QDateEdit>
#include <QDialog>
#include <QDialogButtonBox>
#include <QFileDialog>
#include <QFileInfo>
#include <QFormLayout>
#include <QIcon>
#include <QLineEdit>
#include <QMenu>
#include <QMenuBar>
#include <QMessageBox>
#include <QSettings>
#include <QTextEdit>
#include <QToolBar>

MenuFile::MenuFile(QMainWindow* mainWindow, ChessBoardWidget* chessBoard)
    : QObject(mainWindow), m_mainWindow(mainWindow), m_chessBoard(chessBoard)
{
}

QMenu* MenuFile::fileMenus()
{
    QMenu* menuFile = new QMenu(QCoreApplication::translate("MenuFile", "File"), m_mainWindow);

    QAction* actNew = menuFile->addAction(QIcon(":/icons/new_icon.png"),
                                          QCoreApplication::translate("MenuFile", "New"));
    actNew->setShortcut(QKeySequence("Ctrl+N"));

    QAction* actOpen = menuFile->addAction(QIcon(":/icons/open_icon.png"),
                                           QCoreApplication::translate("MenuFile", "Open..."));
    actOpen->setShortcut(QKeySequence("Ctrl+O"));

    QAction* actSave = menuFile->addAction(QIcon(":/icons/save_icon.png"),
                                           QCoreApplication::translate("MenuFile", "Save"));
    actSave->setShortcut(QKeySequence("Ctrl+S"));

    QAction* actSaveAs = menuFile->addAction(QIcon(":/icons/save_as_icon.png"),
                                             QCoreApplication::translate("MenuFile", "Save As..."));
    actSaveAs->setShortcut(QKeySequence("Ctrl+Shift+S"));

    MenuUtils::addFullWidthSeparator(menuFile, 2);

    // Setup Recent Files menu
    recentFilesMenu = new QMenu(tr("Recent Files"), m_mainWindow);
    for (int i = 0; i < MaxRecentFiles; ++i)
    {
        QAction* act = new QAction(this);
        act->setVisible(false);
        connect(act, &QAction::triggered, this, &MenuFile::openRecentFile);
        recentFilesMenu->addAction(act);
        recentFileActions.append(act);
    }
    menuFile->addMenu(recentFilesMenu);
    updateRecentFiles();

    MenuUtils::addFullWidthSeparator(menuFile, 2);

    QAction* actExit = menuFile->addAction(QIcon(":/icons/exit_icon.png"),
                                           QCoreApplication::translate("MenuFile", "Exit"));
    actExit->setShortcut(QKeySequence("Ctrl+Q"));

    QAction* actGameProps =
        menuFile->addAction(QIcon(":/icons/properties_icon.png"),
                            QCoreApplication::translate("MenuFile", "Game Properties"));
    actGameProps->setShortcut(QKeySequence("Ctrl+P"));

    m_mainWindow->menuBar()->addMenu(menuFile);

    connect(actNew, &QAction::triggered, this, &MenuFile::newGame);
    connect(actOpen, &QAction::triggered, this, &MenuFile::openGame);
    connect(actSave, &QAction::triggered, this, &MenuFile::saveGame);
    connect(actSaveAs, &QAction::triggered, this, &MenuFile::saveGameAs);
    connect(actExit, &QAction::triggered, m_mainWindow, &QMainWindow::close);
    connect(actGameProps, &QAction::triggered, this, &MenuFile::showGameProperties);

    return menuFile;
}

void MenuFile::addFileActionsToToolBar(QToolBar* toolBar)
{
    QAction* actionNew = new QAction(QIcon(":/icons/new_icon.png"), "New", toolBar);
    QAction* actionOpen = new QAction(QIcon(":/icons/open_icon.png"), "Open...", toolBar);
    QAction* actionSave = new QAction(QIcon(":/icons/save_icon.png"), "Save", toolBar);
    QAction* actionSaveAs = new QAction(QIcon(":/icons/save_as_icon.png"), "Save As...", toolBar);

    toolBar->addAction(actionNew);
    toolBar->addAction(actionOpen);
    toolBar->addAction(actionSave);
    toolBar->addAction(actionSaveAs);

    connect(actionNew, &QAction::triggered, this, &MenuFile::newGame);
    connect(actionOpen, &QAction::triggered, this, &MenuFile::openGame);
    connect(actionSave, &QAction::triggered, this, &MenuFile::saveGame);
    connect(actionSaveAs, &QAction::triggered, this, &MenuFile::saveGameAs);
}

void MenuFile::newGame()
{
    m_chessBoard->resetBoard();
    emit newGameStarted();
}

void MenuFile::openGame()
{
    QString fileName = QFileDialog::getOpenFileName(
        m_mainWindow,
        tr("Open Game"), // dialog title
        "",
        tr("Game Files (*.pgn *.che *.xqf *.mxq);;All Files (*)") // file filter
    );

    if (!fileName.isEmpty())
    {
        m_chessBoard->loadFromFile(fileName);
        currentFileName = fileName;
        addRecentFile(fileName);
        emit fileOpened(fileName);
    }
}

void MenuFile::saveGame()
{
    if (currentFileName.isEmpty())
    {
        saveGameAs();
        return;
    }

    if (currentFileName.endsWith(".pgn"))
    {
        m_chessBoard->saveAsPGN(currentFileName);
    }
    else if (currentFileName.endsWith(".xqf"))
    {
        m_chessBoard->saveAsXQF(currentFileName);
    }
    else
    {
        QMessageBox::warning(m_mainWindow, tr("Save Error"), tr("Unsupported file format!"));
    }
}

void MenuFile::saveGameAs()
{
    QString fileName = QFileDialog::getSaveFileName(m_mainWindow,
                                                    tr("Save Game As"), // dialog title
                                                    "",
                                                    tr("XQF Files (*.xqf)") // format filter
    );

    if (!fileName.isEmpty())
    {
        currentFileName = fileName;
        m_chessBoard->saveAsXQF(currentFileName); // Save chess game in XQF format
        addRecentFile(currentFileName);
    }
}

void MenuFile::showGameProperties()
{
    QDialog dialog(m_mainWindow);
    dialog.setWindowTitle(tr("Game Properties"));
    dialog.setMinimumWidth(400);

    QFormLayout* layout = new QFormLayout(&dialog);

    QLineEdit* redPlayer = new QLineEdit(&dialog);
    QLineEdit* blackPlayer = new QLineEdit(&dialog);
    QLineEdit* event = new QLineEdit(&dialog);
    QDateEdit* date = new QDateEdit(QDate::currentDate(), &dialog);
    date->setCalendarPopup(true);
    QComboBox* result = new QComboBox(&dialog);
    result->addItems(
        {tr("Unknown"), tr("1-0 (Red Wins)"), tr("0-1 (Black Wins)"), tr("1/2-1/2 (Draw)")});
    QTextEdit* notes = new QTextEdit(&dialog);

    layout->addRow(tr("Red Player:"), redPlayer);
    layout->addRow(tr("Black Player:"), blackPlayer);
    layout->addRow(tr("Event:"), event);
    layout->addRow(tr("Date:"), date);
    layout->addRow(tr("Result:"), result);
    layout->addRow(tr("Notes:"), notes);

    QDialogButtonBox* buttonBox = new QDialogButtonBox(
        QDialogButtonBox::Ok | QDialogButtonBox::Cancel, Qt::Horizontal, &dialog);
    layout->addRow(buttonBox);

    connect(buttonBox, &QDialogButtonBox::accepted, &dialog, &QDialog::accept);
    connect(buttonBox, &QDialogButtonBox::rejected, &dialog, &QDialog::reject);

    if (dialog.exec() == QDialog::Accepted)
    {
        // Save properties logic could go here
    }
}

void MenuFile::updateRecentFiles()
{
    QSettings settings("MyCompany", "TheInvincibleSouthernSoaringEagle");
    recentFiles = settings.value("recentFiles").toStringList();

    int numRecentFiles = qMin(recentFiles.size(), (int)MaxRecentFiles);

    for (int i = 0; i < numRecentFiles; ++i)
    {
        QString text = QString("&%1 %2").arg(i + 1).arg(QFileInfo(recentFiles[i]).fileName());
        recentFileActions[i]->setText(text);
        recentFileActions[i]->setData(recentFiles[i]);
        recentFileActions[i]->setVisible(true);
    }
    for (int j = numRecentFiles; j < MaxRecentFiles; ++j)
    {
        recentFileActions[j]->setVisible(false);
    }
}

void MenuFile::addRecentFile(const QString& fileName)
{
    QSettings settings("MyCompany", "TheInvincibleSouthernSoaringEagle");
    QStringList files = settings.value("recentFiles").toStringList();
    files.removeAll(fileName);
    files.prepend(fileName);
    while (files.size() > MaxRecentFiles)
        files.removeLast();

    settings.setValue("recentFiles", files);
    updateRecentFiles();
}

void MenuFile::openRecentFile()
{
    QAction* action = qobject_cast<QAction*>(sender());
    if (action)
    {
        QString fileName = action->data().toString();
        m_chessBoard->loadFromFile(fileName);
        currentFileName = fileName;
        addRecentFile(fileName);
        emit fileOpened(fileName);
    }
}
