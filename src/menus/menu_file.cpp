// MenuFile implementation: handles New/Open/Save/Save As, Game Properties, and Recent Files.
#include "menu_file.h"
#include "../utils/LastUsedDirectory.h"
#include "../xiangqi/ChessBoardWidget.h"
#include "menu_utils.h"

#include <QAction>
#include <QCheckBox>
#include <QComboBox>
#include <QCoreApplication>
#include <QDateEdit>
#include <QDesktopServices>
#include <QDialog>
#include <QDialogButtonBox>
#include <QFileDialog>
#include <QFileInfo>
#include <QFormLayout>
#include <QGridLayout>
#include <QGroupBox>
#include <QHBoxLayout>
#include <QIcon>
#include <QLabel>
#include <QLineEdit>
#include <QMenu>
#include <QMenuBar>
#include <QMessageBox>
#include <QPushButton>
#include <QRadioButton>
#include <QSettings>
#include <QTextEdit>
#include <QToolBar>
#include <QUrl>
#include <QVBoxLayout>

#ifdef Q_OS_WIN
#include <shlobj.h>
#include <windows.h>
#endif

namespace
{
#ifdef Q_OS_WIN
QString readRegistryDefault(const QString& subKey)
{
    HKEY key = nullptr;
    const std::wstring wideKey = subKey.toStdWString();
    if (RegOpenKeyExW(HKEY_CURRENT_USER, wideKey.c_str(), 0, KEY_QUERY_VALUE, &key) !=
        ERROR_SUCCESS)
        return {};

    wchar_t value[32768] = {};
    DWORD type = 0;
    DWORD size = sizeof(value);
    const LONG result =
        RegQueryValueExW(key, nullptr, nullptr, &type, reinterpret_cast<LPBYTE>(value), &size);
    RegCloseKey(key);
    return result == ERROR_SUCCESS && type == REG_SZ ? QString::fromWCharArray(value) : QString();
}

bool writeRegistryString(const QString& subKey, const QString& valueName, const QString& value)
{
    HKEY key = nullptr;
    const std::wstring wideKey = subKey.toStdWString();
    if (RegCreateKeyExW(HKEY_CURRENT_USER, wideKey.c_str(), 0, nullptr, 0, KEY_SET_VALUE, nullptr,
                        &key, nullptr) != ERROR_SUCCESS)
        return false;

    const std::wstring wideName = valueName.toStdWString();
    const std::wstring wideValue = value.toStdWString();
    const LONG result =
        RegSetValueExW(key, valueName.isEmpty() ? nullptr : wideName.c_str(), 0, REG_SZ,
                       reinterpret_cast<const BYTE*>(wideValue.c_str()),
                       static_cast<DWORD>((wideValue.size() + 1) * sizeof(wchar_t)));
    RegCloseKey(key);
    return result == ERROR_SUCCESS;
}

void removeRegistryTree(const QString& subKey)
{
    const std::wstring wideKey = subKey.toStdWString();
    RegDeleteTreeW(HKEY_CURRENT_USER, wideKey.c_str());
}

void removeRegistryValue(const QString& subKey, const QString& valueName)
{
    HKEY key = nullptr;
    const std::wstring wideKey = subKey.toStdWString();
    const std::wstring wideName = valueName.toStdWString();
    if (RegOpenKeyExW(HKEY_CURRENT_USER, wideKey.c_str(), 0, KEY_SET_VALUE, &key) == ERROR_SUCCESS)
    {
        RegDeleteValueW(key, wideName.c_str());
        RegCloseKey(key);
    }
}

bool updateWindowsFileAssociation(const QString& extension, bool enabled, QSettings& settings,
                                  QString* errorOut)
{
    const QString ext = extension.toLower();
    const QString shortExt = ext.mid(1);
    const QString progId = QStringLiteral("TheInvincibleSouthernSoaringEagle.%1").arg(shortExt);
    const QString extensionKey = QStringLiteral("Software\\Classes\\%1").arg(ext);
    const QString progIdKey = QStringLiteral("Software\\Classes\\%1").arg(progId);
    const QString previousKey = QStringLiteral("previousDefault/%1").arg(shortExt);

    if (enabled)
    {
        if (!settings.contains(previousKey))
        {
            const QString previous = readRegistryDefault(extensionKey);
            settings.setValue(previousKey, previous == progId ? QString() : previous);
        }

        const QString executable = QCoreApplication::applicationFilePath();
        const QString quotedExecutable = QStringLiteral("\"") + executable + QStringLiteral("\"");
        const QString openCommand = quotedExecutable + QStringLiteral(" \"%1\"");
        const bool success =
            writeRegistryString(extensionKey, QString(), progId) &&
            writeRegistryString(progIdKey, QString(),
                                QStringLiteral("The Invincible Southern Soaring Eagle") +
                                    QStringLiteral(" %1 File").arg(shortExt.toUpper())) &&
            writeRegistryString(progIdKey + QStringLiteral("\\DefaultIcon"), QString(),
                                quotedExecutable + QStringLiteral(",0")) &&
            writeRegistryString(progIdKey + QStringLiteral("\\shell\\open\\command"), QString(),
                                openCommand) &&
            writeRegistryString(extensionKey + QStringLiteral("\\OpenWithProgids"), progId,
                                QString());
        if (!success)
        {
            if (errorOut)
                *errorOut =
                    QObject::tr("Windows could not register the %1 file association.").arg(ext);
            return false;
        }

        const QString capabilities = QStringLiteral("Software\\XiangqiApp\\Capabilities");
        if (!writeRegistryString(capabilities, QStringLiteral("ApplicationName"),
                                 QStringLiteral("The Invincible Southern Soaring Eagle")) ||
            !writeRegistryString(capabilities, QStringLiteral("ApplicationDescription"),
                                 QStringLiteral("Xiangqi game and library viewer")) ||
            !writeRegistryString(capabilities + QStringLiteral("\\FileAssociations"), ext,
                                 progId) ||
            !writeRegistryString(QStringLiteral("Software\\RegisteredApplications"),
                                 QStringLiteral("The Invincible Southern Soaring Eagle"),
                                 QStringLiteral("Software\\XiangqiApp\\Capabilities")))
        {
            if (errorOut)
                *errorOut = QObject::tr("The %1 file handler was created, but Windows could not "
                                        "add it to the Default Apps list.")
                                .arg(ext);
            return false;
        }
    }
    else
    {
        if (readRegistryDefault(extensionKey) == progId)
        {
            const QString previous = settings.value(previousKey).toString();
            if (previous.isEmpty())
            {
                HKEY key = nullptr;
                const std::wstring wideKey = extensionKey.toStdWString();
                if (RegOpenKeyExW(HKEY_CURRENT_USER, wideKey.c_str(), 0, KEY_SET_VALUE, &key) ==
                    ERROR_SUCCESS)
                {
                    RegDeleteValueW(key, nullptr);
                    RegCloseKey(key);
                }
            }
            else if (!writeRegistryString(extensionKey, QString(), previous))
            {
                if (errorOut)
                    *errorOut =
                        QObject::tr("Windows could not restore the previous handler for %1.")
                            .arg(ext);
                return false;
            }
        }
        removeRegistryTree(progIdKey);
        removeRegistryValue(extensionKey + QStringLiteral("\\OpenWithProgids"), progId);
        settings.remove(previousKey);
        HKEY fileAssociationsKey = nullptr;
        const std::wstring capabilitiesSubKey =
            QStringLiteral("Software\\XiangqiApp\\Capabilities\\FileAssociations").toStdWString();
        if (RegOpenKeyExW(HKEY_CURRENT_USER, capabilitiesSubKey.c_str(), 0, KEY_SET_VALUE,
                          &fileAssociationsKey) == ERROR_SUCCESS)
        {
            const std::wstring wideExt = ext.toStdWString();
            RegDeleteValueW(fileAssociationsKey, wideExt.c_str());
            RegCloseKey(fileAssociationsKey);
        }
    }

    SHChangeNotify(SHCNE_ASSOCCHANGED, SHCNF_IDLIST, nullptr, nullptr);
    return true;
}
#endif
} // namespace

MenuFile::MenuFile(QMainWindow* mainWindow, ChessBoardWidget* chessBoard)
    : QObject(mainWindow), m_mainWindow(mainWindow), m_chessBoard(chessBoard)
{
}

QMenu* MenuFile::fileMenus()
{
    QMenu* menuFile = new QMenu(QCoreApplication::translate("MenuFile", "File"), m_mainWindow);

    QAction* actNew = menuFile->addAction(QIcon(":/icons/new.png"),
                                          QCoreApplication::translate("MenuFile", "New"));
    actNew->setShortcut(QKeySequence("Ctrl+N"));

    QAction* actOpen = menuFile->addAction(QIcon(":/icons/open.png"),
                                           QCoreApplication::translate("MenuFile", "Open ..."));
    actOpen->setShortcut(QKeySequence("Ctrl+O"));

    QAction* actSave = menuFile->addAction(QIcon(":/icons/save.png"),
                                           QCoreApplication::translate("MenuFile", "Save"));
    actSave->setShortcut(QKeySequence("Ctrl+S"));

    QAction* actSaveAs = menuFile->addAction(
        QIcon(":/icons/save_as.png"), QCoreApplication::translate("MenuFile", "Save As ..."));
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

    QAction* actGameProps =
        menuFile->addAction(QIcon(":/icons/properties.png"),
                            QCoreApplication::translate("MenuFile", "Game Properties ..."));
    actGameProps->setShortcut(QKeySequence("Ctrl+Shift+P"));

    QAction* actFileAssoc =
        menuFile->addAction(QCoreApplication::translate("MenuFile", "File Association ..."));

    QAction* actExit = menuFile->addAction(QIcon(":/icons/exit.png"),
                                           QCoreApplication::translate("MenuFile", "Exit"));
    actExit->setShortcut(QKeySequence("Ctrl+Q"));

    m_mainWindow->menuBar()->addMenu(menuFile);

    connect(actNew, &QAction::triggered, this, &MenuFile::newGame);
    connect(actOpen, &QAction::triggered, this, &MenuFile::openGame);
    connect(actSave, &QAction::triggered, this, &MenuFile::saveGame);
    connect(actSaveAs, &QAction::triggered, this, &MenuFile::saveGameAs);
    connect(actGameProps, &QAction::triggered, this, &MenuFile::showGameProperties);
    connect(actFileAssoc, &QAction::triggered, this, &MenuFile::showFileAssociation);
    connect(actExit, &QAction::triggered, m_mainWindow, &QMainWindow::close);

    return menuFile;
}

void MenuFile::addFileActionsToToolBar(QToolBar* toolBar)
{
    QAction* actionNew = new QAction(QIcon(":/icons/new.png"), "New", toolBar);
    QAction* actionOpen = new QAction(QIcon(":/icons/open.png"), "Open...", toolBar);
    QAction* actionSave = new QAction(QIcon(":/icons/save.png"), "Save", toolBar);
    QAction* actionSaveAs = new QAction(QIcon(":/icons/save_as.png"), "Save As...", toolBar);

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
        m_mainWindow, tr("Open"), LastUsedDirectory::get(QStringLiteral("game")),
        tr("Supported game formats (*.pfc *.cbf *.pgn *.xqf *.mxq *.che *.cbr *.cbl);;"
           "Pengfei chess record (*.pfc);;"
           "CCBridge XML (*.cbf);;"
           "CCBridge Record (*.cbr);;"
           "CCBridge Library (*.cbl);;"
           "Xiangqi Studio format (*.xqf);;"
           "Portable Game Notation (*.pgn);;"
           "QQ Chess File (*.che);;"
           "YT Chess File (*.mxq);;"
           "All Files (*.*)"));

    if (!fileName.isEmpty())
        openFile(fileName);
}

bool MenuFile::openFile(const QString& fileName)
{
    if (fileName.isEmpty())
        return false;

    LastUsedDirectory::rememberFile(QStringLiteral("game"), fileName);
    if (QFileInfo(fileName).suffix().compare(QStringLiteral("chm"), Qt::CaseInsensitive) == 0)
    {
        QDesktopServices::openUrl(QUrl::fromLocalFile(fileName));
        return true;
    }
    if (!m_chessBoard->loadFromFile(fileName))
        return false;

    currentFileName = fileName;
    addRecentFile(fileName);
    emit fileOpened(fileName);
    return true;
}

void MenuFile::saveGame()
{
    const QString suffix = QFileInfo(currentFileName).suffix().toLower();
    if (currentFileName.isEmpty() || (suffix != "pgn" && suffix != "pfc" && suffix != "cbr" &&
                                      suffix != "xqf" && suffix != "mxq"))
    {
        saveGameAs();
        return;
    }

    QString error;
    const bool saved = suffix == "pgn"   ? m_chessBoard->saveAsPGN(currentFileName, &error)
                       : suffix == "pfc" ? m_chessBoard->saveAsPFC(currentFileName, &error)
                       : suffix == "cbr" ? m_chessBoard->saveAsCBR(currentFileName, &error)
                       : suffix == "xqf" ? m_chessBoard->saveAsXQF(currentFileName, &error)
                                         : m_chessBoard->saveAsMXQ(currentFileName, &error);
    if (!saved)
        QMessageBox::warning(m_mainWindow, tr("Save Error"), error);
}

void MenuFile::saveGameAs()
{
    QString selectedFilter;
    QString fileName = QFileDialog::getSaveFileName(
        m_mainWindow, tr("Save As"), "",
        tr("Supported game formats (*.pgn *.pfc *.cbr *.xqf *.mxq);;Portable Game Notation "
           "(*.pgn);;"
           "Pengfei chess record (*.pfc);;CCBridge Record (*.cbr);;"
           "Xiangqi Studio format (*.xqf);;"
           "MXQ Record (*.mxq)"),
        &selectedFilter);

    if (fileName.isEmpty())
        return;

    QString suffix = QFileInfo(fileName).suffix().toLower();
    if (suffix.isEmpty())
    {
        suffix = selectedFilter.contains("*.mxq")   ? QStringLiteral("mxq")
                 : selectedFilter.contains("*.xqf") ? QStringLiteral("xqf")
                 : selectedFilter.contains("*.cbr") ? QStringLiteral("cbr")
                 : selectedFilter.contains("*.pfc") ? QStringLiteral("pfc")
                                                    : QStringLiteral("pgn");
        fileName += QLatin1Char('.') + suffix;
    }
    if (suffix != "pgn" && suffix != "pfc" && suffix != "cbr" && suffix != "xqf" && suffix != "mxq")
    {
        QMessageBox::warning(
            m_mainWindow, tr("Save Error"),
            tr("Choose PGN (.pgn), PFC (.pfc), CBR (.cbr), XQF (.xqf), or MXQ (.mxq)."));
        return;
    }

    QString error;
    const bool saved = suffix == "pgn"   ? m_chessBoard->saveAsPGN(fileName, &error)
                       : suffix == "pfc" ? m_chessBoard->saveAsPFC(fileName, &error)
                       : suffix == "cbr" ? m_chessBoard->saveAsCBR(fileName, &error)
                       : suffix == "xqf" ? m_chessBoard->saveAsXQF(fileName, &error)
                                         : m_chessBoard->saveAsMXQ(fileName, &error);
    if (!saved)
    {
        QMessageBox::warning(m_mainWindow, tr("Save Error"), error);
        return;
    }
    currentFileName = fileName;
    addRecentFile(fileName);
}

void MenuFile::showGameProperties()
{
    QDialog dialog(m_mainWindow);
    dialog.setWindowTitle(tr("Game Property"));
    dialog.setWindowFlags(Qt::Window | Qt::WindowCloseButtonHint | Qt::WindowMinMaxButtonsHint);

    QVBoxLayout* mainLayout = new QVBoxLayout(&dialog);
    mainLayout->setSizeConstraint(QLayout::SetMinimumSize);
    mainLayout->setContentsMargins(16, 16, 16, 16);
    mainLayout->setSpacing(14);

    QGridLayout* grid = new QGridLayout();
    grid->setHorizontalSpacing(14);
    grid->setVerticalSpacing(14);

    QLineEdit* eventEdit = new QLineEdit(&dialog);
    QLineEdit* dateEdit = new QLineEdit(&dialog);
    QLineEdit* siteEdit = new QLineEdit(&dialog);
    QLineEdit* redPlayerEdit = new QLineEdit("Player2", &dialog);
    QLineEdit* blackPlayerEdit = new QLineEdit("Player1", &dialog);
    QLineEdit* timeRuleEdit = new QLineEdit(&dialog);
    QLineEdit* redTimeEdit = new QLineEdit(&dialog);
    QLineEdit* blackTimeEdit = new QLineEdit(&dialog);
    QLineEdit* remarkerEdit = new QLineEdit(&dialog);
    QLineEdit* writerEdit = new QLineEdit(&dialog);

    grid->addWidget(new QLabel(tr("Event"), &dialog), 0, 0);
    grid->addWidget(eventEdit, 0, 1, 1, 3);

    grid->addWidget(new QLabel(tr("Date"), &dialog), 1, 0);
    grid->addWidget(dateEdit, 1, 1);
    grid->addWidget(new QLabel(tr("Site"), &dialog), 1, 2);
    grid->addWidget(siteEdit, 1, 3);

    grid->addWidget(new QLabel(tr("Red Player"), &dialog), 2, 0);
    grid->addWidget(redPlayerEdit, 2, 1);
    grid->addWidget(new QLabel(tr("Black Player"), &dialog), 2, 2);
    grid->addWidget(blackPlayerEdit, 2, 3);

    grid->addWidget(new QLabel(tr("Time Rule"), &dialog), 3, 0);
    grid->addWidget(timeRuleEdit, 3, 1, 1, 3);

    grid->addWidget(new QLabel(tr("Red Time"), &dialog), 4, 0);
    grid->addWidget(redTimeEdit, 4, 1);
    grid->addWidget(new QLabel(tr("Black Time"), &dialog), 4, 2);
    grid->addWidget(blackTimeEdit, 4, 3);

    mainLayout->addLayout(grid);

    // Game Result group
    QGroupBox* resultGroup = new QGroupBox(tr("Game Result"), &dialog);
    resultGroup->setStyleSheet(
        "QGroupBox { border: 1.5px solid #9ACD32; border-radius: 6px; "
        "margin-top: 12px; padding-top: 10px; font-weight: bold; } "
        "QGroupBox::title { subcontrol-origin: margin; subcontrol-position: top left; "
        "padding: 0 5px; left: 10px; }");
    QHBoxLayout* resultLayout = new QHBoxLayout(resultGroup);
    QRadioButton* redWinRadio = new QRadioButton(tr("Red Win"), resultGroup);
    QRadioButton* drawGameRadio = new QRadioButton(tr("Draw Game"), resultGroup);
    QRadioButton* blackWinRadio = new QRadioButton(tr("Black Win"), resultGroup);
    QRadioButton* unknownRadio = new QRadioButton(tr("Unknown"), resultGroup);
    unknownRadio->setChecked(true);
    resultLayout->addWidget(redWinRadio);
    resultLayout->addWidget(drawGameRadio);
    resultLayout->addWidget(blackWinRadio);
    resultLayout->addWidget(unknownRadio);
    mainLayout->addWidget(resultGroup);

    // Remarker / Writer row
    QGridLayout* bottomGrid = new QGridLayout();
    bottomGrid->setHorizontalSpacing(14);
    bottomGrid->addWidget(new QLabel(tr("Remarker"), &dialog), 0, 0);
    bottomGrid->addWidget(remarkerEdit, 0, 1);
    bottomGrid->addWidget(new QLabel(tr("Writer"), &dialog), 0, 2);
    bottomGrid->addWidget(writerEdit, 0, 3);
    mainLayout->addLayout(bottomGrid);

    // Centered OK / Cancel buttons
    QHBoxLayout* btnLayout = new QHBoxLayout();
    btnLayout->addStretch();
    QPushButton* okBtn = new QPushButton(tr("OK"), &dialog);
    okBtn->setDefault(true);
    okBtn->setMinimumSize(100, 30);
    QPushButton* cancelBtn = new QPushButton(tr("Cancel"), &dialog);
    cancelBtn->setMinimumSize(100, 30);
    btnLayout->addWidget(okBtn);
    btnLayout->addSpacing(24);
    btnLayout->addWidget(cancelBtn);
    btnLayout->addStretch();
    mainLayout->addLayout(btnLayout);

    connect(okBtn, &QPushButton::clicked, &dialog, &QDialog::accept);
    connect(cancelBtn, &QPushButton::clicked, &dialog, &QDialog::reject);

    if (dialog.exec() == QDialog::Accepted)
    {
        // Save properties logic could go here
    }
}

void MenuFile::showFileAssociation()
{
    QDialog dialog(m_mainWindow);
    dialog.setWindowTitle(tr("File Association"));
    dialog.setWindowFlags(Qt::Window | Qt::WindowCloseButtonHint | Qt::WindowMinMaxButtonsHint);

    QVBoxLayout* mainLayout = new QVBoxLayout(&dialog);
    mainLayout->setSizeConstraint(QLayout::SetMinimumSize);
    mainLayout->setContentsMargins(20, 20, 20, 20);
    mainLayout->setSpacing(18);

    QVBoxLayout* listLayout = new QVBoxLayout();
    listLayout->setSpacing(14);

    QSettings settings("XiangqiApp", "FileAssociations");
    QCheckBox* pgnCheck = new QCheckBox(tr("Portable Game Notation (*.pgn)"), &dialog);
    QCheckBox* pfcCheck = new QCheckBox(tr("Pengfei chess record (*.pfc)"), &dialog);
    QCheckBox* xqfCheck = new QCheckBox(tr("Xiangqi Studio format (*.xqf)"), &dialog);
    QCheckBox* cheCheck = new QCheckBox(tr("QQ Chess File (*.che)"), &dialog);
    QCheckBox* mxqCheck = new QCheckBox(tr("YT Chess File (*.mxq)"), &dialog);
    QCheckBox* cbrCheck = new QCheckBox(tr("CCBridge Record (*.cbr)"), &dialog);
    QCheckBox* cblCheck = new QCheckBox(tr("CCBridge Library (*.cbl)"), &dialog);

    pgnCheck->setChecked(settings.value("pgn", false).toBool());
    pfcCheck->setChecked(settings.value("pfc", false).toBool());
    xqfCheck->setChecked(settings.value("xqf", false).toBool());
    cheCheck->setChecked(settings.value("che", false).toBool());
    mxqCheck->setChecked(settings.value("mxq", false).toBool());
    cbrCheck->setChecked(settings.value("cbr", false).toBool());
    cblCheck->setChecked(settings.value("cbl", false).toBool());

    listLayout->addWidget(pgnCheck);
    listLayout->addWidget(pfcCheck);
    listLayout->addWidget(xqfCheck);
    listLayout->addWidget(cheCheck);
    listLayout->addWidget(mxqCheck);
    listLayout->addWidget(cbrCheck);
    listLayout->addWidget(cblCheck);
    mainLayout->addLayout(listLayout);

    auto* associationNote = new QLabel(
        tr("Windows may still require selecting this app under Default Apps if another app "
           "already owns an extension."),
        &dialog);
    associationNote->setWordWrap(true);
    mainLayout->addWidget(associationNote);

    // Centered OK / Cancel buttons
    QHBoxLayout* btnLayout = new QHBoxLayout();
    btnLayout->addStretch();
    QPushButton* okBtn = new QPushButton(tr("OK"), &dialog);
    okBtn->setDefault(true);
    okBtn->setMinimumSize(100, 30);
    QPushButton* cancelBtn = new QPushButton(tr("Cancel"), &dialog);
    cancelBtn->setMinimumSize(100, 30);
    btnLayout->addWidget(okBtn);
    btnLayout->addSpacing(24);
    btnLayout->addWidget(cancelBtn);
    btnLayout->addStretch();
    mainLayout->addLayout(btnLayout);

    connect(okBtn, &QPushButton::clicked, &dialog, &QDialog::accept);
    connect(cancelBtn, &QPushButton::clicked, &dialog, &QDialog::reject);

    if (dialog.exec() == QDialog::Accepted)
    {
        QStringList errors;
        const auto applyAssociation =
            [&settings, &errors](const QString& extension, QCheckBox* checkBox)
        {
            QString error;
#ifdef Q_OS_WIN
            const bool updated =
                updateWindowsFileAssociation(extension, checkBox->isChecked(), settings, &error);
#else
            const bool updated = false;
            error = QObject::tr("File association registration is only supported on Windows.");
#endif
            if (updated)
                settings.setValue(extension.mid(1), checkBox->isChecked());
            else
                errors.append(error);
        };

        applyAssociation(QStringLiteral(".pgn"), pgnCheck);
        applyAssociation(QStringLiteral(".pfc"), pfcCheck);
        applyAssociation(QStringLiteral(".xqf"), xqfCheck);
        applyAssociation(QStringLiteral(".che"), cheCheck);
        applyAssociation(QStringLiteral(".mxq"), mxqCheck);
        applyAssociation(QStringLiteral(".cbr"), cbrCheck);
        applyAssociation(QStringLiteral(".cbl"), cblCheck);
        settings.sync();
        if (!errors.isEmpty())
            QMessageBox::warning(&dialog, tr("File Association"), errors.join(QLatin1Char('\n')));
    }
}

void MenuFile::updateRecentFiles()
{
    QSettings settings("MyCompany", "TheInvincibleSouthernSoaringEagle");
    recentFiles = settings.value("recentFiles").toStringList();

    const qsizetype numRecentFiles = std::min(
        {recentFiles.size(), static_cast<qsizetype>(MaxRecentFiles), recentFileActions.size()});
    qDebug() << "Updating recent-file menu: stored:" << recentFiles.size()
             << "actions:" << recentFileActions.size() << "visible:" << numRecentFiles;

    for (int i = 0; i < numRecentFiles; ++i)
    {
        const QString path = recentFiles.at(i);
        QAction* action = recentFileActions.at(i);
        QString text = QString("&%1 %2").arg(i + 1).arg(QFileInfo(path).fileName());
        action->setText(text);
        action->setData(path);
        action->setVisible(true);
    }
    for (qsizetype j = numRecentFiles; j < recentFileActions.size(); ++j)
    {
        recentFileActions.at(j)->setVisible(false);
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
        openFile(action->data().toString());
}
