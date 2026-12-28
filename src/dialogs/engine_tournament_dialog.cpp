// EngineTournamentDialog implementation: configures engine-vs-engine tournaments.
#include "engine_tournament_dialog.h"
#include "book_settings_dialog.h"

#include <QDesktopServices>
#include <QDir>
#include <QFileDialog>
#include <QGroupBox>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QLabel>
#include <QMessageBox>
#include <QSettings>
#include <QSplitter>
#include <QUrl>
#include <QVBoxLayout>

EngineTournamentDialog::EngineTournamentDialog(QWidget* parent) : QDialog(parent)
{
    setWindowTitle(tr("Engine Tournament"));
    setWindowIcon(QIcon(":/icons/tournament.png"));
    setWindowFlags(Qt::Window | Qt::WindowCloseButtonHint | Qt::WindowMinMaxButtonsHint);

    setupUI();
    loadAvailableEngines();
}

void EngineTournamentDialog::setupUI()
{
    QVBoxLayout* mainLayout = new QVBoxLayout(this);
    mainLayout->setSizeConstraint(QLayout::SetMinimumSize);
    mainLayout->setContentsMargins(16, 16, 16, 16);
    mainLayout->setSpacing(14);

    // 1. Dest Path row
    QHBoxLayout* destRow = new QHBoxLayout();
    destRow->setSpacing(10);
    destRow->addWidget(new QLabel(tr("Dest Path"), this));
    destPathEdit = new QLineEdit(QStringLiteral("tournament\\1\\"), this);
    destRow->addWidget(destPathEdit, 1);
    QPushButton* selectDestBtn = new QPushButton(tr("Select ..."), this);
    selectDestBtn->setMinimumWidth(90);
    QPushButton* openFolderBtn = new QPushButton(tr("Open Folder"), this);
    openFolderBtn->setMinimumWidth(100);
    destRow->addWidget(selectDestBtn);
    destRow->addWidget(openFolderBtn);
    mainLayout->addLayout(destRow);

    // 2. Resizable engine selection area (Active Engines | buttons | All Engines)
    QSplitter* tablesSplitter = new QSplitter(Qt::Horizontal, this);
    tablesSplitter->setChildrenCollapsible(false);

    QWidget* leftPane = new QWidget(tablesSplitter);
    QHBoxLayout* leftPaneLayout = new QHBoxLayout(leftPane);
    leftPaneLayout->setContentsMargins(0, 0, 0, 0);
    leftPaneLayout->setSpacing(8);

    activeEnginesTable = new QTableWidget(0, 6, leftPane);
    activeEnginesTable->setHorizontalHeaderLabels({tr("Active Engines"), tr("Thinking Mode"),
                                                   tr("Threads"), tr("Hash"), tr("Ponder"),
                                                   tr("OpenBook")});
    activeEnginesTable->setSelectionBehavior(QAbstractItemView::SelectRows);
    activeEnginesTable->setSelectionMode(QAbstractItemView::SingleSelection);
    activeEnginesTable->setEditTriggers(QAbstractItemView::NoEditTriggers);
    activeEnginesTable->verticalHeader()->setVisible(false);
    activeEnginesTable->horizontalHeader()->setStretchLastSection(true);
    activeEnginesTable->setMinimumSize(420, 200);
    leftPaneLayout->addWidget(activeEnginesTable, 1);

    // Middle control buttons reusing icons from Engine Settings
    QVBoxLayout* midBtns = new QVBoxLayout();
    midBtns->setSpacing(8);
    QPushButton* addBtn = new QPushButton(QIcon(":/icons/engine_add.png"), QString(), leftPane);
    addBtn->setToolTip(tr("Add engine to tournament"));
    QPushButton* removeBtn =
        new QPushButton(QIcon(":/icons/engine_delete.png"), QString(), leftPane);
    removeBtn->setToolTip(tr("Remove engine from tournament"));
    QPushButton* upBtn = new QPushButton(QIcon(":/icons/move_up.png"), QString(), leftPane);
    upBtn->setToolTip(tr("Move Up"));
    QPushButton* downBtn = new QPushButton(QIcon(":/icons/move_down.png"), QString(), leftPane);
    downBtn->setToolTip(tr("Move Down"));
    for (QPushButton* b : {addBtn, removeBtn, upBtn, downBtn})
    {
        b->setFixedSize(34, 32);
        b->setIconSize(QSize(20, 20));
    }
    midBtns->addWidget(addBtn);
    midBtns->addWidget(removeBtn);
    midBtns->addStretch();
    midBtns->addWidget(upBtn);
    midBtns->addWidget(downBtn);
    leftPaneLayout->addLayout(midBtns);

    allEnginesTable = new QTableWidget(0, 1, tablesSplitter);
    allEnginesTable->setHorizontalHeaderLabels({tr("All Engines")});
    allEnginesTable->setSelectionBehavior(QAbstractItemView::SelectRows);
    allEnginesTable->setSelectionMode(QAbstractItemView::SingleSelection);
    allEnginesTable->setEditTriggers(QAbstractItemView::NoEditTriggers);
    allEnginesTable->verticalHeader()->setVisible(false);
    allEnginesTable->horizontalHeader()->setStretchLastSection(true);
    allEnginesTable->setMinimumSize(180, 200);

    tablesSplitter->addWidget(leftPane);
    tablesSplitter->addWidget(allEnginesTable);
    tablesSplitter->setStretchFactor(0, 3);
    tablesSplitter->setStretchFactor(1, 1);

    // Vertical splitter lets the user resize both width and height of the engine tables area.
    QSplitter* verticalSplitter = new QSplitter(Qt::Vertical, this);
    verticalSplitter->setChildrenCollapsible(false);
    verticalSplitter->setHandleWidth(12);
    verticalSplitter->addWidget(tablesSplitter);

    QWidget* configContainer = new QWidget(verticalSplitter);
    QVBoxLayout* configContainerLayout = new QVBoxLayout(configContainer);
    configContainerLayout->setContentsMargins(0, 8, 0, 0);
    configContainerLayout->setSpacing(24);

    // 3. Global Thinking Config (green-bordered group box)
    QGroupBox* thinkingGroup = new QGroupBox(tr("Global Thinking Config"), configContainer);
    thinkingGroup->setStyleSheet(
        "QGroupBox { border: 1.5px solid #9ACD32; border-radius: 6px; "
        "margin-top: 12px; padding: 12px; font-weight: bold; } "
        "QGroupBox::title { subcontrol-origin: margin; subcontrol-position: top left; "
        "padding: 0 5px; left: 10px; }");

    QHBoxLayout* thinkingOuter = new QHBoxLayout(thinkingGroup);
    thinkingOuter->setSpacing(20);

    // Left block: mode radios + time/depth/nodes/match time
    QVBoxLayout* leftThinking = new QVBoxLayout();
    leftThinking->setSpacing(10);

    QHBoxLayout* modeRow = new QHBoxLayout();
    modeRow->setSpacing(16);
    timeDepthRadio = new QRadioButton(tr("Time/Depth Per Move"), thinkingGroup);
    nodesRadio = new QRadioButton(tr("Nodes Per Move"), thinkingGroup);
    matchTimeRadio = new QRadioButton(tr("Match Time"), thinkingGroup);
    matchTimeRadio->setChecked(true);
    modeRow->addWidget(timeDepthRadio);
    modeRow->addWidget(nodesRadio);
    modeRow->addWidget(matchTimeRadio);
    modeRow->addStretch();
    leftThinking->addLayout(modeRow);

    QHBoxLayout* paramsRow = new QHBoxLayout();
    paramsRow->setSpacing(14);

    // Time / Depth column
    QVBoxLayout* tdCol = new QVBoxLayout();
    QHBoxLayout* tRow = new QHBoxLayout();
    timeCheck = new QCheckBox(tr("Time"), thinkingGroup);
    timeCombo = new QComboBox(thinkingGroup);
    timeCombo->setEditable(true);
    timeCombo->addItems({"1", "3", "5", "10", "30"});
    timeCombo->setCurrentText("3");
    timeCombo->setFixedWidth(56);
    tRow->addWidget(timeCheck);
    tRow->addWidget(timeCombo);
    tRow->addWidget(new QLabel(tr("S"), thinkingGroup));
    tdCol->addLayout(tRow);

    QHBoxLayout* dRow = new QHBoxLayout();
    depthCheck = new QCheckBox(tr("Depth"), thinkingGroup);
    depthCombo = new QComboBox(thinkingGroup);
    depthCombo->setEditable(true);
    depthCombo->addItems({"10", "15", "20", "25", "30"});
    depthCombo->setCurrentText("20");
    depthCombo->setFixedWidth(56);
    dRow->addWidget(depthCheck);
    dRow->addWidget(depthCombo);
    dRow->addWidget(new QLabel(tr("L"), thinkingGroup));
    tdCol->addLayout(dRow);
    paramsRow->addLayout(tdCol);

    // Nodes input
    nodesEdit = new QLineEdit("123456789", thinkingGroup);
    nodesEdit->setFixedWidth(100);
    paramsRow->addWidget(nodesEdit, 0, Qt::AlignVCenter);

    // Match Time grid
    QGridLayout* matchGrid = new QGridLayout();
    matchGrid->setHorizontalSpacing(8);
    matchGrid->setVerticalSpacing(6);
    allTimeEdit = new QLineEdit("1", thinkingGroup);
    allTimeEdit->setFixedWidth(44);
    byoTimeEdit = new QLineEdit("0", thinkingGroup);
    byoTimeEdit->setFixedWidth(44);
    stepTimeEdit = new QLineEdit("0", thinkingGroup);
    stepTimeEdit->setFixedWidth(44);
    incTimeEdit = new QLineEdit("3", thinkingGroup);
    incTimeEdit->setFixedWidth(44);
    matchGrid->addWidget(new QLabel(tr("All"), thinkingGroup), 0, 0);
    matchGrid->addWidget(allTimeEdit, 0, 1);
    matchGrid->addWidget(new QLabel(tr("M"), thinkingGroup), 0, 2);
    matchGrid->addWidget(new QLabel(tr("Step"), thinkingGroup), 0, 3);
    matchGrid->addWidget(stepTimeEdit, 0, 4);
    matchGrid->addWidget(new QLabel(tr("S"), thinkingGroup), 0, 5);
    matchGrid->addWidget(new QLabel(tr("Byo"), thinkingGroup), 1, 0);
    matchGrid->addWidget(byoTimeEdit, 1, 1);
    matchGrid->addWidget(new QLabel(tr("S"), thinkingGroup), 1, 2);
    matchGrid->addWidget(new QLabel(tr("Inc"), thinkingGroup), 1, 3);
    matchGrid->addWidget(incTimeEdit, 1, 4);
    matchGrid->addWidget(new QLabel(tr("S"), thinkingGroup), 1, 5);
    paramsRow->addLayout(matchGrid);

    leftThinking->addLayout(paramsRow);
    thinkingOuter->addLayout(leftThinking, 1);

    // Right block: Threads, Ponder, Hash, OpenBook
    QGridLayout* rightThinking = new QGridLayout();
    rightThinking->setHorizontalSpacing(10);
    rightThinking->setVerticalSpacing(8);

    threadsSpin = new QSpinBox(thinkingGroup);
    threadsSpin->setRange(1, 256);
    threadsSpin->setValue(1);
    threadsSpin->setFixedWidth(60);
    ponderCheck = new QCheckBox(tr("Ponder Think"), thinkingGroup);

    hashCombo = new QComboBox(thinkingGroup);
    hashCombo->setEditable(true);
    hashCombo->addItems({"64", "128", "256", "512", "1024", "2048"});
    hashCombo->setCurrentText("128");
    hashCombo->setFixedWidth(70);

    openBookCheck = new QCheckBox(tr("OpenBook"), thinkingGroup);
    QPushButton* bookConfigBtn = new QPushButton(tr("Config..."), thinkingGroup);
    bookConfigBtn->setEnabled(false);

    connect(openBookCheck, &QCheckBox::toggled, this,
            [this, bookConfigBtn](bool checked)
            {
                bookConfigBtn->setEnabled(checked);
                if (checked)
                {
                    QMessageBox::information(
                        this, tr("OpenBook"),
                        tr("Click 'Config...' to configure the opening book settings."));
                }
            });
    connect(bookConfigBtn, &QPushButton::clicked, this,
            [this]()
            {
                BookSettingsDialog dialog(this);
                dialog.exec();
            });

    rightThinking->addWidget(new QLabel(tr("Threads"), thinkingGroup), 0, 0);
    rightThinking->addWidget(threadsSpin, 0, 1);
    rightThinking->addWidget(ponderCheck, 0, 2);
    rightThinking->addWidget(new QLabel(tr("Hash"), thinkingGroup), 1, 0);
    rightThinking->addWidget(hashCombo, 1, 1);
    rightThinking->addWidget(new QLabel(tr("MB"), thinkingGroup), 1, 2);
    rightThinking->addWidget(openBookCheck, 2, 0, 1, 2);
    rightThinking->addWidget(bookConfigBtn, 2, 2);

    thinkingOuter->addLayout(rightThinking);
    configContainerLayout->addWidget(thinkingGroup);

    // 4. FEN / FEN File row
    QHBoxLayout* fenRow = new QHBoxLayout();
    fenRow->setSpacing(10);
    fenFileCheck = new QCheckBox(tr("FEN/FEN File"), this);
    fenFileEdit = new QLineEdit(QStringLiteral("tournament\\fen.txt"), this);
    fenSelectBtn = new QPushButton(tr("Select ..."), this);
    fenSelectBtn->setEnabled(false);
    chooseRandomCheck = new QCheckBox(tr("Choose Random"), this);
    chooseRandomCheck->setChecked(true);
    chooseRandomCheck->setEnabled(false);
    fenRow->addWidget(fenFileCheck);
    fenRow->addWidget(fenFileEdit, 1);
    fenRow->addWidget(fenSelectBtn);
    fenRow->addWidget(new QLabel(tr("(0 positions)"), this));
    fenRow->addWidget(chooseRandomCheck);
    configContainerLayout->addLayout(fenRow);

    // 5. Arrange Mode / Loops / Multi Run row
    QHBoxLayout* arrangeRow = new QHBoxLayout();
    arrangeRow->setSpacing(12);
    arrangeRow->addWidget(new QLabel(tr("Arrange Mode"), this));
    arrangeModeCombo = new QComboBox(this);
    arrangeModeCombo->addItems({tr("Round Robin"), tr("1 vs others")});
    arrangeModeCombo->setSizeAdjustPolicy(QComboBox::AdjustToContents);
    arrangeModeCombo->setMinimumWidth(130);
    arrangeRow->addWidget(arrangeModeCombo);
    arrangeRow->addSpacing(8);
    arrangeRow->addWidget(new QLabel(tr("Loops"), this));
    loopsSpin = new QSpinBox(this);
    loopsSpin->setRange(1, 999);
    loopsSpin->setValue(1);
    loopsSpin->setFixedWidth(56);
    arrangeRow->addWidget(loopsSpin);
    arrangeRow->addSpacing(8);
    arrangeRow->addWidget(new QLabel(tr("Multi Run"), this));
    multiRunSpin = new QSpinBox(this);
    multiRunSpin->setRange(1, 64);
    multiRunSpin->setValue(1);
    multiRunSpin->setFixedWidth(56);
    arrangeRow->addWidget(multiRunSpin);
    arrangeRow->addWidget(new QLabel(tr("(Business engine may have limitation)"), this));
    arrangeRow->addStretch();
    configContainerLayout->addLayout(arrangeRow);

    // 6. Rule / Exchange Red Black / Timeout row
    QHBoxLayout* ruleRow = new QHBoxLayout();
    ruleRow->setSpacing(12);
    ruleRow->addWidget(new QLabel(tr("Rule"), this));
    ruleCombo = new QComboBox(this);
    ruleCombo->addItems({tr("None(60)"), tr("None(120)"), tr("Asian rules")});
    ruleCombo->setCurrentText(tr("Asian rules"));
    ruleCombo->setSizeAdjustPolicy(QComboBox::AdjustToContents);
    ruleCombo->setMinimumWidth(120);
    ruleRow->addWidget(ruleCombo);
    ruleRow->addSpacing(8);
    exchangeSidesCheck = new QCheckBox(tr("Exchange Red Black"), this);
    exchangeSidesCheck->setChecked(true);
    ruleRow->addWidget(exchangeSidesCheck);
    ruleRow->addSpacing(8);
    ruleRow->addWidget(new QLabel(tr("Timeout"), this));
    timeoutSpin = new QSpinBox(this);
    timeoutSpin->setRange(50, 60000);
    timeoutSpin->setValue(200);
    timeoutSpin->setFixedWidth(70);
    ruleRow->addWidget(timeoutSpin);
    ruleRow->addWidget(new QLabel(tr("ms"), this));
    ruleRow->addStretch();
    configContainerLayout->addLayout(ruleRow);

    // 7. Auto Draw / Auto Win row
    QHBoxLayout* autoRow = new QHBoxLayout();
    autoRow->setSpacing(8);
    autoDrawCheck = new QCheckBox(tr("Auto Draw: Keep"), this);
    autoDrawMovesSpin = new QSpinBox(this);
    autoDrawMovesSpin->setRange(1, 999);
    autoDrawMovesSpin->setValue(40);
    autoDrawMovesSpin->setFixedWidth(54);
    autoDrawScoreSpin = new QSpinBox(this);
    autoDrawScoreSpin->setRange(0, 9999);
    autoDrawScoreSpin->setValue(20);
    autoDrawScoreSpin->setFixedWidth(60);

    autoWinCheck = new QCheckBox(tr("Auto Win: Keep"), this);
    autoWinMovesSpin = new QSpinBox(this);
    autoWinMovesSpin->setRange(1, 999);
    autoWinMovesSpin->setValue(5);
    autoWinMovesSpin->setFixedWidth(54);
    autoWinScoreSpin = new QSpinBox(this);
    autoWinScoreSpin->setRange(0, 9999);
    autoWinScoreSpin->setValue(1500);
    autoWinScoreSpin->setFixedWidth(66);

    autoRow->addWidget(autoDrawCheck);
    autoRow->addWidget(autoDrawMovesSpin);
    autoRow->addWidget(new QLabel(tr("Abs Of Score ≤"), this));
    autoRow->addWidget(autoDrawScoreSpin);
    autoRow->addSpacing(18);
    autoRow->addWidget(autoWinCheck);
    autoRow->addWidget(autoWinMovesSpin);
    autoRow->addWidget(new QLabel(tr("Abs Of Score ≥"), this));
    autoRow->addWidget(autoWinScoreSpin);
    autoRow->addStretch();
    configContainerLayout->addLayout(autoRow);

    // 8. Bottom checkboxes row
    QHBoxLayout* optionsRow = new QHBoxLayout();
    optionsRow->setSpacing(18);
    watchingGameCheck = new QCheckBox(tr("Watching Game"), this);
    watchingGameCheck->setChecked(true);
    reloadEngineCheck = new QCheckBox(tr("Reload Engine Per Game"), this);
    copyWinLostCheck = new QCheckBox(tr("Copy Win Or Lost Games"), this);
    saveLogCheck = new QCheckBox(tr("Save Engine Log"), this);
    optionsRow->addWidget(watchingGameCheck);
    optionsRow->addWidget(reloadEngineCheck);
    optionsRow->addWidget(copyWinLostCheck);
    optionsRow->addWidget(saveLogCheck);
    optionsRow->addStretch();
    configContainerLayout->addLayout(optionsRow);
    configContainerLayout->addStretch();

    verticalSplitter->addWidget(configContainer);
    verticalSplitter->setStretchFactor(0, 1);
    verticalSplitter->setStretchFactor(1, 0);
    mainLayout->addWidget(verticalSplitter, 1);

    // 9. Centered Start / Cancel buttons
    QHBoxLayout* btnLayout = new QHBoxLayout();
    btnLayout->addStretch();
    QPushButton* startBtn = new QPushButton(tr("Start"), this);
    startBtn->setDefault(true);
    startBtn->setFixedWidth(80);
    startBtn->setMinimumHeight(32);
    QPushButton* cancelBtn = new QPushButton(tr("Cancel"), this);
    cancelBtn->setFixedWidth(80);
    cancelBtn->setMinimumHeight(32);
    const QString actionButtonStyle =
        QStringLiteral("QPushButton { border: 2px solid #2196f3; padding: 0px; }");
    startBtn->setStyleSheet(actionButtonStyle);
    cancelBtn->setStyleSheet(actionButtonStyle);
    btnLayout->addWidget(startBtn);
    btnLayout->addSpacing(28);
    btnLayout->addWidget(cancelBtn);
    btnLayout->addStretch();
    mainLayout->addLayout(btnLayout);

    // Signals
    connect(selectDestBtn, &QPushButton::clicked, this, &EngineTournamentDialog::onSelectDestPath);
    connect(openFolderBtn, &QPushButton::clicked, this, &EngineTournamentDialog::onOpenDestFolder);
    connect(addBtn, &QPushButton::clicked, this, &EngineTournamentDialog::onAddEngine);
    connect(removeBtn, &QPushButton::clicked, this, &EngineTournamentDialog::onRemoveEngine);
    connect(upBtn, &QPushButton::clicked, this, &EngineTournamentDialog::onMoveEngineUp);
    connect(downBtn, &QPushButton::clicked, this, &EngineTournamentDialog::onMoveEngineDown);
    connect(fenFileCheck, &QCheckBox::toggled, fenSelectBtn, &QPushButton::setEnabled);
    connect(fenFileCheck, &QCheckBox::toggled, chooseRandomCheck, &QCheckBox::setEnabled);
    connect(fenSelectBtn, &QPushButton::clicked, this, &EngineTournamentDialog::onSelectFenFile);
    connect(startBtn, &QPushButton::clicked, this, &EngineTournamentDialog::onStartTournament);
    connect(cancelBtn, &QPushButton::clicked, this, &QDialog::reject);
}

void EngineTournamentDialog::loadAvailableEngines()
{
    allEnginesTable->setRowCount(0);
    QSettings settings("XiangqiApp", "Engines");
    const QStringList names = settings.value("EngineNames").toStringList();
    const QStringList paths = settings.value("EnginePaths").toStringList();

    for (int i = 0; i < names.size(); ++i)
    {
        int row = allEnginesTable->rowCount();
        allEnginesTable->insertRow(row);
        QTableWidgetItem* item = new QTableWidgetItem(names[i]);
        // Store the executable path alongside the display name for later selection.
        item->setData(Qt::UserRole, paths.value(i));
        allEnginesTable->setItem(row, 0, item);
    }
}

void EngineTournamentDialog::onSelectDestPath()
{
    const QString dir = QFileDialog::getExistingDirectory(
        this, tr("Browse For Folder"), destPathEdit->text(),
        QFileDialog::ShowDirsOnly | QFileDialog::DontResolveSymlinks);
    if (!dir.isEmpty())
    {
        destPathEdit->setText(QDir::toNativeSeparators(dir));
    }
}

void EngineTournamentDialog::onOpenDestFolder()
{
    const QString path = destPathEdit->text().trimmed();
    if (path.isEmpty())
        return;
    QDir().mkpath(path);
    QDesktopServices::openUrl(QUrl::fromLocalFile(QFileInfo(path).absoluteFilePath()));
}

void EngineTournamentDialog::onAddEngine()
{
    // Copy the selected engine's display data into the active tournament list.
    int srcRow = allEnginesTable->currentRow();
    if (srcRow < 0)
        return;

    QTableWidgetItem* srcItem = allEnginesTable->item(srcRow, 0);
    if (!srcItem)
        return;

    int row = activeEnginesTable->rowCount();
    activeEnginesTable->insertRow(row);
    activeEnginesTable->setItem(row, 0, new QTableWidgetItem(srcItem->text()));
    activeEnginesTable->setItem(row, 1, new QTableWidgetItem(tr("Match Time")));
    activeEnginesTable->setItem(row, 2,
                                new QTableWidgetItem(QString::number(threadsSpin->value())));
    activeEnginesTable->setItem(row, 3, new QTableWidgetItem(hashCombo->currentText()));
    activeEnginesTable->setItem(
        row, 4, new QTableWidgetItem(ponderCheck->isChecked() ? tr("On") : tr("Off")));
    activeEnginesTable->setItem(
        row, 5, new QTableWidgetItem(openBookCheck->isChecked() ? tr("On") : tr("Off")));
}

void EngineTournamentDialog::onRemoveEngine()
{
    int row = activeEnginesTable->currentRow();
    if (row >= 0)
    {
        activeEnginesTable->removeRow(row);
    }
}

void EngineTournamentDialog::onMoveEngineUp()
{
    int row = activeEnginesTable->currentRow();
    if (row <= 0)
        return;
    for (int col = 0; col < activeEnginesTable->columnCount(); ++col)
    {
        QTableWidgetItem* a = activeEnginesTable->takeItem(row, col);
        QTableWidgetItem* b = activeEnginesTable->takeItem(row - 1, col);
        activeEnginesTable->setItem(row, col, b);
        activeEnginesTable->setItem(row - 1, col, a);
    }
    activeEnginesTable->selectRow(row - 1);
}

void EngineTournamentDialog::onMoveEngineDown()
{
    int row = activeEnginesTable->currentRow();
    if (row < 0 || row >= activeEnginesTable->rowCount() - 1)
        return;
    for (int col = 0; col < activeEnginesTable->columnCount(); ++col)
    {
        QTableWidgetItem* a = activeEnginesTable->takeItem(row, col);
        QTableWidgetItem* b = activeEnginesTable->takeItem(row + 1, col);
        activeEnginesTable->setItem(row, col, b);
        activeEnginesTable->setItem(row + 1, col, a);
    }
    activeEnginesTable->selectRow(row + 1);
}

void EngineTournamentDialog::onSelectFenFile()
{
    const QString file = QFileDialog::getOpenFileName(this, tr("Open"), fenFileEdit->text(),
                                                      tr("Text Files (*.txt)"));
    if (!file.isEmpty())
    {
        fenFileEdit->setText(QDir::toNativeSeparators(file));
    }
}

void EngineTournamentDialog::onStartTournament()
{
    if (activeEnginesTable->rowCount() < 2)
    {
        QMessageBox::warning(this, tr("Engine Tournament"),
                             tr("Please add at least 2 engines to Active Engines."));
        return;
    }
    accept();
}
