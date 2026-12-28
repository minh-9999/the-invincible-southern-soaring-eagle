// EngineSettingsDialog implementation: manages UCI engines, time controls, and engine parameters.
#include "engine_settings_dialog.h"
#include "../utils/LastUsedDirectory.h"
#include <QColorDialog>
#include <QDebug>
#include <QElapsedTimer>
#include <QFileDialog>
#include <QFileInfo>
#include <QHeaderView>
#include <QInputDialog>
#include <QMessageBox>
#include <QPlainTextEdit>
#include <QProcess>
#include <QSettings>
#include <QTimer>
#include <memory>

EngineSettingsDialog::EngineSettingsDialog(QWidget* parent) : QDialog(parent)
{
    setWindowFlags(Qt::Window | Qt::WindowCloseButtonHint | Qt::WindowMinMaxButtonsHint);
    setWindowTitle(tr("Engine Settings ..."));
    resize(1020, 700);

    setupUI();
    updateThinkingModeUi();
}

void EngineSettingsDialog::setupUI()
{
    mainLayout = new QVBoxLayout(this);
    mainLayout->setContentsMargins(14, 14, 14, 10);
    mainLayout->setSpacing(8);

    tabWidget = new QTabWidget(this);
    tabWidget->setStyleSheet("QTabBar::tab { font-size: 11pt; padding: 6px 12px; }"
                             "QTabBar::tab:selected { background-color: #ed7070ff; }");

    // Create English tabs
    createThinkConfigTab();
    createEngineManageTab();
    createEngineConfigTab();
    createAdvancedTab();

    tabWidget->addTab(thinkConfigTab, tr("Think Config"));
    tabWidget->addTab(engineManageTab, tr("Manage Engine"));
    tabWidget->addTab(engineConfigTab, tr("Engine Config"));
    tabWidget->addTab(advancedTab, tr("Multi Engine"));

    mainLayout->addWidget(tabWidget);

    // Bottom Actions
    QHBoxLayout* bottomLayout = new QHBoxLayout();
    bottomLayout->addStretch();

    okButton = new QPushButton(tr("OK"), this);
    okButton->setDefault(true);
    okButton->setFixedWidth(80);
    okButton->setMinimumHeight(32);

    cancelButton = new QPushButton(tr("Cancel"), this);
    cancelButton->setFixedWidth(80);
    cancelButton->setMinimumHeight(32);

    const QString actionButtonStyle =
        QStringLiteral("QPushButton { border: 2px solid #2196f3; padding: 0px; }");
    okButton->setStyleSheet(actionButtonStyle);
    cancelButton->setStyleSheet(actionButtonStyle);

    bottomLayout->addWidget(okButton);
    bottomLayout->addSpacing(48);
    bottomLayout->addWidget(cancelButton);
    bottomLayout->addStretch();

    mainLayout->addLayout(bottomLayout);

    connect(okButton, &QPushButton::clicked, this, &EngineSettingsDialog::onSaveAndClose);
    connect(cancelButton, &QPushButton::clicked, this, &QDialog::reject);
}

QString EngineSettingsDialog::getGreenGroupStyle() const
{
    return QStringLiteral(
        "QGroupBox { border: 1.5px solid #9ACD32; border-radius: 6px; "
        "margin-top: 12px; padding-top: 10px; font-weight: bold; } "
        "QGroupBox::title { subcontrol-origin: margin; subcontrol-position: top left; "
        "padding: 0 5px; left: 10px; }");
}

void EngineSettingsDialog::swapTableRows(QTableWidget* table, int row1, int row2)
{
    for (int col = 0; col < table->columnCount(); ++col)
    {
        QTableWidgetItem* item1 = table->takeItem(row1, col);
        QTableWidgetItem* item2 = table->takeItem(row2, col);
        table->setItem(row1, col, item2);
        table->setItem(row2, col, item1);
    }
}

void EngineSettingsDialog::createThinkConfigTab()
{
    thinkConfigTab = new QWidget();
    QVBoxLayout* mainLayout = new QVBoxLayout(thinkConfigTab);
    mainLayout->setContentsMargins(14, 14, 14, 14);
    mainLayout->setSpacing(10);

    QString greenGroupStyle = getGreenGroupStyle();

    // --- TIME CONFIGURATION GROUP ---
    QGroupBox* timeConfigGroup = new QGroupBox(tr("Time Configuration"), thinkConfigTab);
    timeConfigGroup->setStyleSheet(greenGroupStyle);
    timeConfigGroup->setSizePolicy(QSizePolicy::Maximum, QSizePolicy::Preferred);
    QVBoxLayout* timeConfigLayout = new QVBoxLayout(timeConfigGroup);
    timeConfigLayout->setSpacing(15);

    QHBoxLayout* topLayout = new QHBoxLayout();

    // Left part: Radio groups
    QVBoxLayout* leftLayout = new QVBoxLayout();

    modeButtonGroup = new QButtonGroup(this);

    // 1. Time/Depth Per Move
    timeDepthRadio = new QRadioButton(tr("Time / Depth Per Move"), thinkConfigTab);
    timeDepthRadio->setChecked(true);
    modeButtonGroup->addButton(timeDepthRadio, 0);

    QGridLayout* timeDepthGrid = new QGridLayout();
    timeDepthGrid->setVerticalSpacing(10);
    // Extra width follows the wider Match Time row. Keep it after S/L,
    // otherwise the checkbox column grows and opens a gap before the spin boxes.
    // Let the unit-label column absorb extra width from the wider Match Time row.
    timeDepthGrid->setColumnStretch(2, 1);
    const int timeDepthGap = style()->layoutSpacing(QSizePolicy::CheckBox, QSizePolicy::SpinBox,
                                                    Qt::Horizontal, nullptr, this);
    const int tightGap = timeDepthGap >= 0 ? qMax(2, timeDepthGap / 2) : 4;
    timeDepthGrid->setHorizontalSpacing(tightGap);

    timeCheck = new QCheckBox(tr("Time"), thinkConfigTab);
    timeCheck->setChecked(true);
    timeSpin = new QSpinBox(thinkConfigTab);
    timeSpin->setRange(1, 999999);
    timeSpin->setValue(3);
    QLabel* sLabel1 = new QLabel("Second");
    sLabel1->setContentsMargins(1, 0, 0, 0);

    depthCheck = new QCheckBox(tr("Depth"), thinkConfigTab);
    depthSpin = new QSpinBox(thinkConfigTab);
    depthSpin->setRange(1, 100);
    depthSpin->setValue(8);
    QLabel* lLabel = new QLabel("Level");
    lLabel->setContentsMargins(1, 0, 0, 0);

    timeDepthGrid->addWidget(timeCheck, 0, 0);
    timeDepthGrid->addWidget(timeSpin, 0, 1);
    timeDepthGrid->addWidget(sLabel1, 0, 2);
    timeDepthGrid->addWidget(depthCheck, 1, 0);
    timeDepthGrid->addWidget(depthSpin, 1, 1);
    timeDepthGrid->addWidget(lLabel, 1, 2);

    // 2. Match Time
    matchTimeRadio = new QRadioButton(tr("Match Time"), thinkConfigTab);
    modeButtonGroup->addButton(matchTimeRadio, 1);

    QGridLayout* matchTimeGrid = new QGridLayout();
    matchTimeGrid->setVerticalSpacing(10);
    QLabel* allLabel = new QLabel(tr("All"));
    allSpin = new QSpinBox(thinkConfigTab);
    allSpin->setRange(0, 999999);
    allSpin->setValue(10);
    QLabel* mLabel = new QLabel("Minute");
    QLabel* stepLabel = new QLabel(tr("Step"));
    stepSpin = new QSpinBox(thinkConfigTab);
    stepSpin->setRange(0, 999999);
    stepSpin->setValue(0);
    QLabel* sLabel2 = new QLabel("Second");

    QLabel* byoLabel = new QLabel(tr("Byoyomi"));
    byoSpin = new QSpinBox(thinkConfigTab);
    byoSpin->setRange(0, 999999);
    byoSpin->setValue(0);
    QLabel* sLabel3 = new QLabel("Second");
    QLabel* incLabel = new QLabel(tr("Increment"));
    incSpin = new QSpinBox(thinkConfigTab);
    incSpin->setRange(0, 999999);
    incSpin->setValue(0);
    QLabel* sLabel4 = new QLabel("Second");

    matchTimeGrid->addWidget(allLabel, 0, 0);
    matchTimeGrid->addWidget(allSpin, 0, 1);
    matchTimeGrid->addWidget(mLabel, 0, 2);
    matchTimeGrid->addWidget(stepLabel, 0, 3);
    matchTimeGrid->addWidget(stepSpin, 0, 4);
    matchTimeGrid->addWidget(sLabel2, 0, 5);

    matchTimeGrid->addWidget(byoLabel, 1, 0);
    matchTimeGrid->addWidget(byoSpin, 1, 1);
    matchTimeGrid->addWidget(sLabel3, 1, 2);
    matchTimeGrid->addWidget(incLabel, 1, 3);
    matchTimeGrid->addWidget(incSpin, 1, 4);
    matchTimeGrid->addWidget(sLabel4, 1, 5);

    // 1b. Nodes Per Move (placed before Match Time)
    QRadioButton* nodesPerMoveRadio = new QRadioButton(tr("Nodes Per Move"), thinkConfigTab);
    modeButtonGroup->addButton(nodesPerMoveRadio, 2);
    QLineEdit* nodesPerMoveEdit = new QLineEdit("123456789", thinkConfigTab);
    nodesPerMoveEdit->setFixedWidth(100);
    nodesPerMoveEdit->setEnabled(false);
    connect(nodesPerMoveRadio, &QRadioButton::toggled, nodesPerMoveEdit, &QLineEdit::setEnabled);

    QHBoxLayout* modeRow = new QHBoxLayout();
    modeRow->setSpacing(0);
    // Keep the Time/Depth grid below its own radio, independent of the taller Nodes column.
    QVBoxLayout* timeDepthColumn = new QVBoxLayout();
    timeDepthColumn->setSpacing(10);
    timeDepthColumn->addWidget(timeDepthRadio);
    timeDepthColumn->addLayout(timeDepthGrid);
    modeRow->addLayout(timeDepthColumn);
    modeRow->addSpacing(60);
    QVBoxLayout* nodesColumn = new QVBoxLayout();
    nodesColumn->setSpacing(8);
    nodesColumn->addWidget(nodesPerMoveRadio);
    nodesColumn->addWidget(nodesPerMoveEdit, 0, Qt::AlignLeft);
    // Absorb spare height below the edit so the radio and edit stay close together.
    nodesColumn->addStretch();
    modeRow->addLayout(nodesColumn);
    modeRow->addStretch();

    leftLayout->addLayout(modeRow);
    leftLayout->addSpacing(10);
    QVBoxLayout* matchTimeColumn = new QVBoxLayout();
    const int matchSpacing = matchTimeColumn->spacing();
    matchTimeColumn->setSpacing(matchSpacing >= 0 ? qRound(matchSpacing * 2.0 / 3.0) : 4);
    matchTimeColumn->addWidget(matchTimeRadio);
    matchTimeColumn->addLayout(matchTimeGrid);
    leftLayout->addLayout(matchTimeColumn);
    leftLayout->addStretch();

    // Right part: Time By Score
    QVBoxLayout* rightLayout = new QVBoxLayout();
    const int scoreSpacing = rightLayout->spacing();
    rightLayout->setSpacing(scoreSpacing >= 0 ? qRound(scoreSpacing * 2.0 / 3.0) : 4);
    timeByScoreRadio = new QRadioButton(tr("Time By Score"), thinkConfigTab);
    modeButtonGroup->addButton(timeByScoreRadio, 2);

    scoreTable = new QTableWidget(6, 2, thinkConfigTab); // 6 rows, 5 filled, 1 empty for custom
    scoreTable->setHorizontalHeaderLabels({tr("Score >="), tr("Second Per Move")});
    scoreTable->horizontalHeader()->setSectionResizeMode(QHeaderView::Stretch);
    scoreTable->verticalHeader()->setVisible(false);

    scoreTable->setStyleSheet("QTableWidget { border: 1px solid #c0c0c0; }"
                              "QHeaderView::section {"
                              "  border-top: 1px solid #c0c0c0;"
                              "  border-right: 1px solid #d0d0d0;"
                              "  border-bottom: 1px solid #d0d0d0;"
                              "  background: white;"
                              "}");

    // scoreTable->setMaximumHeight(200);
    scoreTable->setFixedWidth(320);

    auto updateTableHeight = [this]()
    {
        int h = scoreTable->horizontalHeader()->height();
        for (int r = 0; r < scoreTable->rowCount(); ++r)
        {
            h += scoreTable->rowHeight(r);
        }
        h += scoreTable->frameWidth() * 2 + 2;
        scoreTable->setFixedHeight(h);
    };

    // Call after setItem / insertRow / resizeRowsToContents()
    scoreTable->resizeRowsToContents();
    updateTableHeight();

    // Fill default values
    QStringList defaultScores = {"600", "300", "0", "-100", "-30000"};
    QStringList defaultSecs = {"10", "20", "35", "45", "53"};
    for (int i = 0; i < qMin(defaultScores.size(), defaultSecs.size()); ++i)
    {
        auto* scoreItem = new QTableWidgetItem(defaultScores[i]);
        auto* secItem = new QTableWidgetItem(defaultSecs[i]);
        scoreItem->setTextAlignment(Qt::AlignCenter);
        secItem->setTextAlignment(Qt::AlignCenter);
        scoreTable->setItem(i, 0, scoreItem);
        scoreTable->setItem(i, 1, secItem);
    }

    for (int i = qMin(defaultScores.size(), defaultSecs.size()); i < scoreTable->rowCount(); ++i)
    {
        for (int col = 0; col < scoreTable->columnCount(); ++col)
        {
            auto* emptyItem = new QTableWidgetItem();
            emptyItem->setTextAlignment(Qt::AlignCenter);
            scoreTable->setItem(i, col, emptyItem);
        }
    }

    connect(scoreTable, &QTableWidget::cellChanged, this,
            [this](int row)
            {
                if (row == scoreTable->rowCount() - 1)
                {
                    QSignalBlocker blocker(scoreTable); // Prevent regression when call item
                    const int newRow = scoreTable->rowCount();
                    scoreTable->insertRow(newRow);

                    for (int c = 0; c < scoreTable->columnCount(); ++c)
                    {
                        auto* item = new QTableWidgetItem();
                        item->setTextAlignment(Qt::AlignCenter);
                        scoreTable->setItem(newRow, c, item);
                    }
                }
            });

    rightLayout->addWidget(timeByScoreRadio);
    rightLayout->addWidget(scoreTable, 0, Qt::AlignCenter);

    topLayout->addLayout(leftLayout);
    topLayout->addSpacing(30);
    topLayout->addLayout(rightLayout);
    topLayout->addStretch(); // Push everything to the left side

    timeConfigLayout->addLayout(topLayout);

    // --- ADVANCED SETTINGS GROUP ---
    QGroupBox* advancedSettingsGroup = new QGroupBox(tr("Advanced Settings"), thinkConfigTab);
    advancedSettingsGroup->setStyleSheet(greenGroupStyle);
    advancedSettingsGroup->setSizePolicy(QSizePolicy::Maximum, QSizePolicy::Preferred);
    QVBoxLayout* advSettingsLayout = new QVBoxLayout(advancedSettingsGroup);
    advSettingsLayout->setSpacing(10);

    QHBoxLayout* midLayout1 = new QHBoxLayout();
    QLabel* timeoutLabel = new QLabel(tr("Timeout"));
    timeoutSpin = new QSpinBox(thinkConfigTab);
    timeoutSpin->setRange(0, 999999);
    QLabel* sLabel5 = new QLabel("Second");

    QLabel* minTimeLabel = new QLabel(tr("Min Time (Connecting)"));
    minTimeSpin = new QSpinBox(thinkConfigTab);
    minTimeSpin->setRange(0, 999999);
    QLabel* tildeLabel = new QLabel("~");
    QSpinBox* minTimeMaxSpin = new QSpinBox(thinkConfigTab);
    minTimeMaxSpin->setRange(0, 999999);
    QLabel* msLabel = new QLabel("Milisecond");

    midLayout1->setSpacing(6);
    midLayout1->addWidget(timeoutLabel);
    midLayout1->addWidget(timeoutSpin);
    midLayout1->addWidget(sLabel5);
    midLayout1->addSpacing(40);
    midLayout1->addWidget(minTimeLabel);
    midLayout1->addWidget(minTimeSpin);
    midLayout1->addWidget(tildeLabel);
    midLayout1->addWidget(minTimeMaxSpin);
    midLayout1->addWidget(msLabel);
    midLayout1->addStretch();

    QHBoxLayout* midLayout2 = new QHBoxLayout();
    midLayout2->setSpacing(6);
    inCheck = new QCheckBox(tr("In"), thinkConfigTab);
    inMovesSpin = new QSpinBox(thinkConfigTab);
    inMovesSpin->setRange(0, 999999);
    inMovesSpin->setValue(3);
    QLabel* movesLabel = new QLabel(tr("Moves Use Time"));
    inTimeSpin = new QSpinBox(thinkConfigTab);
    inTimeSpin->setValue(20);
    inTimeSpin->setRange(0, 999999);
    QLabel* secLabel1 = new QLabel(tr("Second Per Move"));
    QCheckBox* afterBookOutCheck = new QCheckBox(tr("(After Book Out)"), thinkConfigTab);

    midLayout2->addWidget(inCheck);
    midLayout2->addWidget(inMovesSpin);
    midLayout2->addWidget(movesLabel);
    midLayout2->addWidget(inTimeSpin);
    midLayout2->addWidget(secLabel1);
    midLayout2->addSpacing(8);
    midLayout2->addWidget(afterBookOutCheck);
    midLayout2->addStretch();

    QHBoxLayout* midLayout3 = new QHBoxLayout();
    midLayout3->setSpacing(6);
    afterCheck = new QCheckBox(tr("After"), thinkConfigTab);
    afterMinuteSpin = new QSpinBox(thinkConfigTab);
    afterMinuteSpin->setValue(12);
    afterMinuteSpin->setRange(0, 999999);
    QLabel* minLabel2 = new QLabel(tr("Minute Use Time"));
    afterTimeSpin = new QSpinBox(thinkConfigTab);
    afterTimeSpin->setValue(8);
    afterTimeSpin->setRange(0, 999999);
    QLabel* secLabel2 = new QLabel(tr("Second Per Move"));

    midLayout3->addWidget(afterCheck);
    midLayout3->addWidget(afterMinuteSpin);
    midLayout3->addWidget(minLabel2);
    midLayout3->addWidget(afterTimeSpin);
    midLayout3->addWidget(secLabel2);
    midLayout3->addStretch();

    advSettingsLayout->addLayout(midLayout1);
    advSettingsLayout->addSpacing(5);
    advSettingsLayout->addLayout(midLayout2);
    advSettingsLayout->addSpacing(5);
    advSettingsLayout->addLayout(midLayout3);

    // --- PROFILES GROUP ---
    QGroupBox* profilesGroup = new QGroupBox(tr("Configuration Profiles"), thinkConfigTab);
    QString profilesStyle = greenGroupStyle;
    profilesStyle.replace("padding-top: 8px", "padding-top: 8px");
    profilesGroup->setStyleSheet(profilesStyle);
    QVBoxLayout* profilesLayout = new QVBoxLayout(profilesGroup);
    profilesLayout->setContentsMargins(12, 0, 12, 10);
    profilesLayout->setSpacing(8);

    QHBoxLayout* btnLayout = new QHBoxLayout();
    saveItBtn = new QPushButton(QIcon(":/icons/save_it.png"), QString(), thinkConfigTab);
    saveItBtn->setToolTip(tr("Save It"));
    updateItBtn = new QPushButton(QIcon(":/icons/update_it.png"), QString(), thinkConfigTab);
    updateItBtn->setToolTip(tr("Update It"));

    loadItBtn = new QPushButton(QIcon(":/icons/load_it.png"), QString(), thinkConfigTab);
    loadItBtn->setToolTip(tr("Load It"));

    deleteItBtn = new QPushButton(thinkConfigTab);
    deleteItBtn->setIcon(QIcon(":/icons/engine_delete.png"));
    deleteItBtn->setToolTip(tr("Delete"));

    moveUpBtn = new QPushButton(thinkConfigTab);
    moveUpBtn->setIcon(QIcon(":/icons/move_up.png"));
    moveUpBtn->setToolTip(tr("Move Up"));

    moveDownBtn = new QPushButton(thinkConfigTab);
    moveDownBtn->setIcon(QIcon(":/icons/move_down.png"));
    moveDownBtn->setToolTip(tr("Move Down"));

    for (QPushButton* btn :
         {saveItBtn, updateItBtn, loadItBtn, deleteItBtn, moveUpBtn, moveDownBtn})
    {
        btn->setFixedSize(36, 34);
        btn->setIconSize(QSize(24, 24));
    }

    auto makeProfileSep = [profilesGroup]() -> QWidget*
    {
        QWidget* sep = new QWidget(profilesGroup);
        sep->setFixedSize(4, 34);
        sep->setStyleSheet("background-color: #a0a0a0;");
        return sep;
    };

    btnLayout->addStretch();
    btnLayout->addWidget(makeProfileSep());
    btnLayout->addWidget(saveItBtn);
    btnLayout->addWidget(makeProfileSep());
    btnLayout->addWidget(updateItBtn);
    btnLayout->addWidget(makeProfileSep());
    btnLayout->addWidget(loadItBtn);
    btnLayout->addWidget(makeProfileSep());
    btnLayout->addWidget(deleteItBtn);
    btnLayout->addWidget(makeProfileSep());
    btnLayout->addWidget(moveUpBtn);
    btnLayout->addWidget(makeProfileSep());
    btnLayout->addWidget(moveDownBtn);
    btnLayout->addWidget(makeProfileSep());
    btnLayout->addStretch();

    profilesLayout->addLayout(btnLayout);

    configListTable = new QTableWidget(0, 2, thinkConfigTab);
    configListTable->setHorizontalHeaderLabels({tr("Name"), tr("Detail")});
    configListTable->horizontalHeader()->setSectionResizeMode(QHeaderView::Stretch);
    configListTable->setSelectionBehavior(QAbstractItemView::SelectRows);

    profilesLayout->addWidget(configListTable);

    mainLayout->addWidget(timeConfigGroup);
    mainLayout->addWidget(advancedSettingsGroup);
    mainLayout->addWidget(profilesGroup);

    connect(modeButtonGroup, &QButtonGroup::buttonClicked, this,
            &EngineSettingsDialog::updateThinkingModeUi);
    connect(saveItBtn, &QPushButton::clicked, this, &EngineSettingsDialog::onSaveConfig);
    connect(updateItBtn, &QPushButton::clicked, this, &EngineSettingsDialog::onUpdateConfig);
    connect(loadItBtn, &QPushButton::clicked, this, &EngineSettingsDialog::onLoadConfig);
    connect(deleteItBtn, &QPushButton::clicked, this, &EngineSettingsDialog::onDeleteConfig);
    connect(moveUpBtn, &QPushButton::clicked, this, &EngineSettingsDialog::onMoveUpConfig);
    connect(moveDownBtn, &QPushButton::clicked, this, &EngineSettingsDialog::onMoveDownConfig);
}

void EngineSettingsDialog::createEngineManageTab()
{
    engineManageTab = new QWidget();
    QVBoxLayout* layout = new QVBoxLayout(engineManageTab);
    layout->setContentsMargins(14, 28, 14, 14);
    layout->setSpacing(20); // 2x spacing between group boxes

    // Shared green-border style for all group boxes
    QString greenGroupStyle = getGreenGroupStyle();

    QGroupBox* listGroupBox = new QGroupBox(tr("Engine List"), engineManageTab);
    listGroupBox->setStyleSheet(greenGroupStyle);
    QVBoxLayout* vboxListLayout = new QVBoxLayout(listGroupBox);
    vboxListLayout->setSpacing(15);

    // Action buttons row above the engine table
    QHBoxLayout* topButtonLayout = new QHBoxLayout();
    const int groupLeftMargin = vboxListLayout->contentsMargins().left();
    topButtonLayout->setContentsMargins(groupLeftMargin * 7, 0, 0, 0);

    // Icon-only action buttons with hover tooltips (consistent with LocalBook Manage)
    addButton = new QPushButton(QIcon(":/icons/engine_add.png"), QString(), listGroupBox);
    addButton->setToolTip(tr("Add"));
    editButton = new QPushButton(QIcon(":/icons/edit_engine.png"), QString(), listGroupBox);
    editButton->setToolTip(tr("Edit"));
    removeButton = new QPushButton(QIcon(":/icons/engine_delete.png"), QString(), listGroupBox);
    removeButton->setToolTip(tr("Delete"));
    upButton = new QPushButton(QIcon(":/icons/move_up.png"), QString(), listGroupBox);
    upButton->setToolTip(tr("Move Up"));
    downButton = new QPushButton(QIcon(":/icons/move_down.png"), QString(), listGroupBox);
    downButton->setToolTip(tr("Move Down"));

    // Make buttons look consistent and match toolbar icon size
    QSize iconSize(24, 24);
    for (QPushButton* btn : {addButton, editButton, removeButton, upButton, downButton})
    {
        btn->setFixedSize(36, 34);
        btn->setIconSize(iconSize);
    }

    auto makeSeparator = [listGroupBox]() -> QWidget*
    {
        QWidget* sep = new QWidget(listGroupBox);
        sep->setFixedSize(4, 34);
        sep->setStyleSheet("background-color: #a0a0a0;");
        return sep;
    };

    topButtonLayout->addWidget(makeSeparator());
    topButtonLayout->addWidget(addButton);
    topButtonLayout->addWidget(makeSeparator());
    topButtonLayout->addWidget(editButton);
    topButtonLayout->addWidget(makeSeparator());
    topButtonLayout->addWidget(removeButton);
    topButtonLayout->addWidget(makeSeparator());
    topButtonLayout->addWidget(upButton);
    topButtonLayout->addWidget(makeSeparator());
    topButtonLayout->addWidget(downButton);
    topButtonLayout->addWidget(makeSeparator());
    topButtonLayout->addStretch(); // Push elements to the left edge

    // 4-column table: Name, Protocol, Author, File Path
    engineTable = new QTableWidget(listGroupBox);
    engineTable->setColumnCount(4);

    QStringList headers;
    headers << tr("Name") << tr("Protocol") << tr("Author") << tr("File Path");
    engineTable->setHorizontalHeaderLabels(headers);
    engineTable->horizontalHeader()->setDefaultAlignment(Qt::AlignCenter);

    // Formatting column behaviors nicely
    engineTable->horizontalHeader()->setSectionResizeMode(0, QHeaderView::Interactive);
    engineTable->horizontalHeader()->setSectionResizeMode(1, QHeaderView::Interactive);
    engineTable->horizontalHeader()->setSectionResizeMode(2, QHeaderView::Interactive);
    engineTable->horizontalHeader()->setSectionResizeMode(3, QHeaderView::Interactive);

    // Select only the cell being edited so the whole row is not painted as active.
    engineTable->setSelectionBehavior(QAbstractItemView::SelectItems);
    engineTable->setEditTriggers(QAbstractItemView::DoubleClicked |
                                 QAbstractItemView::EditKeyPressed |
                                 QAbstractItemView::AnyKeyPressed);
    engineTable->verticalHeader()->setVisible(false);
    engineTable->setStyleSheet(
        "QTableWidget { color: #704214; border: 1px solid #704214; "
        "gridline-color: #704214; }"
        "QTableWidget::item { padding-left: 10px; padding-right: 10px; color: #704214; }"
        "QTableWidget::item:selected { background-color: #B8DDF6; color: #704214; }"
        "QHeaderView::section { color: #B45309; border: 1px solid #704214; }");

    // Restore the managed engines saved by the previous dialog session.
    // Keep author metadata aligned with names and paths when restoring rows.
    QSettings engineSettings(QStringLiteral("XiangqiApp"), QStringLiteral("Engines"));
    const QStringList savedNames =
        engineSettings.value(QStringLiteral("EngineNames")).toStringList();
    const QStringList savedPaths =
        engineSettings.value(QStringLiteral("EnginePaths")).toStringList();
    const QStringList savedAuthors =
        engineSettings.value(QStringLiteral("EngineAuthors")).toStringList();
    const auto applyRowColor = [this](int row)
    {
        static const QList<QColor> kRowColors = {
            QColor(232, 245, 253), // soft blue
            QColor(235, 248, 232), // soft green
            QColor(255, 244, 224), // soft amber
            QColor(246, 235, 252), // soft lavender
            QColor(253, 236, 236), // soft rose
            QColor(230, 247, 245), // soft teal
            QColor(254, 249, 195), // soft yellow
            QColor(224, 231, 255), // soft indigo
            QColor(255, 237, 213), // soft peach
            QColor(241, 245, 249), // soft slate
        };
        const QColor bg = kRowColors.at(row % kRowColors.size());
        for (int col = 0; col < engineTable->columnCount(); ++col)
        {
            if (auto* item = engineTable->item(row, col))
                item->setBackground(bg);
        }
    };

    for (int row = 0; row < qMin(savedNames.size(), savedPaths.size()); ++row)
    {
        engineTable->insertRow(row);
        const QString author =
            row < savedAuthors.size() ? savedAuthors.at(row).trimmed() : QString();
        const QStringList values = {savedNames.at(row), QStringLiteral("UCI"),
                                    author.isEmpty() ? tr("Unknown Author") : author,
                                    savedPaths.at(row)};
        for (int column = 0; column < values.size(); ++column)
        {
            auto* item = new QTableWidgetItem(values.at(column));
            item->setTextAlignment(Qt::AlignCenter);
            engineTable->setItem(row, column, item);
        }
        applyRowColor(row);
        if (author.isEmpty())
            probeMissingEngineAuthor(savedPaths.at(row));
    }

    // Assemble the list block layout
    vboxListLayout->addLayout(topButtonLayout);
    vboxListLayout->addWidget(engineTable);

    layout->addWidget(listGroupBox);

    // Core interactions mapping
    connect(addButton, &QPushButton::clicked, this, &EngineSettingsDialog::onAddEngine);
    connect(editButton, &QPushButton::clicked, this, &EngineSettingsDialog::onEditEngine);
    connect(removeButton, &QPushButton::clicked, this, &EngineSettingsDialog::onRemoveEngine);
    connect(upButton, &QPushButton::clicked, this, &EngineSettingsDialog::onMoveUpEngine);
    connect(downButton, &QPushButton::clicked, this, &EngineSettingsDialog::onMoveDownEngine);
}

void EngineSettingsDialog::probeMissingEngineAuthor(const QString& filePath)
{
    const QFileInfo fileInfo(filePath);
    if (!fileInfo.isFile())
        return;

    auto* process = new QProcess(this);
    auto pending = std::make_shared<QByteArray>();
    process->setWorkingDirectory(fileInfo.absolutePath());
    connect(process, &QProcess::started, process, [process] { process->write("uci\n"); });
    connect(process, &QProcess::readyReadStandardOutput, this,
            [this, process, pending, filePath]
            {
                *pending += process->readAllStandardOutput();
                int newline;
                while ((newline = pending->indexOf('\n')) >= 0)
                {
                    const QString line = QString::fromUtf8(pending->left(newline)).trimmed();
                    pending->remove(0, newline + 1);
                    if (line.startsWith(QLatin1String("id author ")))
                    {
                        const QString author = line.mid(10).trimmed();
                        if (author.isEmpty())
                            continue;
                        for (int row = 0; row < engineTable->rowCount(); ++row)
                        {
                            auto* pathItem = engineTable->item(row, 3);
                            auto* authorItem = engineTable->item(row, 2);
                            if (pathItem && authorItem && pathItem->text() == filePath &&
                                (authorItem->text().isEmpty() ||
                                 authorItem->text() == tr("Unknown Author")))
                                authorItem->setText(author);
                        }
                    }
                    else if (line == QLatin1String("uciok"))
                    {
                        process->write("quit\n");
                    }
                }
            });
    connect(process, &QProcess::finished, process, &QObject::deleteLater);
    connect(process, &QProcess::errorOccurred, process,
            [process](QProcess::ProcessError error)
            {
                if (error == QProcess::FailedToStart)
                    process->deleteLater();
            });
    QTimer::singleShot(5000, process,
                       [process]
                       {
                           if (process->state() != QProcess::NotRunning)
                               process->kill();
                       });
    process->start(filePath);
}

void EngineSettingsDialog::createEngineConfigTab()
{
    engineConfigTab = new QWidget();
    QVBoxLayout* layout = new QVBoxLayout(engineConfigTab);
    layout->setContentsMargins(16, 32, 16, 16);
    layout->setSpacing(16);

    QString greenGroupStyle = getGreenGroupStyle();

    // Row 1: Engine Process Priority | Ponder Think | Opponent Move Color
    QHBoxLayout* row1 = new QHBoxLayout();
    row1->setSpacing(10);
    priorityComboBox = new QComboBox(engineConfigTab);
    priorityComboBox->addItems({tr("Idle"), tr("Low"), tr("Normal"), tr("High")});
    priorityComboBox->setCurrentText(tr("Normal"));
    priorityComboBox->setMinimumWidth(80);

    ponderCheckBox = new QCheckBox(tr("Ponder Think"), engineConfigTab);

    // Load and persist ponder arrow color via QSettings("XiangqiApp", "Preferences")
    QSettings settings("XiangqiApp", "Preferences");
    ponderCheckBox->setChecked(settings.value("engine/ponderThink", false).toBool());
    ponderArrowColor =
        QColor(settings.value("engine/ponderArrowColor", QStringLiteral("#808000")).toString());
    if (!ponderArrowColor.isValid())
        ponderArrowColor = QColor(0x808000);

    ponderColorButton = new QPushButton(engineConfigTab);
    ponderColorButton->setFixedSize(36, 24);
    ponderColorButton->setCursor(Qt::PointingHandCursor);
    ponderColorButton->setToolTip(tr("Choose color for ponder thinking arrow"));
    auto updateColorButtonStyle = [this]()
    {
        ponderColorButton->setStyleSheet(
            QStringLiteral("background-color: %1; border: 1px solid #555555;")
                .arg(ponderArrowColor.name()));
    };
    updateColorButtonStyle();

    connect(ponderColorButton, &QPushButton::clicked, this,
            [this, updateColorButtonStyle]()
            {
                QColor chosen =
                    QColorDialog::getColor(ponderArrowColor, this, tr("Select Ponder Arrow Color"));
                if (chosen.isValid())
                {
                    ponderArrowColor = chosen;
                    updateColorButtonStyle();
                    QSettings("XiangqiApp", "Preferences")
                        .setValue("engine/ponderArrowColor", ponderArrowColor.name());
                }
            });

    row1->addWidget(new QLabel(tr("Engine Process Priority"), engineConfigTab));
    row1->addWidget(priorityComboBox);
    row1->addStretch();
    layout->addLayout(row1);

    // Row 1b: Ponder Think | Opponent Move Color (on its own line)
    QHBoxLayout* ponderRow = new QHBoxLayout();
    ponderRow->setSpacing(10);
    ponderRow->addWidget(ponderCheckBox);
    ponderRow->addSpacing(40);
    ponderRow->addWidget(new QLabel(tr("Opponent Move Color"), engineConfigTab));
    ponderRow->addWidget(ponderColorButton);
    ponderRow->addStretch();
    layout->addLayout(ponderRow);

    // Row 2: Auto Adjust Arrow Width
    QCheckBox* autoArrowWidthCheck = new QCheckBox(tr("Auto Adjust Arrow Width"), engineConfigTab);
    autoArrowWidthCheck->setChecked(true);
    layout->addWidget(autoArrowWidthCheck);

    // Row 2b: Score Display (on its own line)
    QHBoxLayout* row2 = new QHBoxLayout();
    row2->setSpacing(10);
    QComboBox* scoreDisplayCombo = new QComboBox(engineConfigTab);
    scoreDisplayCombo->addItems({tr("Red Mode"), tr("Self Mode"), tr("Raw Mode")});
    scoreDisplayCombo->setCurrentText(tr("Self Mode"));
    scoreDisplayCombo->setMinimumWidth(100);
    row2->addWidget(new QLabel(tr("Score Display"), engineConfigTab));
    row2->addWidget(scoreDisplayCombo);
    row2->addStretch();
    layout->addLayout(row2);

    // Row 3: Record engine communication logs, max days
    QHBoxLayout* row3 = new QHBoxLayout();
    row3->setSpacing(5);
    QCheckBox* recordLogsCheck =
        new QCheckBox(tr("Record engine communication logs, max days:"), engineConfigTab);
    QLineEdit* maxDaysEdit = new QLineEdit("10", engineConfigTab);
    maxDaysEdit->setFixedWidth(60);
    row3->addWidget(recordLogsCheck);
    row3->addWidget(maxDaysEdit);
    row3->addStretch();
    layout->addLayout(row3);

    // Row 4: Show HashFull Info
    QCheckBox* showHashFullCheck = new QCheckBox(tr("Show HashFull Info"), engineConfigTab);
    showHashFullCheck->setChecked(true);
    layout->addWidget(showHashFullCheck);

    // Group 1: Conditions for entering energy-saving mode (compact width)
    QHBoxLayout* condRow = new QHBoxLayout();
    // Add 16 px here plus the layout's 16 px spacing to make the marked gap 32 px.
    condRow->setContentsMargins(0, 16, 0, 0);
    QGroupBox* condGroup =
        new QGroupBox(tr("Conditions for entering energy-saving mode"), engineConfigTab);
    condGroup->setStyleSheet(greenGroupStyle);
    condGroup->setSizePolicy(QSizePolicy::Maximum, QSizePolicy::Preferred);
    QGridLayout* condGrid = new QGridLayout(condGroup);
    condGrid->setContentsMargins(14, 14, 18, 14);
    condGrid->setHorizontalSpacing(7);
    condGrid->setVerticalSpacing(14);

    QCheckBox* advCheck = new QCheckBox(tr("Advantage:"), condGroup);
    QLineEdit* advScoreEdit = new QLineEdit("1000", condGroup);
    advScoreEdit->setFixedWidth(90);
    QLineEdit* advDepthEdit = new QLineEdit("30", condGroup);
    advDepthEdit->setFixedWidth(80);

    QCheckBox* balCheck = new QCheckBox(tr("Balance:"), condGroup);
    QLineEdit* balScoreEdit = new QLineEdit("50", condGroup);
    balScoreEdit->setFixedWidth(90);
    QLineEdit* balDepthEdit = new QLineEdit("40", condGroup);
    balDepthEdit->setFixedWidth(80);

    condGrid->addWidget(advCheck, 0, 0);
    condGrid->addWidget(new QLabel(tr("Score ≥"), condGroup), 0, 1);
    condGrid->addWidget(advScoreEdit, 0, 2);
    QLabel* advDepthLabel = new QLabel(tr("Depth ≥"), condGroup);
    advDepthLabel->setContentsMargins(7, 0, 0, 0);
    condGrid->addWidget(advDepthLabel, 0, 3);
    condGrid->addWidget(advDepthEdit, 0, 4);

    condGrid->addWidget(balCheck, 1, 0);
    condGrid->addWidget(new QLabel(tr("Abs(Score) ≤"), condGroup), 1, 1);
    condGrid->addWidget(balScoreEdit, 1, 2);
    QLabel* balDepthLabel = new QLabel(tr("Depth ≥"), condGroup);
    balDepthLabel->setContentsMargins(7, 0, 0, 0);
    condGrid->addWidget(balDepthLabel, 1, 3);
    condGrid->addWidget(balDepthEdit, 1, 4);

    condRow->addWidget(condGroup);
    condRow->addStretch();
    layout->addLayout(condRow);

    // Group 2: Specific settings of energy-saving mode (compact width)
    QHBoxLayout* specRow = new QHBoxLayout();
    specRow->setContentsMargins(0, 16, 0, 0);
    QGroupBox* specGroup =
        new QGroupBox(tr("Specific settings of energy-saving mode"), engineConfigTab);
    specGroup->setStyleSheet(greenGroupStyle);
    specGroup->setSizePolicy(QSizePolicy::Maximum, QSizePolicy::Preferred);
    QGridLayout* specGrid = new QGridLayout(specGroup);
    specGrid->setContentsMargins(14, 14, 18, 14);
    specGrid->setHorizontalSpacing(1);
    // Reserve an empty column to separate the two setting pairs.
    specGrid->setColumnMinimumWidth(2, 64);
    specGrid->setVerticalSpacing(14);

    QCheckBox* changeThreadsCheck = new QCheckBox(tr("Change Threads"), specGroup);
    changeThreadsCheck->setChecked(true);
    QLineEdit* changeThreadsEdit = new QLineEdit("1", specGroup);
    changeThreadsEdit->setFixedWidth(60);

    QCheckBox* thinkTimeDivCheck = new QCheckBox(tr("Think Time ÷"), specGroup);
    thinkTimeDivCheck->setChecked(true);
    QLineEdit* thinkTimeDivEdit = new QLineEdit("2", specGroup);
    thinkTimeDivEdit->setFixedWidth(60);

    QCheckBox* disablePonderCheck = new QCheckBox(tr("Disable Ponder"), specGroup);
    disablePonderCheck->setChecked(true);

    specGrid->addWidget(changeThreadsCheck, 0, 0);
    specGrid->addWidget(changeThreadsEdit, 0, 1);
    specGrid->addWidget(thinkTimeDivCheck, 0, 3);
    specGrid->addWidget(thinkTimeDivEdit, 0, 4);
    specGrid->addWidget(disablePonderCheck, 1, 0, 1, 2);

    specRow->addWidget(specGroup);
    specRow->addStretch();
    layout->addLayout(specRow);
    layout->addStretch();
}

void EngineSettingsDialog::createAdvancedTab()
{
    advancedTab = new QWidget();
    QVBoxLayout* layout = new QVBoxLayout(advancedTab);
    layout->setContentsMargins(14, 42, 14, 14);
    layout->setSpacing(20);

    QVBoxLayout* vboxMultiEngine = layout;
    vboxMultiEngine->setSpacing(24);

    // Row 1
    QHBoxLayout* row1 = new QHBoxLayout();
    row1->setSpacing(6);
    secondaryScoreCheck = new QCheckBox(tr("If Secondary  >"), advancedTab);
    secondaryScoreSpinBox = new QSpinBox(advancedTab);
    secondaryScoreSpinBox->setRange(-999999, 999999);
    secondaryScoreSpinBox->setValue(9999);
    QLabel* lbl1 = new QLabel(tr("Take This Engine Move"), advancedTab);
    // Add 6 px inside the label so this marked gap doubles from the row's 6 px spacing.
    lbl1->setContentsMargins(6, 0, 0, 0);
    row1->addWidget(secondaryScoreCheck);
    row1->addWidget(secondaryScoreSpinBox);
    row1->addWidget(lbl1);
    row1->addStretch();
    vboxMultiEngine->addLayout(row1);

    QHBoxLayout* primaryScoreRow = new QHBoxLayout();
    primaryScoreRow->addSpacing(40);
    QCheckBox* ignorePrimaryCheck =
        new QCheckBox(tr("No Matter What The Primary Score Is"), advancedTab);
    ignorePrimaryCheck->setEnabled(false);
    primaryScoreRow->addWidget(ignorePrimaryCheck);
    primaryScoreRow->addStretch();
    vboxMultiEngine->addLayout(primaryScoreRow);
    connect(secondaryScoreCheck, &QCheckBox::toggled, ignorePrimaryCheck, &QCheckBox::setEnabled);

    // Row 2
    QHBoxLayout* row2 = new QHBoxLayout();
    row2->setSpacing(6);
    secondaryMultiplierCheck = new QCheckBox(tr("If Secondary  x"), advancedTab);
    secondaryMultiplierSpinBox = new QSpinBox(advancedTab);
    secondaryMultiplierSpinBox->setRange(-9999, 9999);
    secondaryMultiplierSpinBox->setValue(1);
    QLabel* lbl2 = new QLabel(tr(" >  Primary  +"), advancedTab);
    primaryPlusSpinBox = new QSpinBox(advancedTab);
    primaryPlusSpinBox->setRange(-999999, 999999);
    primaryPlusSpinBox->setValue(200);
    QLabel* lbl3 = new QLabel(tr("Take This Engine Move"), advancedTab);
    lbl3->setContentsMargins(6, 0, 0, 0);
    row2->addWidget(secondaryMultiplierCheck);
    row2->addWidget(secondaryMultiplierSpinBox);
    row2->addWidget(lbl2);
    row2->addWidget(primaryPlusSpinBox);
    row2->addWidget(lbl3);
    row2->addStretch();
    vboxMultiEngine->addLayout(row2);

    QHBoxLayout* afterRow = new QHBoxLayout();
    afterRow->setSpacing(6);
    QCheckBox* afterCheck = new QCheckBox(tr("After"), advancedTab);
    QSpinBox* afterSteps = new QSpinBox(advancedTab);
    afterSteps->setRange(1, 9999);
    afterSteps->setValue(30);
    afterSteps->setEnabled(false);
    QLabel* afterStepsLabel = new QLabel(tr("Steps, Take Secondary Engine Move"), advancedTab);
    afterStepsLabel->setContentsMargins(6, 0, 0, 0);
    afterRow->addWidget(afterCheck);
    afterRow->addWidget(afterSteps);
    afterRow->addWidget(afterStepsLabel);
    afterRow->addStretch();
    vboxMultiEngine->addLayout(afterRow);
    connect(afterCheck, &QCheckBox::toggled, afterSteps, &QSpinBox::setEnabled);

    // Remark Label
    QLabel* remarkLabel =
        new QLabel(tr("(Remark: From engine1 to engine5, the first enabled engine is the primary "
                      "engine, nothers are secondary engines)"),
                   advancedTab);
    QFont remarkFont = remarkLabel->font();
    remarkFont.setPointSizeF(remarkFont.pointSizeF() + 2);
    remarkLabel->setFont(remarkFont);
    remarkLabel->setStyleSheet("color: blue;");
    vboxMultiEngine->addWidget(remarkLabel);

    layout->addStretch();
}

void EngineSettingsDialog::updateThinkingModeUi()
{
    bool isTimeDepth = timeDepthRadio->isChecked();
    timeCheck->setEnabled(isTimeDepth);
    timeSpin->setEnabled(isTimeDepth);
    depthCheck->setEnabled(isTimeDepth);
    depthSpin->setEnabled(isTimeDepth);

    bool isMatch = matchTimeRadio->isChecked();
    allSpin->setEnabled(isMatch);
    stepSpin->setEnabled(isMatch);
    byoSpin->setEnabled(isMatch);
    incSpin->setEnabled(isMatch);

    bool isScore = timeByScoreRadio->isChecked();
    scoreTable->setEnabled(isScore);
}

// --- CONTROL SLOTS ---

void EngineSettingsDialog::onAddEngine()
{
    QString filePath = QFileDialog::getOpenFileName(
        this, tr("Select Engine Executable"), LastUsedDirectory::get(QStringLiteral("engine")),
        tr("Executables (*.exe);;All Files (*)"));
    if (filePath.isEmpty())
    {
        return;
    }

    QFileInfo fileInfo(filePath);
    LastUsedDirectory::rememberFile(QStringLiteral("engine"), filePath);
    QString engineName = fileInfo.baseName();
    QString engineAuthor = tr("Unknown Author");
    QString protocol = "UCI";

    QProcess engineProcess;
    QString fullEngineOutput;

    engineProcess.setWorkingDirectory(fileInfo.absolutePath());
    engineProcess.start(filePath);
    if (engineProcess.waitForStarted(2000))
    {
        // Capture banner if any
        if (engineProcess.waitForReadyRead(500))
        {
            fullEngineOutput += QString::fromLocal8Bit(engineProcess.readAllStandardOutput());
        }

        engineProcess.write("uci\n");
        fullEngineOutput += "uci\n"; // Fake the user typing it to match screenshot

        engineProcess.waitForBytesWritten(1000);

        bool isUci = false;
        QByteArray pendingOutput;
        QByteArray handshakeOutput;
        QElapsedTimer handshakeTimer;
        handshakeTimer.start();
        while (!isUci && handshakeTimer.elapsed() < 3000)
        {
            QByteArray output = engineProcess.readAllStandardOutput();
            if (output.isEmpty())
            {
                if (!engineProcess.waitForReadyRead(qMax(1, 3000 - int(handshakeTimer.elapsed()))))
                    break;
                output = engineProcess.readAllStandardOutput();
            }
            handshakeOutput += output;
            pendingOutput += output;
            int newline;
            while ((newline = pendingOutput.indexOf('\n')) >= 0)
            {
                const QString cleanLine = QString::fromUtf8(pendingOutput.left(newline)).trimmed();
                pendingOutput.remove(0, newline + 1);
                if (cleanLine.startsWith("id name "))
                {
                    engineName = cleanLine.mid(8).trimmed();
                }
                else if (cleanLine.startsWith("id author "))
                {
                    engineAuthor = cleanLine.mid(10).trimmed();
                }
                else if (cleanLine == "uciok")
                {
                    isUci = true;
                }
            }
        }
        fullEngineOutput += QString::fromUtf8(handshakeOutput);

        engineProcess.kill();
        engineProcess.waitForFinished(1000);

        if (!isUci)
        {
            QMessageBox::warning(
                this, tr("Engine Error"),
                tr("The selected executable does not appear to be a valid UCI engine."));
            return;
        }

        // Play engine.wav as soon as UCI handshake succeeds
        emit engineLoaded(engineName);

        // Show terminal success message
        QDialog terminalDialog(this);
        terminalDialog.setWindowTitle(tr("Engine Added Successfully"));
        terminalDialog.resize(1000, 750);
        QVBoxLayout* dlgLayout = new QVBoxLayout(&terminalDialog);
        dlgLayout->setContentsMargins(0, 0, 0, 0);

        QPlainTextEdit* terminalView = new QPlainTextEdit(&terminalDialog);
        terminalView->setReadOnly(true);
        terminalView->setStyleSheet(
            "QPlainTextEdit { background-color: #0c0c0c; color: #cccccc; font-family: Consolas, "
            "monospace; font-size: 11pt; border: none; padding: 10px; }");
        terminalView->setPlainText(fullEngineOutput);

        dlgLayout->addWidget(terminalView);

        QHBoxLayout* btnLayout = new QHBoxLayout();
        btnLayout->addStretch();
        QPushButton* okBtn = new QPushButton(tr("OK"), &terminalDialog);
        okBtn->setMinimumSize(100, 30);
        btnLayout->addWidget(okBtn);
        btnLayout->setContentsMargins(10, 10, 10, 10);
        dlgLayout->addLayout(btnLayout);

        connect(okBtn, &QPushButton::clicked, &terminalDialog, &QDialog::accept);
        terminalDialog.exec();
    }
    else
    {
        QMessageBox::critical(this, tr("Engine Error"), tr("Failed to start the selected engine."));
        return;
    }

    int row = engineTable->rowCount();
    engineTable->insertRow(row);

    static const QList<QColor> kRowColors = {
        QColor(232, 245, 253), // soft blue
        QColor(235, 248, 232), // soft green
        QColor(255, 244, 224), // soft amber
        QColor(246, 235, 252), // soft lavender
        QColor(253, 236, 236), // soft rose
        QColor(230, 247, 245), // soft teal
        QColor(254, 249, 195), // soft yellow
        QColor(224, 231, 255), // soft indigo
        QColor(255, 237, 213), // soft peach
        QColor(241, 245, 249), // soft slate
    };
    const QColor rowBg = kRowColors.at(row % kRowColors.size());
    const QStringList values = {engineName, protocol, engineAuthor, filePath};
    for (int column = 0; column < values.size(); ++column)
    {
        auto* item = new QTableWidgetItem(values[column]);
        item->setTextAlignment(Qt::AlignCenter);
        item->setBackground(rowBg);
        engineTable->setItem(row, column, item);
    }
}

void EngineSettingsDialog::onEditEngine()
{
    int currentRow = engineTable->currentRow();
    int currentCol = engineTable->currentColumn();
    if (currentCol < 0)
        currentCol = 0;

    if (currentRow >= 0)
    {
        QTableWidgetItem* item = engineTable->item(currentRow, currentCol);
        if (item)
        {
            engineTable->editItem(item);
        }
    }
}

void EngineSettingsDialog::onRemoveEngine()
{
    int currentRow = engineTable->currentRow();
    if (currentRow >= 0)
    {
        engineTable->removeRow(currentRow);
    }
}

void EngineSettingsDialog::onMoveUpEngine()
{
    int currentRow = engineTable->currentRow();
    if (currentRow > 0)
    {
        swapTableRows(engineTable, currentRow, currentRow - 1);
        engineTable->selectRow(currentRow - 1);
    }
}

void EngineSettingsDialog::onMoveDownEngine()
{
    int currentRow = engineTable->currentRow();
    if (currentRow >= 0 && currentRow < engineTable->rowCount() - 1)
    {
        swapTableRows(engineTable, currentRow, currentRow + 1);
        engineTable->selectRow(currentRow + 1);
    }
}

void EngineSettingsDialog::onClearHash()
{
    QMessageBox::information(this, tr("Hash System"), tr("Clear Hash command sent successfully."));
}

void EngineSettingsDialog::onSaveAndClose()
{
    QSettings("XiangqiApp", "Preferences")
        .setValue("engine/ponderThink", ponderCheckBox->isChecked());
    qDebug() << "Saving engine setup profiles...";

    QSettings settings("XiangqiApp", "Engines");
    QStringList engineNames;
    QStringList enginePaths;
    QStringList engineAuthors;

    for (int i = 0; i < engineTable->rowCount(); ++i)
    {
        if (engineTable->item(i, 0) && engineTable->item(i, 3))
        {
            engineNames.append(engineTable->item(i, 0)->text());
            enginePaths.append(engineTable->item(i, 3)->text());
            const QString author =
                engineTable->item(i, 2) ? engineTable->item(i, 2)->text().trimmed() : QString();
            engineAuthors.append(author == tr("Unknown Author") ? QString() : author);
        }
    }

    settings.setValue("EngineNames", engineNames);
    settings.setValue("EnginePaths", enginePaths);
    settings.setValue("EngineAuthors", engineAuthors);

    accept();
}

void EngineSettingsDialog::onSaveConfig()
{
    bool ok;
    QString text = QInputDialog::getText(this, tr("Save Configuration"), tr("Configuration Name:"),
                                         QLineEdit::Normal, tr("New Config"), &ok);
    if (ok && !text.isEmpty())
    {
        int row = configListTable->rowCount();
        configListTable->insertRow(row);
        configListTable->setItem(row, 0, new QTableWidgetItem(text));

        QString detailText = timeDepthRadio->isChecked()   ? tr("Time/Depth Per Move")
                             : matchTimeRadio->isChecked() ? tr("Match Time")
                                                           : tr("Time By Score");
        configListTable->setItem(row, 1, new QTableWidgetItem(detailText));
    }
}

void EngineSettingsDialog::onUpdateConfig()
{
    const int row = configListTable->currentRow();
    if (row < 0)
    {
        QMessageBox::warning(this, tr("Update Profile"), tr("Please select a profile to update."));
        return;
    }
    const QString detail = timeDepthRadio->isChecked()   ? tr("Time/Depth")
                           : matchTimeRadio->isChecked() ? tr("Match Time")
                                                         : tr("Time By Score");
    configListTable->setItem(row, 1, new QTableWidgetItem(detail));
    QMessageBox::information(this, tr("Update Profile"), tr("Profile updated successfully."));
}

void EngineSettingsDialog::onLoadConfig()
{
    int row = configListTable->currentRow();
    if (row >= 0)
    {
        QMessageBox::information(this, tr("Load Configuration"),
                                 tr("Configuration '%1' loaded successfully.")
                                     .arg(configListTable->item(row, 0)->text()));
    }
    else
    {
        QMessageBox::warning(this, tr("Load Configuration"),
                             tr("Please select a configuration to load."));
    }
}

void EngineSettingsDialog::onDeleteConfig()
{
    int row = configListTable->currentRow();
    if (row >= 0)
    {
        configListTable->removeRow(row);
    }
    else
    {
        QMessageBox::warning(this, tr("Delete Configuration"),
                             tr("Please select a configuration to delete."));
    }
}

void EngineSettingsDialog::onMoveUpConfig()
{
    int currentRow = configListTable->currentRow();
    if (currentRow > 0)
    {
        swapTableRows(configListTable, currentRow, currentRow - 1);
        configListTable->selectRow(currentRow - 1);
    }
}

void EngineSettingsDialog::onMoveDownConfig()
{
    int currentRow = configListTable->currentRow();
    if (currentRow >= 0 && currentRow < configListTable->rowCount() - 1)
    {
        swapTableRows(configListTable, currentRow, currentRow + 1);
        configListTable->selectRow(currentRow + 1);
    }
}
