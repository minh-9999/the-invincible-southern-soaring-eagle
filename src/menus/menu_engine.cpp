// MenuEngine implementation: builds Engine menu, selection dialogs, and engine sound triggers.
#include "menu_engine.h"
#include "../dialogs/engine_settings_dialog.h"
#include "../dialogs/engine_tournament_dialog.h"
#include "../xiangqi/ChessBoardWidget.h" // Include to access ChessBoardWidget

#include <QAction>
#include <QComboBox>
#include <QDebug>
#include <QDialog>
#include <QDialogButtonBox>
#include <QLabel>
#include <QMenu>
#include <QMenuBar>
#include <QMessageBox>
#include <QSettings>
#include <QToolBar>
#include <QVBoxLayout>

MenuEngine::MenuEngine(ChessBoardWidget* bWidget) : QObject(), boardWidget(bWidget)
{
    ponderAction = new QAction(QIcon(":/icons/ponder.png"), tr("Ponder Think"), this);
    ponderAction->setCheckable(true);
    ponderAction->setShortcut(QKeySequence("Ctrl+H"));
    ponderAction->setChecked(
        QSettings("XiangqiApp", "Preferences").value("engine/ponderThink", false).toBool());
    connect(ponderAction, &QAction::toggled, this, [](bool enabled)
            { QSettings("XiangqiApp", "Preferences").setValue("engine/ponderThink", enabled); });
}

// MenuEngine::MenuEngine(QObject* parent): QObject(parent)
// {
// }

void MenuEngine::engineMenus(QMainWindow* window)
{
    QMenu* engineMenu = new QMenu(tr("Engine"), window);

    QAction* engineSettingAct =
        engineMenu->addAction(QIcon(":/icons/setting.png"), tr("Engine Setting"));
    engineSettingAct->setShortcut(QKeySequence("Ctrl+K"));

    engineBlackAction = engineMenu->addAction(QIcon(":/icons/black.png"), tr("Engine Black"));
    QAction* engineBlackAct = engineBlackAction;
    engineBlackAct->setShortcut(QKeySequence("Ctrl+B"));

    engineRedAction = engineMenu->addAction(QIcon(":/icons/red.png"), tr("Engine Red"));
    QAction* engineRedAct = engineRedAction;
    engineRedAct->setShortcut(QKeySequence("Ctrl+Shift+R"));

    engineMenu->addAction(boardWidget->actAnalyzeMode);

    // Reuse change-move and move-now actions from boardWidget
    engineMenu->addAction(boardWidget->actChangeMove);
    engineMenu->addAction(boardWidget->actMoveNow);

    engineMenu->addSeparator();
    QAction* engineTournamentAct =
        engineMenu->addAction(QIcon(":/icons/tournament.png"), tr("Engine Tournament"));
    engineTournamentAct->setShortcut(QKeySequence("Ctrl+Shift+T"));

    window->menuBar()->addMenu(engineMenu);

    // Connect actions to slots
    connect(engineSettingAct, &QAction::triggered, this, &MenuEngine::onEngineSetting);
    connect(engineBlackAct, &QAction::triggered, this, &MenuEngine::onEngineBlack);
    connect(engineRedAct, &QAction::triggered, this, &MenuEngine::onEngineRed);
    // These actions are shared by the Engine menu and toolbar, so disabling the
    // QAction also updates both places at once.
    engineBlackAction->setProperty("engineSlotConnected", true);
    engineRedAction->setProperty("engineSlotConnected", true);
    connect(boardWidget->actAnalyzeMode, &QAction::toggled, engineBlackAct,
            [engineBlackAct](bool analyzing) { engineBlackAct->setEnabled(!analyzing); });
    connect(boardWidget->actAnalyzeMode, &QAction::toggled, engineRedAct,
            [engineRedAct](bool analyzing) { engineRedAct->setEnabled(!analyzing); });
    const bool engineSelectionEnabled = !boardWidget->actAnalyzeMode->isChecked();
    engineBlackAct->setEnabled(engineSelectionEnabled);
    engineRedAct->setEnabled(engineSelectionEnabled);
    connect(engineTournamentAct, &QAction::triggered, this, &MenuEngine::onEngineTournament);
    // connect(changeMoveAct, &QAction::triggered, this, &MenuEngine::onChangeMove);
    // connect(moveNowAct, &QAction::triggered, this, &MenuEngine::onMoveNow);
}

void MenuEngine::addEngineActionsToToolBar(QToolBar* toolbar, QWidget* parent)
{
    toolbar->addAction(ponderAction);
    QAction* engineSettingAct =
        new QAction(QIcon(":/icons/setting.png"), tr("Engine Setting"), parent);
    toolbar->addAction(engineSettingAct);

    if (!engineBlackAction)
        engineBlackAction = new QAction(QIcon(":/icons/black.png"), tr("Engine Black"), parent);
    QAction* engineBlackAct = engineBlackAction;
    toolbar->addAction(engineBlackAct);

    if (!engineRedAction)
        engineRedAction = new QAction(QIcon(":/icons/red.png"), tr("Engine Red"), parent);
    QAction* engineRedAct = engineRedAction;
    toolbar->addAction(engineRedAct);

    toolbar->addAction(boardWidget->actAnalyzeMode);

    toolbar->addAction(boardWidget->actChangeMove);
    toolbar->addAction(boardWidget->actMoveNow);

    QObject::connect(engineSettingAct, &QAction::triggered, this, &MenuEngine::onEngineSetting);
    if (!engineBlackAction->property("engineSlotConnected").toBool())
    {
        engineBlackAction->setProperty("engineSlotConnected", true);
        QObject::connect(engineBlackAct, &QAction::triggered, this, &MenuEngine::onEngineBlack);
    }
    if (!engineRedAction->property("engineSlotConnected").toBool())
    {
        engineRedAction->setProperty("engineSlotConnected", true);
        QObject::connect(engineRedAct, &QAction::triggered, this, &MenuEngine::onEngineRed);
    }
}

void MenuEngine::onEngineSetting()
{
    qDebug() << "Engine Settings triggered!";

    // boardWidget->onEngineSetting();

    EngineSettingsDialog dialog(boardWidget);
    connect(&dialog, &EngineSettingsDialog::engineLoaded, this,
            [this](const QString&)
            {
                if (boardWidget)
                {
                    emit boardWidget->soundRequested("engine");
                }
            });
    if (dialog.exec() == QDialog::Accepted)
        ponderAction->setChecked(
            QSettings("XiangqiApp", "Preferences").value("engine/ponderThink", false).toBool());
}

void MenuEngine::selectEngine(const QString& title)
{
    QDialog dialog;
    dialog.setWindowTitle(title);
    dialog.setMinimumWidth(300);

    QVBoxLayout* layout = new QVBoxLayout(&dialog);
    layout->addWidget(new QLabel(tr("Select an Engine:"), &dialog));

    QComboBox* combo = new QComboBox(&dialog);
    QSettings settings("XiangqiApp", "Engines");
    QStringList names = settings.value("EngineNames").toStringList();
    QStringList paths = settings.value("EnginePaths").toStringList();

    // Keep each engine path in the combo item's data while showing its name.
    if (names.isEmpty())
    {
        combo->addItem(tr("No engines saved. Go to Engine Settings first."));
        combo->setEnabled(false);
    }
    else
    {
        for (int i = 0; i < names.size(); ++i)
        {
            combo->addItem(names[i], paths.value(i));
        }
    }
    layout->addWidget(combo);

    QDialogButtonBox* buttonBox =
        new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel, &dialog);
    layout->addWidget(buttonBox);
    connect(buttonBox, &QDialogButtonBox::accepted, &dialog, &QDialog::accept);
    connect(buttonBox, &QDialogButtonBox::rejected, &dialog, &QDialog::reject);

    if (dialog.exec() == QDialog::Accepted && combo->currentIndex() >= 0 && combo->isEnabled())
    {
        QString selectedPath = combo->currentData().toString();
        if (boardWidget)
        {
            emit boardWidget->soundRequested("engine");
        }
        // TODO: Wire up actual engine start in ChessBoardWidget here
        QMessageBox::information(
            nullptr, title,
            tr("Engine selected: %1\nPath: %2").arg(combo->currentText(), selectedPath));
    }
}

void MenuEngine::onEngineBlack()
{
    qDebug() << "Engine Black triggered!";
    selectEngine(tr("Select Engine for Black"));
}

void MenuEngine::onEngineRed()
{
    qDebug() << "Engine Red triggered!";
    selectEngine(tr("Select Engine for Red"));
}

void MenuEngine::onEngineTournament()
{
    EngineTournamentDialog dialog(boardWidget);
    dialog.exec();
}
