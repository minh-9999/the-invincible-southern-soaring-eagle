// MenuBook implementation: builds the Book menu, launches BookSettingsDialog,
// and shows the "Add Moves To Book" dialog.
#include "menu_book.h"
#include "../dialogs/book_settings_dialog.h"
#include "../utils/LastUsedDirectory.h"
#include <QAction>
#include <QCheckBox>
#include <QComboBox>
#include <QDebug>
#include <QDialog>
#include <QDialogButtonBox>
#include <QFileDialog>
#include <QFormLayout>
#include <QGridLayout>
#include <QGroupBox>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QLabel>
#include <QLineEdit>
#include <QMainWindow>
#include <QMenuBar>
#include <QMessageBox>
#include <QPushButton>
#include <QRadioButton>
#include <QSettings>
#include <QSpinBox>
#include <QTableWidget>
#include <QVBoxLayout>

MenuBook::MenuBook(QObject* parent) : QObject(parent)
{
}

void MenuBook::bookMenus(QMainWindow* window)
{
    QMenu* bookMenu = new QMenu(tr("Book"), window);

    // F10: Open book configuration dialog (LocalBook & CloudBook tabs)
    QAction* bookSettingsAct =
        bookMenu->addAction(QIcon(":/icons/book_settings.png"), tr("Book Settings"));
    bookSettingsAct->setShortcut(Qt::Key_F10);

    // F11: Open dialog to add current game moves into a selected local book
    QAction* addMovesToBookAct =
        bookMenu->addAction(QIcon(":/icons/book_add.png"), tr("Add Moves To Book"));
    addMovesToBookAct->setShortcut(Qt::Key_F11);

    // Toggle opening book lookup on/off (enabled by default)
    QAction* enableBookAct = bookMenu->addAction(tr("Enable Book"));
    enableBookAct->setCheckable(true);
    enableBookAct->setChecked(true);

    // Default shortcuts for actions without an existing binding.
    enableBookAct->setShortcut(QKeySequence("Ctrl+Alt+O"));

    window->menuBar()->addMenu(bookMenu);

    // Connect menu actions to their corresponding slots
    connect(bookSettingsAct, &QAction::triggered, this, &MenuBook::onBookSettings);
    connect(addMovesToBookAct, &QAction::triggered, this, &MenuBook::onAddMovesToBook);
    connect(enableBookAct, &QAction::toggled, this, &MenuBook::onEnableBookToggled);
}

void MenuBook::onBookSettings()
{
    BookSettingsDialog dialog;
    dialog.exec();
}

void MenuBook::onAddMovesToBook()
{
    QDialog dialog;
    dialog.setWindowFlags(Qt::Window | Qt::WindowCloseButtonHint | Qt::WindowMinMaxButtonsHint);
    dialog.setWindowTitle(tr("Add Moves To Book"));
    dialog.setWindowIcon(QIcon(":/icons/book_add.png"));

    QVBoxLayout* mainLayout = new QVBoxLayout(&dialog);
    // Keep the dialog large enough for the minimum sizes of its grouped controls.
    mainLayout->setSizeConstraint(QLayout::SetMinimumSize);
    mainLayout->setContentsMargins(14, 14, 14, 14);
    mainLayout->setSpacing(16);

    QString greenGroupStyle =
        "QGroupBox { border: 1.5px solid #9ACD32; border-radius: 6px; "
        "margin-top: 12px; padding-top: 10px; font-weight: bold; } "
        "QGroupBox::title { subcontrol-origin: margin; subcontrol-position: top left; "
        "padding: 0 5px; left: 10px; }";

    // Book selector (empty if no local books are loaded)
    QHBoxLayout* bookLayout = new QHBoxLayout();
    QLabel* bookLabel = new QLabel(tr("Book"), &dialog);
    bookLabel->setFixedWidth(70);
    QComboBox* bookCombo = new QComboBox(&dialog);
    QStringList bookNames;
    QSettings settings("XiangqiApp", "BookSettings");
    int bookCount = settings.beginReadArray("LocalBooks");
    for (int i = 0; i < bookCount; ++i)
    {
        settings.setArrayIndex(i);
        QString name = settings.value("Name").toString();
        if (!name.isEmpty())
        {
            bookCombo->addItem(name, settings.value("FilePath").toString());
            bookNames.append(name);
        }
    }
    settings.endArray();

    QPushButton* multiBtn = new QPushButton(tr("Multi Select ..."), &dialog);
    multiBtn->setMinimumWidth(75);
    connect(multiBtn, &QPushButton::clicked, &dialog,
            [&dialog, &bookNames]()
            {
                QDialog multiDlg(&dialog);
                multiDlg.setWindowTitle(tr("Multi Select"));
                multiDlg.setWindowFlags(Qt::Window | Qt::WindowCloseButtonHint |
                                        Qt::WindowMinMaxButtonsHint);

                QVBoxLayout* mLayout = new QVBoxLayout(&multiDlg);
                mLayout->setContentsMargins(14, 14, 14, 14);
                mLayout->setSpacing(12);

                QTableWidget* table = new QTableWidget(0, 1, &multiDlg);
                table->setHorizontalHeaderLabels({tr("Name")});
                table->horizontalHeader()->setStretchLastSection(true);
                table->verticalHeader()->setVisible(false);
                table->setMinimumSize(260, 200);
                for (const QString& name : std::as_const(bookNames))
                {
                    int row = table->rowCount();
                    table->insertRow(row);
                    QTableWidgetItem* item = new QTableWidgetItem(name);
                    item->setFlags(item->flags() | Qt::ItemIsUserCheckable);
                    item->setCheckState(Qt::Checked);
                    table->setItem(row, 0, item);
                }
                mLayout->addWidget(table);

                QHBoxLayout* mBtnLayout = new QHBoxLayout();
                mBtnLayout->addStretch();
                QPushButton* mOk = new QPushButton(tr("OK"), &multiDlg);
                mOk->setDefault(true);
                mOk->setMinimumSize(90, 28);
                QPushButton* mCancel = new QPushButton(tr("Cancel"), &multiDlg);
                mCancel->setMinimumSize(90, 28);
                mBtnLayout->addWidget(mOk);
                mBtnLayout->addSpacing(20);
                mBtnLayout->addWidget(mCancel);
                mBtnLayout->addStretch();
                mLayout->addLayout(mBtnLayout);

                connect(mOk, &QPushButton::clicked, &multiDlg, &QDialog::accept);
                connect(mCancel, &QPushButton::clicked, &multiDlg, &QDialog::reject);
                multiDlg.exec();
            });

    bookLayout->addWidget(bookLabel);
    bookLayout->addWidget(bookCombo, 1);
    bookLayout->addWidget(multiBtn);
    mainLayout->addLayout(bookLayout);

    // MoveList group: defaults to "*Insert Current Move List*", or browse files/folder
    QGroupBox* moveListGroup = new QGroupBox(tr("MoveList"), &dialog);
    moveListGroup->setStyleSheet(greenGroupStyle);
    QHBoxLayout* moveListLayout = new QHBoxLayout(moveListGroup);
    moveListLayout->setSpacing(10);
    QLineEdit* moveListEdit = new QLineEdit(tr("*Insert Current Move List*"), moveListGroup);
    QPushButton* filesBtn = new QPushButton(tr("File(s) ..."), moveListGroup);
    QPushButton* folderBtn = new QPushButton(tr("Folder ..."), moveListGroup);
    moveListLayout->addWidget(moveListEdit, 1);
    moveListLayout->addWidget(filesBtn);
    moveListLayout->addWidget(folderBtn);
    mainLayout->addWidget(moveListGroup);

    connect(filesBtn, &QPushButton::clicked, &dialog,
            [&dialog, moveListEdit]()
            {
                // Reuse the same supported file filter as File -> Open
                QStringList files = QFileDialog::getOpenFileNames(
                    &dialog, tr("Open"), LastUsedDirectory::get(QStringLiteral("book")),
                    tr("Chess manual (*.pfc *.cbf *.pgn *.xqf *.mxq *.che *.cbr *.cbl);;"
                       "Pengfei chess record (*.pfc);;"
                       "CCBridge XML (*.cbf);;"
                       "CCBridge Record (*.cbr);;"
                       "CCBridge Library (*.cbl);;"
                       "Xiangqi Studio format (*.xqf);;"
                       "Portable Game Notation (*.pgn);;"
                       "QQ Chess File (*.che);;"
                       "YT Chess File (*.mxq);;"
                       "All Files (*.*)"));
                if (!files.isEmpty())
                {
                    LastUsedDirectory::rememberFile(QStringLiteral("book"), files.last());
                    moveListEdit->setText(files.join("; "));
                }
            });
    connect(folderBtn, &QPushButton::clicked, &dialog,
            [&dialog, moveListEdit]()
            {
                QString dir = QFileDialog::getExistingDirectory(
                    &dialog, tr("Select Folder"), LastUsedDirectory::get(QStringLiteral("book")),
                    QFileDialog::ShowDirsOnly | QFileDialog::DontResolveSymlinks);
                if (!dir.isEmpty())
                {
                    LastUsedDirectory::rememberDirectory(QStringLiteral("book"), dir);
                    moveListEdit->setText(dir);
                }
            });

    // Insert Steps group
    QGroupBox* stepsGroup = new QGroupBox(tr("Insert Steps"), &dialog);
    stepsGroup->setStyleSheet(greenGroupStyle);
    QHBoxLayout* stepsLayout = new QHBoxLayout(stepsGroup);
    stepsLayout->setSpacing(10);
    QRadioButton* allStepsRadio = new QRadioButton(tr("All Steps"), stepsGroup);
    allStepsRadio->setChecked(true);
    QRadioButton* rangeStepsRadio = new QRadioButton(tr("No."), stepsGroup);
    QLineEdit* beginStepEdit = new QLineEdit("1", stepsGroup);
    beginStepEdit->setFixedWidth(55);
    beginStepEdit->setEnabled(false);
    QLineEdit* endStepEdit = new QLineEdit("0", stepsGroup);
    endStepEdit->setFixedWidth(55);
    endStepEdit->setEnabled(false);
    QLabel* stepsSuffixLabel = new QLabel(tr("Step"), stepsGroup);
    QCheckBox* autoStepCheck = new QCheckBox(tr("Auto"), stepsGroup);
    autoStepCheck->setChecked(true);
    autoStepCheck->setEnabled(false);

    connect(rangeStepsRadio, &QRadioButton::toggled, beginStepEdit, &QLineEdit::setEnabled);
    connect(rangeStepsRadio, &QRadioButton::toggled, endStepEdit, &QLineEdit::setEnabled);
    connect(rangeStepsRadio, &QRadioButton::toggled, autoStepCheck, &QCheckBox::setEnabled);

    stepsLayout->addWidget(allStepsRadio);
    stepsLayout->addSpacing(12);
    stepsLayout->addWidget(rangeStepsRadio);
    stepsLayout->addWidget(beginStepEdit);
    stepsLayout->addWidget(new QLabel("~", stepsGroup));
    stepsLayout->addWidget(endStepEdit);
    stepsLayout->addWidget(stepsSuffixLabel);
    stepsLayout->addWidget(autoStepCheck);
    stepsLayout->addStretch();
    mainLayout->addWidget(stepsGroup);

    // Score section: choose how the score for added moves is computed
    QHBoxLayout* scoreOuterLayout = new QHBoxLayout();
    QLabel* scoreLabel = new QLabel(tr("Score"), &dialog);
    scoreLabel->setFixedWidth(70);
    scoreLabel->setAlignment(Qt::AlignTop | Qt::AlignLeft);
    QVBoxLayout* scoreOptionsLayout = new QVBoxLayout();
    scoreOptionsLayout->setSpacing(6);

    // Option 1: assign a fixed constant score
    QHBoxLayout* fixedRow = new QHBoxLayout();
    QRadioButton* fixedRadio = new QRadioButton(tr("Fixed"), &dialog);
    fixedRadio->setChecked(true);
    QLineEdit* fixedEdit = new QLineEdit("99999", &dialog);
    fixedRow->addWidget(fixedRadio);
    fixedRow->addWidget(fixedEdit, 1);
    scoreOptionsLayout->addLayout(fixedRow);

    // Option 2: weighted formula based on Win / Draw / Loss counts
    QHBoxLayout* wdlRow = new QHBoxLayout();
    QRadioButton* wdlRadio = new QRadioButton(tr("Win X"), &dialog);
    QSpinBox* wSpin = new QSpinBox(&dialog);
    wSpin->setValue(3);
    wSpin->setFixedWidth(65);
    QSpinBox* dSpin = new QSpinBox(&dialog);
    dSpin->setValue(1);
    dSpin->setFixedWidth(65);
    QSpinBox* lSpin = new QSpinBox(&dialog);
    lSpin->setValue(1);
    lSpin->setFixedWidth(65);
    wdlRow->addWidget(wdlRadio);
    wdlRow->addWidget(wSpin);
    wdlRow->addWidget(new QLabel("  +  Draw X", &dialog));
    wdlRow->addWidget(dSpin);
    wdlRow->addWidget(new QLabel("  -  Loss X", &dialog));
    wdlRow->addWidget(lSpin);
    wdlRow->addStretch();
    scoreOptionsLayout->addLayout(wdlRow);

    // Option 3: add an offset on top of the current highest score in the book
    QHBoxLayout* highestRow = new QHBoxLayout();
    QRadioButton* highestRadio = new QRadioButton(tr("Highest Score +"), &dialog);
    QLineEdit* highestEdit = new QLineEdit("3", &dialog);
    highestRow->addWidget(highestRadio);
    highestRow->addWidget(highestEdit, 1);
    scoreOptionsLayout->addLayout(highestRow);

    // Option 4: mark the selected moves as invalid, or use score from moves
    QHBoxLayout* option4Row = new QHBoxLayout();
    QRadioButton* invalidateRadio = new QRadioButton(tr("Invalidate Moves"), &dialog);
    QRadioButton* scoreInMovesRadio = new QRadioButton(tr("Score In Moves"), &dialog);
    option4Row->addWidget(invalidateRadio);
    option4Row->addSpacing(16);
    option4Row->addWidget(scoreInMovesRadio);
    option4Row->addStretch();
    scoreOptionsLayout->addLayout(option4Row);

    scoreOuterLayout->addWidget(scoreLabel);
    scoreOuterLayout->addLayout(scoreOptionsLayout, 1);

    // Remark
    QHBoxLayout* remarkLayout = new QHBoxLayout();
    QLabel* remarkLabel = new QLabel(tr("Remark"), &dialog);
    remarkLabel->setFixedWidth(70);
    QLineEdit* remarkEdit = new QLineEdit(&dialog);
    remarkLayout->addWidget(remarkLabel);
    remarkLayout->addWidget(remarkEdit, 1);
    // Group Score and Remark so their vertical spacing can differ from the dialog's spacing.
    QVBoxLayout* scoreRemarkLayout = new QVBoxLayout();
    scoreRemarkLayout->setSpacing(10);
    scoreRemarkLayout->addLayout(scoreOuterLayout);
    scoreRemarkLayout->addLayout(remarkLayout);
    mainLayout->addLayout(scoreRemarkLayout);

    // Type group
    QGroupBox* typeGroup = new QGroupBox(tr("Type"), &dialog);
    typeGroup->setStyleSheet(greenGroupStyle);
    QHBoxLayout* typeLayout = new QHBoxLayout(typeGroup);
    QRadioButton* addRedRadio = new QRadioButton(tr("Add Red"), typeGroup);
    addRedRadio->setChecked(true);
    QRadioButton* addBlackRadio = new QRadioButton(tr("Add Black"), typeGroup);
    QRadioButton* addAllRadio = new QRadioButton(tr("Add All"), typeGroup);
    typeLayout->addWidget(addRedRadio);
    typeLayout->addWidget(addBlackRadio);
    typeLayout->addWidget(addAllRadio);
    mainLayout->addWidget(typeGroup);

    // Checkboxes grid
    QGridLayout* checkGrid = new QGridLayout();
    checkGrid->setHorizontalSpacing(20);
    checkGrid->setVerticalSpacing(12);
    QCheckBox* validateForciblyCheck = new QCheckBox(tr("Validate Moves Forcibly"), &dialog);
    QCheckBox* doNotModifyScoreCheck = new QCheckBox(tr("Do Not Modify Score"), &dialog);
    QCheckBox* doNotModifyCountCheck = new QCheckBox(tr("Do Not Modify Count"), &dialog);
    QCheckBox* doNotModifyRemarkCheck = new QCheckBox(tr("Do Not Modify Remark"), &dialog);
    QCheckBox* appendRemarkCheck = new QCheckBox(tr("Append The Remark"), &dialog);
    QCheckBox* maxScoreCheck = new QCheckBox(tr("Max Score"), &dialog);
    maxScoreCheck->setChecked(true);
    QLineEdit* maxScoreEdit = new QLineEdit("99999", &dialog);
    maxScoreEdit->setFixedWidth(120);
    QHBoxLayout* maxScoreRow = new QHBoxLayout();
    maxScoreRow->addWidget(maxScoreCheck);
    maxScoreRow->addWidget(maxScoreEdit);
    maxScoreRow->addStretch();

    checkGrid->addWidget(validateForciblyCheck, 0, 0);
    checkGrid->addWidget(doNotModifyScoreCheck, 0, 1);
    checkGrid->addWidget(doNotModifyCountCheck, 1, 0);
    checkGrid->addWidget(doNotModifyRemarkCheck, 1, 1);
    checkGrid->addLayout(maxScoreRow, 2, 0);
    checkGrid->addWidget(appendRemarkCheck, 2, 1);
    mainLayout->addLayout(checkGrid);

    // Game Result group: Auto Result + Rules... button + radio buttons
    QGroupBox* resultGroup = new QGroupBox(tr("Game Result"), &dialog);
    resultGroup->setStyleSheet(greenGroupStyle);
    QVBoxLayout* resultOuter = new QVBoxLayout(resultGroup);
    resultOuter->setSpacing(10);

    QHBoxLayout* resultTopRow = new QHBoxLayout();
    QCheckBox* autoResultCheck = new QCheckBox(tr("Auto Result"), resultGroup);
    autoResultCheck->setChecked(true);
    QPushButton* rulesBtn = new QPushButton(tr("Rules ..."), resultGroup);
    resultTopRow->addWidget(autoResultCheck);
    resultTopRow->addSpacing(16);
    resultTopRow->addWidget(rulesBtn);
    resultTopRow->addStretch();
    resultOuter->addLayout(resultTopRow);

    connect(rulesBtn, &QPushButton::clicked, &dialog,
            [&dialog]()
            {
                QDialog rulesDlg(&dialog);
                rulesDlg.setWindowTitle(tr("Recognition rules"));
                rulesDlg.setWindowFlags(Qt::Window | Qt::WindowCloseButtonHint |
                                        Qt::WindowMinMaxButtonsHint);

                QVBoxLayout* rLayout = new QVBoxLayout(&rulesDlg);
                rLayout->setSizeConstraint(QLayout::SetMinimumSize);
                rLayout->setContentsMargins(16, 16, 16, 16);
                rLayout->setSpacing(16);

                QHBoxLayout* absRow = new QHBoxLayout();
                QCheckBox* absCheck = new QCheckBox(tr("Abs score in file name ≥"), &rulesDlg);
                absCheck->setChecked(true);
                QLineEdit* absEdit = new QLineEdit("300", &rulesDlg);
                absEdit->setFixedWidth(70);
                absRow->addWidget(absCheck);
                absRow->addWidget(absEdit);
                absRow->addWidget(new QLabel(tr("then judge it"), &rulesDlg));
                absRow->addStretch();
                rLayout->addLayout(absRow);

                QCheckBox* unknownAsDrawCheck =
                    new QCheckBox(tr("The result is unknown as a draw"), &rulesDlg);
                unknownAsDrawCheck->setChecked(true);
                rLayout->addWidget(unknownAsDrawCheck);

                QLabel* noteLabel = new QLabel(
                    tr("(Note: only the PGN file has the score info\nwhich saved automatically.)"),
                    &rulesDlg);
                noteLabel->setStyleSheet("color: blue;");
                rLayout->addWidget(noteLabel);

                QHBoxLayout* rBtnLayout = new QHBoxLayout();
                rBtnLayout->addStretch();
                QPushButton* rOk = new QPushButton(tr("OK"), &rulesDlg);
                rOk->setDefault(true);
                rOk->setMinimumSize(90, 28);
                QPushButton* rCancel = new QPushButton(tr("Cancel"), &rulesDlg);
                rCancel->setMinimumSize(90, 28);
                rBtnLayout->addWidget(rOk);
                rBtnLayout->addSpacing(20);
                rBtnLayout->addWidget(rCancel);
                rBtnLayout->addStretch();
                rLayout->addLayout(rBtnLayout);

                connect(rOk, &QPushButton::clicked, &rulesDlg, &QDialog::accept);
                connect(rCancel, &QPushButton::clicked, &rulesDlg, &QDialog::reject);
                rulesDlg.exec();
            });

    QHBoxLayout* resultLayout = new QHBoxLayout();
    QRadioButton* redWinRadio = new QRadioButton(tr("Red Win"), resultGroup);
    QRadioButton* drawGameRadio = new QRadioButton(tr("Draw Game"), resultGroup);
    QRadioButton* blackWinRadio = new QRadioButton(tr("Black Win"), resultGroup);
    QRadioButton* unknownRadio = new QRadioButton(tr("Unknown"), resultGroup);
    drawGameRadio->setChecked(true);
    resultLayout->addWidget(redWinRadio);
    resultLayout->addWidget(drawGameRadio);
    resultLayout->addWidget(blackWinRadio);
    resultLayout->addWidget(unknownRadio);
    resultOuter->addLayout(resultLayout);
    mainLayout->addWidget(resultGroup);

    // Bottom OK / Cancel centered
    QHBoxLayout* btnLayout = new QHBoxLayout();
    btnLayout->addStretch();
    QPushButton* okBtn = new QPushButton(tr("OK"), &dialog);
    okBtn->setDefault(true);
    okBtn->setFixedWidth(80);
    okBtn->setMinimumHeight(32);
    QPushButton* cancelBtn = new QPushButton(tr("Cancel"), &dialog);
    cancelBtn->setFixedWidth(80);
    cancelBtn->setMinimumHeight(32);
    const QString actionButtonStyle =
        QStringLiteral("QPushButton { border: 2px solid #2196f3; padding: 0px; }");
    okBtn->setStyleSheet(actionButtonStyle);
    cancelBtn->setStyleSheet(actionButtonStyle);
    btnLayout->addWidget(okBtn);
    btnLayout->addSpacing(48);
    btnLayout->addWidget(cancelBtn);
    btnLayout->addStretch();
    mainLayout->addLayout(btnLayout);

    // Dialog confirmation buttons (OK / Cancel)
    connect(okBtn, &QPushButton::clicked, &dialog, &QDialog::accept);
    connect(cancelBtn, &QPushButton::clicked, &dialog, &QDialog::reject);

    dialog.exec();
}

// Updates the opening book enabled state, persists it, and notifies listeners.
void MenuBook::onEnableBookToggled(bool checked)
{
    bookEnabled = checked;
    QSettings("XiangqiApp", "BookSettings").setValue("BookEnabled", bookEnabled);
    emit bookEnabledChanged(bookEnabled);
    QMessageBox::information(
        nullptr, tr("OpenBook enabled"),
        tr("OpenBook is now %1.").arg(bookEnabled ? tr("enabled") : tr("disabled")));
}
