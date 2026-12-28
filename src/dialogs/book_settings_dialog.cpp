// BookSettingsDialog implementation: configures local and cloud opening books via QSettings.
#include "book_settings_dialog.h"
#include "../utils/LastUsedDirectory.h"
#include <QComboBox>
#include <QDebug>
#include <QFileDialog>
#include <QGridLayout>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QIcon>
#include <QLabel>
#include <QLineEdit>
#include <QMessageBox>
#include <QSettings>
#include <QToolBar>
#include <QVBoxLayout>

BookSettingsDialog::BookSettingsDialog(QWidget* parent) : QDialog(parent)
{
    setWindowFlags(Qt::Window | Qt::WindowCloseButtonHint | Qt::WindowMinMaxButtonsHint);
    setWindowTitle(tr("Book Settings ..."));
    resize(700, 600);

    setupUi();
    loadSettings();
}

QString BookSettingsDialog::getGreenGroupStyle() const
{
    return QStringLiteral(
        "QGroupBox { border: 1.5px solid #9ACD32; border-radius: 6px; "
        "margin-top: 12px; padding-top: 10px; font-weight: bold; } "
        "QGroupBox::title { subcontrol-origin: margin; subcontrol-position: top left; "
        "padding: 0 5px; left: 10px; }");
}

BookSettingsDialog::~BookSettingsDialog()
{
}

void BookSettingsDialog::setupUi()
{
    QVBoxLayout* mainLayout = new QVBoxLayout(this);
    mainLayout->setContentsMargins(14, 14, 14, 14);
    mainLayout->setSpacing(12);

    QTabWidget* tabWidget = new QTabWidget(this);
    tabWidget->setStyleSheet("QTabBar::tab { font-size: 11pt; padding: 6px 12px; }"
                             "QTabBar::tab:selected { background-color: #ed7070ff; }");

    QString greenStyle = getGreenGroupStyle();

    // ----------------------------------------------------
    // Tab 1: LocalBook
    // ----------------------------------------------------
    QWidget* localBookTab = new QWidget(tabWidget);
    QVBoxLayout* localBookLayout = new QVBoxLayout(localBookTab);
    localBookLayout->setContentsMargins(14, 14, 14, 14);
    localBookLayout->setSpacing(20);

    // GroupBox: LocalBook Manage
    QGroupBox* manageGroupBox = new QGroupBox(tr("LocalBook Manage"), localBookTab);
    manageGroupBox->setStyleSheet(greenStyle);
    QVBoxLayout* manageLayout = new QVBoxLayout(manageGroupBox);

    // Icon-only toolbar with thick separators (including a leading separator) and hover tooltips
    QToolBar* manageToolBar = new QToolBar(manageGroupBox);
    manageToolBar->setIconSize(QSize(24, 24));
    manageToolBar->setToolButtonStyle(Qt::ToolButtonIconOnly);
    manageToolBar->setStyleSheet(
        "QToolBar::separator { background-color: #a0a0a0; width: 4px; margin: 2px 4px; }");

    auto addToolbarBtn = [manageToolBar](const QString& iconPath, const QString& title) -> QAction*
    {
        QAction* act = manageToolBar->addAction(QIcon(iconPath), title);
        act->setToolTip(title);
        return act;
    };

    manageToolBar->addSeparator();
    QAction* addAct = addToolbarBtn(":/icons/engine_add.png", tr("Add"));
    manageToolBar->addSeparator();
    QAction* editAct = addToolbarBtn(":/icons/edit_engine.png", tr("Edit"));
    manageToolBar->addSeparator();
    QAction* removeAct = addToolbarBtn(":/icons/engine_delete.png", tr("Delete"));
    manageToolBar->addSeparator();
    QAction* moveUpAct = addToolbarBtn(":/icons/move_up.png", tr("Move Up"));
    manageToolBar->addSeparator();
    QAction* moveDownAct = addToolbarBtn(":/icons/move_down.png", tr("Move Down"));
    manageToolBar->addSeparator();
    QAction* newEmptyAct = addToolbarBtn(":/icons/new.png", tr("New Empty Book"));
    manageToolBar->addSeparator();
    QAction* exportObkAct = addToolbarBtn(":/icons/export.png", tr("Export to OBK Format"));
    manageToolBar->addSeparator();
    QAction* exportXqbAct = addToolbarBtn(":/icons/export_xqb.png", tr("Export to XQB Format"));
    manageToolBar->addSeparator();

    exportObkAct->setEnabled(false);
    exportXqbAct->setEnabled(false);

    connect(addAct, &QAction::triggered, this, &BookSettingsDialog::onAddBook);
    connect(editAct, &QAction::triggered, this, &BookSettingsDialog::onEditBook);
    connect(removeAct, &QAction::triggered, this, &BookSettingsDialog::onRemoveBook);
    connect(moveUpAct, &QAction::triggered, this, &BookSettingsDialog::onMoveUpBook);
    connect(moveDownAct, &QAction::triggered, this, &BookSettingsDialog::onMoveDownBook);
    connect(newEmptyAct, &QAction::triggered, this, &BookSettingsDialog::onNewEmptyBook);
    connect(exportObkAct, &QAction::triggered, this,
            [this]()
            {
                QMessageBox::information(this, tr("Export to OBK Format"),
                                         tr("Export selected book to OBK format."));
            });
    connect(exportXqbAct, &QAction::triggered, this,
            [this]()
            {
                QMessageBox::information(this, tr("Export to XQB Format"),
                                         tr("Export selected book to XQB format."));
            });

    QHBoxLayout* manageToolbarRow = new QHBoxLayout();
    // Indent only the toolbar; the table below retains the group's normal margin.
    const int groupLeftMargin = manageLayout->contentsMargins().left();
    manageToolbarRow->setContentsMargins(groupLeftMargin * 7, 0, 0, 0);
    manageToolbarRow->addWidget(manageToolBar);
    manageLayout->addLayout(manageToolbarRow);

    // Table
    bookTable = new QTableWidget(0, 3, manageGroupBox);
    bookTable->setHorizontalHeaderLabels({tr("Name"), tr("Type"), tr("FilePath")});
    bookTable->horizontalHeader()->setStretchLastSection(true);
    bookTable->setSelectionBehavior(QAbstractItemView::SelectRows);
    bookTable->setSelectionMode(QAbstractItemView::SingleSelection);
    manageLayout->addWidget(bookTable);

    // Enable export buttons only when the selected book uses a different format
    auto updateExportButtons = [this, exportObkAct, exportXqbAct]()
    {
        const int row = bookTable->currentRow();
        if (row < 0)
        {
            exportObkAct->setEnabled(false);
            exportXqbAct->setEnabled(false);
            return;
        }
        const QTableWidgetItem* pathItem = bookTable->item(row, 2);
        const QString filePath = pathItem ? pathItem->text().trimmed() : QString();
        if (filePath.isEmpty())
        {
            exportObkAct->setEnabled(false);
            exportXqbAct->setEnabled(false);
            return;
        }
        exportObkAct->setEnabled(!filePath.endsWith(".obk", Qt::CaseInsensitive));
        exportXqbAct->setEnabled(!filePath.endsWith(".xqb", Qt::CaseInsensitive));
    };
    connect(bookTable, &QTableWidget::itemSelectionChanged, this, updateExportButtons);

    localBookLayout->addWidget(manageGroupBox);

    // GroupBox: LocalBook Config
    QGroupBox* configGroupBox = new QGroupBox(tr("LocalBook Config"), localBookTab);
    configGroupBox->setStyleSheet(greenStyle);
    QHBoxLayout* configLayout = new QHBoxLayout(configGroupBox);
    configLayout->setContentsMargins(24, 10, 24, 12);
    // Separate the two orange groups horizontally inside LocalBook Config.
    configLayout->setSpacing(56);

    QString orangeStyle =
        "QGroupBox { border: 1.5px solid #FFA500; border-radius: 6px; "
        "margin-top: 12px; padding-top: 10px; font-weight: bold; } "
        "QGroupBox::title { subcontrol-origin: margin; subcontrol-position: top left; "
        "padding: 0 5px; left: 10px; }";

    // GroupBox: Selection Strategy
    QGroupBox* strategyGroupBox = new QGroupBox(tr("Selection Strategy"), configGroupBox);
    strategyGroupBox->setStyleSheet(orangeStyle);
    QVBoxLayout* strategyLayout = new QVBoxLayout(strategyGroupBox);
    strategyLayout->setContentsMargins(24, 12, 12, 12);

    highestScoreRadio = new QRadioButton(tr("Highest Score"), strategyGroupBox);
    highestWinRadio = new QRadioButton(tr("Highest Win%"), strategyGroupBox);
    highestCountRadio = new QRadioButton(tr("Highest Count"), strategyGroupBox);
    fullRandomRadio = new QRadioButton(tr("Full Random"), strategyGroupBox);
    highestScoreRadio->setChecked(true); // default

    strategyLayout->addWidget(highestScoreRadio);
    strategyLayout->addWidget(highestWinRadio);
    strategyLayout->addWidget(highestCountRadio);
    strategyLayout->addWidget(fullRandomRadio);

    strategyLayout->addSpacing(10);
    strategyLayout->addWidget(new QLabel(tr("Out Of Steps (0 Means Never)"), strategyGroupBox));

    QHBoxLayout* outOfStepsLayout = new QHBoxLayout();
    outOfStepsLayout->addWidget(new QLabel(tr("Red"), strategyGroupBox));
    outOfStepsRedSpin = new QSpinBox(strategyGroupBox);
    outOfStepsRedSpin->setMaximum(999);
    outOfStepsRedSpin->setMinimumWidth(72);
    outOfStepsLayout->addWidget(outOfStepsRedSpin);

    outOfStepsLayout->addSpacing(20);
    outOfStepsLayout->addWidget(new QLabel(tr("Black"), strategyGroupBox));
    outOfStepsBlackSpin = new QSpinBox(strategyGroupBox);
    outOfStepsBlackSpin->setMaximum(999);
    outOfStepsBlackSpin->setMinimumWidth(72);
    outOfStepsLayout->addWidget(outOfStepsBlackSpin);
    outOfStepsLayout->addStretch();

    strategyLayout->addLayout(outOfStepsLayout);
    configLayout->addWidget(strategyGroupBox);

    // GroupBox: Limitation
    QGroupBox* limitationGroupBox = new QGroupBox(tr("Limitation"), configGroupBox);
    limitationGroupBox->setStyleSheet(orangeStyle);
    QVBoxLayout* limitationLayout = new QVBoxLayout(limitationGroupBox);
    limitationLayout->setContentsMargins(24, 12, 12, 12);
    limitationLayout->setSpacing(12);

    QHBoxLayout* scoreLayout = new QHBoxLayout();
    scoreCheck = new QCheckBox(tr("Score >="), limitationGroupBox);
    scoreSpin = new QSpinBox(limitationGroupBox);
    scoreSpin->setRange(-9999, 9999);
    scoreLayout->addWidget(scoreCheck);
    scoreLayout->addWidget(scoreSpin);
    scoreLayout->addStretch();
    limitationLayout->addLayout(scoreLayout);

    QHBoxLayout* winLayout = new QHBoxLayout();
    winCheck = new QCheckBox(tr("Win% >="), limitationGroupBox);
    winSpin = new QSpinBox(limitationGroupBox);
    winSpin->setRange(0, 100);
    winLayout->addWidget(winCheck);
    winLayout->addWidget(winSpin);
    winLayout->addWidget(new QLabel("%", limitationGroupBox));
    winLayout->addStretch();
    limitationLayout->addLayout(winLayout);

    QHBoxLayout* countLayout = new QHBoxLayout();
    countCheck = new QCheckBox(tr("Count >="), limitationGroupBox);
    countSpin = new QSpinBox(limitationGroupBox);
    countSpin->setMaximum(999999);
    countLayout->addWidget(countCheck);
    countLayout->addWidget(countSpin);
    countLayout->addStretch();
    limitationLayout->addLayout(countLayout);

    scoreOrWinCheck = new QCheckBox(tr("Score Or Win% Just Need One"), limitationGroupBox);
    limitationLayout->addWidget(scoreOrWinCheck);

    configLayout->addWidget(limitationGroupBox);

    localBookLayout->addWidget(configGroupBox);
    tabWidget->addTab(localBookTab, tr("LocalBook"));

    // ----------------------------------------------------
    // Tab 2: CloudBook
    // ----------------------------------------------------
    QWidget* cloudBookTab = new QWidget(tabWidget);
    QVBoxLayout* cloudLayout = new QVBoxLayout(cloudBookTab);
    cloudLayout->setContentsMargins(14, 14, 14, 14);
    cloudLayout->setSpacing(20);

    // Top checkboxes row
    QHBoxLayout* cloudTopRow = new QHBoxLayout();
    getCloudMovesCheck = new QCheckBox(tr("Get Cloud Moves"), cloudBookTab);
    getCloudMovesCheck->setChecked(true);
    autoTakeCheck = new QCheckBox(tr("Auto Take"), cloudBookTab);
    cloudTopRow->addWidget(getCloudMovesCheck);
    cloudTopRow->addSpacing(30);
    cloudTopRow->addWidget(autoTakeCheck);
    cloudTopRow->addStretch();
    cloudLayout->addLayout(cloudTopRow);

    // GroupBox: CloudBook Config
    QGroupBox* cloudConfigGroup = new QGroupBox(tr("CloudBook Config"), cloudBookTab);
    cloudConfigGroup->setStyleSheet(greenStyle);
    QVBoxLayout* cloudConfigLayout = new QVBoxLayout(cloudConfigGroup);
    cloudConfigLayout->setContentsMargins(24, 10, 24, 12);
    cloudConfigLayout->setSpacing(15);

    // Cloud URL
    QHBoxLayout* urlLayout = new QHBoxLayout();
    urlLayout->addWidget(new QLabel(tr("Cloud URL"), cloudConfigGroup));
    cloudUrlCombo = new QComboBox(cloudConfigGroup);
    cloudUrlCombo->setEditable(true);
    cloudUrlCombo->addItem("http://api.chessdb.cn:81/chessdb.php");
    cloudUrlCombo->setMinimumWidth(350);
    urlLayout->addWidget(cloudUrlCombo);
    urlLayout->addStretch();
    cloudConfigLayout->addLayout(urlLayout);

    // Timeout
    QHBoxLayout* timeoutLayout = new QHBoxLayout();
    timeoutLayout->addWidget(new QLabel(tr("Timeout"), cloudConfigGroup));
    timeoutSpin = new QSpinBox(cloudConfigGroup);
    timeoutSpin->setRange(100, 60000);
    timeoutSpin->setValue(2000);
    timeoutSpin->setSuffix(" ms");
    timeoutLayout->addWidget(timeoutSpin);
    timeoutLayout->addStretch();
    cloudConfigLayout->addLayout(timeoutLayout);

    // Checkbox row: Use EndGame Only / Auto Learn / Out Of Steps Same As LocalB
    QHBoxLayout* cloudCheckRow = new QHBoxLayout();
    useEndgameOnlyCheck = new QCheckBox(tr("Use EndGame Only"), cloudConfigGroup);
    autoLearnCheck = new QCheckBox(tr("Auto Learn"), cloudConfigGroup);
    autoLearnCheck->setChecked(true);
    outOfStepsSameAsLocalCheck =
        new QCheckBox(tr("Same step limit as LocalBook"), cloudConfigGroup);
    cloudCheckRow->addWidget(useEndgameOnlyCheck);
    cloudCheckRow->addSpacing(15);
    cloudCheckRow->addWidget(autoLearnCheck);
    cloudCheckRow->addSpacing(15);
    cloudCheckRow->addWidget(outOfStepsSameAsLocalCheck);
    cloudCheckRow->addStretch();
    cloudConfigLayout->addLayout(cloudCheckRow);
    cloudConfigLayout->addSpacing(15);

    // Selection Strategy + EndGame Type side by side
    QHBoxLayout* stratEndgameRow = new QHBoxLayout();
    stratEndgameRow->setSpacing(56);

    QGroupBox* cloudStratGroup = new QGroupBox(tr("Selection Strategy"), cloudConfigGroup);
    cloudStratGroup->setStyleSheet(orangeStyle);
    cloudStratGroup->setSizePolicy(QSizePolicy::Maximum, QSizePolicy::Preferred);
    QHBoxLayout* cloudStratLayout = new QHBoxLayout(cloudStratGroup);
    bestRadio = new QRadioButton(tr("Best"), cloudStratGroup);
    bestRadio->setChecked(true);
    randomRadio = new QRadioButton(tr("Random"), cloudStratGroup);
    cloudStratLayout->addWidget(bestRadio);
    cloudStratLayout->addSpacing(20);
    cloudStratLayout->addWidget(randomRadio);
    stratEndgameRow->addWidget(cloudStratGroup);

    QGroupBox* endgameTypeGroup = new QGroupBox(tr("EndGame Type"), cloudConfigGroup);
    endgameTypeGroup->setStyleSheet(orangeStyle);
    QHBoxLayout* endgameTypeLayout = new QHBoxLayout(endgameTypeGroup);
    dtcRadio = new QRadioButton(tr("DTC (Depth to Conversion)"), endgameTypeGroup);
    dtcRadio->setChecked(true);
    dtmRadio = new QRadioButton(tr("DTM (Depth to Mate)"), endgameTypeGroup);
    endgameTypeLayout->addWidget(dtmRadio);
    endgameTypeLayout->addSpacing(20);
    endgameTypeLayout->addWidget(dtcRadio);
    endgameTypeLayout->addStretch();
    stratEndgameRow->addWidget(endgameTypeGroup, 1);

    cloudConfigLayout->addLayout(stratEndgameRow);
    cloudConfigLayout->addSpacing(15);

    // Order group (compact width)
    QHBoxLayout* orderRow = new QHBoxLayout();
    QGroupBox* orderGroup = new QGroupBox(tr("Order"), cloudConfigGroup);
    orderGroup->setStyleSheet(orangeStyle);
    QHBoxLayout* orderLayout = new QHBoxLayout(orderGroup);
    orderLayout->setContentsMargins(14, 8, 18, 8);
    localBookFirstRadio = new QRadioButton(tr("LocalBook First"), orderGroup);
    localBookFirstRadio->setChecked(true);
    cloudBookFirstRadio = new QRadioButton(tr("CloudBook First"), orderGroup);
    orderLayout->addWidget(localBookFirstRadio);
    orderLayout->addSpacing(40);
    orderLayout->addWidget(cloudBookFirstRadio);
    orderRow->addWidget(orderGroup);
    orderRow->addStretch();
    cloudConfigLayout->addLayout(orderRow);
    cloudConfigLayout->addSpacing(10);

    takeCloudMoveForcefullyCheck =
        new QCheckBox(tr("Take Cloud Move Forcefully"), cloudConfigGroup);
    cloudConfigLayout->addWidget(takeCloudMoveForcefullyCheck);

    cloudLayout->addWidget(cloudConfigGroup);

    // Credits label
    QLabel* creditsLabel =
        new QLabel(tr("Thank to Nooby who provides the CloudBook (www.chessdb.cn)"), cloudBookTab);
    creditsLabel->setStyleSheet("color: #999999; font-style: italic;");
    creditsLabel->setAlignment(Qt::AlignCenter);
    cloudLayout->addStretch();
    cloudLayout->addWidget(creditsLabel);

    tabWidget->addTab(cloudBookTab, tr("CloudBook"));

    mainLayout->addWidget(tabWidget);

    // Bottom Buttons
    QHBoxLayout* buttonLayout = new QHBoxLayout();
    buttonLayout->addStretch();

    QPushButton* okBtn = new QPushButton(tr("OK"), this);
    okBtn->setFixedWidth(80);
    okBtn->setMinimumHeight(32);
    QPushButton* cancelBtn = new QPushButton(tr("Cancel"), this);
    cancelBtn->setFixedWidth(80);
    cancelBtn->setMinimumHeight(32);
    const QString actionButtonStyle =
        QStringLiteral("QPushButton { border: 2px solid #2196f3; padding: 0px; }");
    okBtn->setStyleSheet(actionButtonStyle);
    cancelBtn->setStyleSheet(actionButtonStyle);

    buttonLayout->addWidget(okBtn);
    buttonLayout->addSpacing(48);
    buttonLayout->addWidget(cancelBtn);
    buttonLayout->addStretch();

    mainLayout->addLayout(buttonLayout);

    connect(okBtn, &QPushButton::clicked, this, &BookSettingsDialog::onSaveAndClose);
    connect(cancelBtn, &QPushButton::clicked, this, &BookSettingsDialog::reject);
}

void BookSettingsDialog::loadSettings()
{
    QSettings settings("XiangqiApp", "BookSettings");

    // Load Strategy
    QString strategy = settings.value("SelectionStrategy", "HighestScore").toString();
    if (strategy == "HighestWin")
        highestWinRadio->setChecked(true);
    else if (strategy == "HighestCount")
        highestCountRadio->setChecked(true);
    else if (strategy == "FullRandom")
        fullRandomRadio->setChecked(true);
    else
        highestScoreRadio->setChecked(true);

    outOfStepsRedSpin->setValue(settings.value("OutOfStepsRed", 0).toInt());
    outOfStepsBlackSpin->setValue(settings.value("OutOfStepsBlack", 0).toInt());

    // Load Limitation
    scoreCheck->setChecked(settings.value("ScoreLimitEnabled", true).toBool());
    scoreSpin->setValue(settings.value("ScoreLimit", 0).toInt());

    winCheck->setChecked(settings.value("WinLimitEnabled", false).toBool());
    winSpin->setValue(settings.value("WinLimit", 10).toInt());

    countCheck->setChecked(settings.value("CountLimitEnabled", false).toBool());
    countSpin->setValue(settings.value("CountLimit", 0).toInt());

    scoreOrWinCheck->setChecked(settings.value("ScoreOrWinNeedOne", false).toBool());

    // Load Books
    // Restore each saved book entry into a table row.
    int bookCount = settings.beginReadArray("LocalBooks");
    for (int i = 0; i < bookCount; ++i)
    {
        settings.setArrayIndex(i);
        QString name = settings.value("Name").toString();
        bool enabled = settings.value("Enabled", true).toBool();
        QString type = settings.value("Type", "Normal").toString();
        QString path = settings.value("FilePath").toString();

        int row = bookTable->rowCount();
        bookTable->insertRow(row);

        QTableWidgetItem* nameItem = new QTableWidgetItem(name);
        nameItem->setFlags(nameItem->flags() | Qt::ItemIsUserCheckable);
        nameItem->setCheckState(enabled ? Qt::Checked : Qt::Unchecked);
        bookTable->setItem(row, 0, nameItem);

        bookTable->setItem(row, 1, new QTableWidgetItem(type));
        bookTable->setItem(row, 2, new QTableWidgetItem(path));
    }
    settings.endArray();

    // Load CloudBook settings
    getCloudMovesCheck->setChecked(settings.value("CloudGetMoves", true).toBool());
    autoTakeCheck->setChecked(settings.value("CloudAutoTake", false).toBool());
    cloudUrlCombo->setCurrentText(
        settings.value("CloudUrl", "http://api.chessdb.cn:81/chessdb.php").toString());
    timeoutSpin->setValue(settings.value("CloudTimeout", 2000).toInt());
    useEndgameOnlyCheck->setChecked(settings.value("CloudUseEndgameOnly", false).toBool());
    autoLearnCheck->setChecked(settings.value("CloudAutoLearn", true).toBool());
    outOfStepsSameAsLocalCheck->setChecked(
        settings.value("CloudOutOfStepsSameAsLocal", false).toBool());
    bestRadio->setChecked(settings.value("CloudStrategyBest", true).toBool());
    randomRadio->setChecked(!settings.value("CloudStrategyBest", true).toBool());
    dtcRadio->setChecked(settings.value("CloudEndgameDTC", true).toBool());
    dtmRadio->setChecked(!settings.value("CloudEndgameDTC", true).toBool());
    localBookFirstRadio->setChecked(settings.value("CloudLocalBookFirst", true).toBool());
    cloudBookFirstRadio->setChecked(!settings.value("CloudLocalBookFirst", true).toBool());
    takeCloudMoveForcefullyCheck->setChecked(
        settings.value("CloudTakeMoveForcefully", false).toBool());
}

// Persists LocalBook & CloudBook settings under QSettings("XiangqiApp", "BookSettings").
void BookSettingsDialog::saveSettings()
{
    QSettings settings("XiangqiApp", "BookSettings");

    // Save Strategy
    QString strategy = "HighestScore";
    if (highestWinRadio->isChecked())
        strategy = "HighestWin";
    else if (highestCountRadio->isChecked())
        strategy = "HighestCount";
    else if (fullRandomRadio->isChecked())
        strategy = "FullRandom";
    settings.setValue("SelectionStrategy", strategy);

    settings.setValue("OutOfStepsRed", outOfStepsRedSpin->value());
    settings.setValue("OutOfStepsBlack", outOfStepsBlackSpin->value());

    // Save Limitation
    settings.setValue("ScoreLimitEnabled", scoreCheck->isChecked());
    settings.setValue("ScoreLimit", scoreSpin->value());

    settings.setValue("WinLimitEnabled", winCheck->isChecked());
    settings.setValue("WinLimit", winSpin->value());

    settings.setValue("CountLimitEnabled", countCheck->isChecked());
    settings.setValue("CountLimit", countSpin->value());

    settings.setValue("ScoreOrWinNeedOne", scoreOrWinCheck->isChecked());

    // Save Books
    settings.beginWriteArray("LocalBooks");
    for (int i = 0; i < bookTable->rowCount(); ++i)
    {
        settings.setArrayIndex(i);
        QTableWidgetItem* nameItem = bookTable->item(i, 0);
        settings.setValue("Name", nameItem->text());
        settings.setValue("Enabled", nameItem->checkState() == Qt::Checked);
        settings.setValue("Type", bookTable->item(i, 1)->text());
        settings.setValue("FilePath", bookTable->item(i, 2)->text());
    }
    settings.endArray();

    // Save CloudBook settings
    settings.setValue("CloudGetMoves", getCloudMovesCheck->isChecked());
    settings.setValue("CloudAutoTake", autoTakeCheck->isChecked());
    settings.setValue("CloudUrl", cloudUrlCombo->currentText());
    settings.setValue("CloudTimeout", timeoutSpin->value());
    settings.setValue("CloudUseEndgameOnly", useEndgameOnlyCheck->isChecked());
    settings.setValue("CloudAutoLearn", autoLearnCheck->isChecked());
    settings.setValue("CloudOutOfStepsSameAsLocal", outOfStepsSameAsLocalCheck->isChecked());
    settings.setValue("CloudStrategyBest", bestRadio->isChecked());
    settings.setValue("CloudEndgameDTC", dtcRadio->isChecked());
    settings.setValue("CloudLocalBookFirst", localBookFirstRadio->isChecked());
    settings.setValue("CloudTakeMoveForcefully", takeCloudMoveForcefullyCheck->isChecked());
}

void BookSettingsDialog::onNewEmptyBook()
{
    const QString filePath = QFileDialog::getSaveFileName(
        this, tr("Select save location"), "", tr("Book File (*.xqb);;BHBook File (*.obk)"));
    if (filePath.isEmpty())
        return;

    QFile file(filePath);
    if (!file.exists())
    {
        if (!file.open(QIODevice::WriteOnly))
        {
            QMessageBox::warning(this, tr("Create Book Failed"), file.errorString());
            return;
        }
        file.close();
    }

    const int row = bookTable->rowCount();
    bookTable->insertRow(row);
    QTableWidgetItem* nameItem = new QTableWidgetItem(QFileInfo(filePath).completeBaseName());
    nameItem->setFlags(nameItem->flags() | Qt::ItemIsUserCheckable);
    nameItem->setCheckState(Qt::Checked);
    bookTable->setItem(row, 0, nameItem);
    bookTable->setItem(row, 1, new QTableWidgetItem(tr("Normal")));
    bookTable->setItem(row, 2, new QTableWidgetItem(QDir::toNativeSeparators(filePath)));
    bookTable->selectRow(row);
}

void BookSettingsDialog::onAddBook()
{
    QString filePath = QFileDialog::getOpenFileName(this, tr("Select Book File"),
                                                    LastUsedDirectory::get(QStringLiteral("book")),
                                                    tr("Book Files (*.obk *.bin);;All Files (*)"));
    if (filePath.isEmpty())
        return;
    LastUsedDirectory::rememberFile(QStringLiteral("book"), filePath);

    QFileInfo fileInfo(filePath);
    int row = bookTable->rowCount();
    bookTable->insertRow(row);

    QTableWidgetItem* nameItem = new QTableWidgetItem(fileInfo.fileName());
    nameItem->setFlags(nameItem->flags() | Qt::ItemIsUserCheckable);
    nameItem->setCheckState(Qt::Checked);

    bookTable->setItem(row, 0, nameItem);
    bookTable->setItem(row, 1, new QTableWidgetItem("Normal"));
    bookTable->setItem(row, 2, new QTableWidgetItem(filePath));
}

void BookSettingsDialog::onEditBook()
{
    int row = bookTable->currentRow();
    if (row >= 0)
    {
        QTableWidgetItem* item = bookTable->item(row, 2); // Edit file path
        if (item)
        {
            QString filePath = QFileDialog::getOpenFileName(
                this, tr("Edit Book File"), LastUsedDirectory::get(QStringLiteral("book")),
                tr("Book Files (*.obk *.bin);;All Files (*)"));
            if (!filePath.isEmpty())
            {
                LastUsedDirectory::rememberFile(QStringLiteral("book"), filePath);
                item->setText(filePath);
                QFileInfo fileInfo(filePath);
                bookTable->item(row, 0)->setText(fileInfo.fileName());
            }
        }
    }
}

void BookSettingsDialog::onRemoveBook()
{
    int row = bookTable->currentRow();
    if (row >= 0)
    {
        bookTable->removeRow(row);
    }
}

void BookSettingsDialog::onMoveUpBook()
{
    int row = bookTable->currentRow();
    if (row > 0)
    {
        // Swap rows logic
        for (int col = 0; col < bookTable->columnCount(); ++col)
        {
            QTableWidgetItem* item1 = bookTable->takeItem(row, col);
            QTableWidgetItem* item2 = bookTable->takeItem(row - 1, col);
            bookTable->setItem(row - 1, col, item1);
            bookTable->setItem(row, col, item2);
        }
        bookTable->selectRow(row - 1);
    }
}

void BookSettingsDialog::onMoveDownBook()
{
    int row = bookTable->currentRow();
    if (row >= 0 && row < bookTable->rowCount() - 1)
    {
        for (int col = 0; col < bookTable->columnCount(); ++col)
        {
            QTableWidgetItem* item1 = bookTable->takeItem(row, col);
            QTableWidgetItem* item2 = bookTable->takeItem(row + 1, col);
            bookTable->setItem(row + 1, col, item1);
            bookTable->setItem(row, col, item2);
        }
        bookTable->selectRow(row + 1);
    }
}

void BookSettingsDialog::onSaveAndClose()
{
    saveSettings();
    accept();
}
