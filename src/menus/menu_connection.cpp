// MenuConnection implementation: builds connection menu and toolbar actions.
#include "menu_connection.h"
#include "menu_utils.h"

#include <QAction>
#include <QMenu>
#include <QMenuBar>
#include <QMessageBox>
#include <QToolBar>

#include <QComboBox>
#include <QDialog>
#include <QDialogButtonBox>
#include <QFormLayout>
#include <QLineEdit>
#include <QSettings>
#include <QSpinBox>

MenuConnection::MenuConnection(QObject* parent) : QObject(parent)
{
}

void MenuConnection::connectionMenus(QMainWindow* window)
{
    QMenu* connectionMenu = new QMenu(tr("Connection"), window);

    QAction* settingsAct = connectionMenu->addAction(QIcon(":/icons/connection_settings.png"),
                                                     tr("Connection Settings ..."));
    settingsAct->setShortcut(QKeySequence("Ctrl+T"));

    QAction* newConnAct =
        connectionMenu->addAction(QIcon(":/icons/connection_add.png"), tr("New Connection ..."));
    newConnAct->setShortcut(QKeySequence("Ctrl+Shift+N"));

    QAction* editConnAct =
        connectionMenu->addAction(QIcon(":/icons/edit_connection.png"), tr("Edit Connection ..."));
    editConnAct->setShortcut(QKeySequence("Ctrl+X"));

    QAction* connectToAct =
        connectionMenu->addAction(QIcon(":/icons/connect_to.png"), tr("Connect To"));
    connectToAct->setShortcut(QKeySequence("Ctrl+Shift+Q"));

    QAction* debugInfoAct =
        connectionMenu->addAction(QIcon(":/icons/debug.png"), tr("Show Debug Info"));
    debugInfoAct->setShortcut(QKeySequence("Ctrl+D"));

    // connectionMenu->addSeparator();
    MenuUtils::addFullWidthSeparator(connectionMenu, 2);

    QAction* manualModeAct =
        connectionMenu->addAction(QIcon(":/icons/manual.png"), tr("Manual Mode"));
    manualModeAct->setShortcut(QKeySequence("Ctrl+Shift+M"));

    QAction* transmitAct =
        connectionMenu->addAction(QIcon(":/icons/transmit.png"), tr("Transmit To Game"));
    transmitAct->setShortcut(Qt::Key_F5);

    QAction* autoClickAct =
        connectionMenu->addAction(QIcon(":/icons/auto_click.png"), tr("Auto Click"));
    autoClickAct->setShortcut(QKeySequence("Ctrl+Shift+C"));

    toolbarActions = {settingsAct,  newConnAct,    editConnAct, connectToAct,
                      debugInfoAct, manualModeAct, transmitAct, autoClickAct};
    window->menuBar()->addMenu(connectionMenu);

    connect(settingsAct, &QAction::triggered, this, &MenuConnection::onConnectionSettings);
    connect(newConnAct, &QAction::triggered, this, &MenuConnection::onNewConnection);
    connect(editConnAct, &QAction::triggered, this, &MenuConnection::onEditConnection);
    connect(connectToAct, &QAction::triggered, this, &MenuConnection::onConnectTo);
    connect(debugInfoAct, &QAction::triggered, this, &MenuConnection::onShowDebugInfo);
    connect(manualModeAct, &QAction::triggered, this, &MenuConnection::onManualMode);
    connect(transmitAct, &QAction::triggered, this, &MenuConnection::onTransmitToGame);
    connect(autoClickAct, &QAction::triggered, this, &MenuConnection::onAutoClick);
}

void MenuConnection::populateToolBar(QToolBar* toolbar)
{
    // Match the primary toolbar leading spacer.
    auto* leadingSpacer = new QWidget(toolbar);
    leadingSpacer->setFixedWidth(20);
    leadingSpacer->setSizePolicy(QSizePolicy::Fixed, QSizePolicy::Preferred);
    toolbar->addWidget(leadingSpacer);

    // Website choices belong to the toolbar; configuration loading can populate this selector
    // later.
    auto* selector = new QComboBox(toolbar);
    selector->addItems({QStringLiteral("天天象棋 - xiangqi.qq.com"), QStringLiteral("ZIGA"),
                        QStringLiteral("PlayOK"), QStringLiteral("ClubXiangqi"),
                        QStringLiteral("Xiangqi.com"), QStringLiteral("MoveskyXiangqi")});
    selector->setStyleSheet("QComboBox { color: blue; font-weight: bold; }");
    QSettings settings("XiangqiApp", "Preferences");
    const int index = selector->findText(settings.value("connection/site").toString());
    if (index >= 0)
        selector->setCurrentIndex(index);
    connect(selector, &QComboBox::currentTextChanged, this, [](const QString& site)
            { QSettings("XiangqiApp", "Preferences").setValue("connection/site", site); });
    toolbar->addWidget(selector);
    auto addRightPadding = [toolbar]()
    {
        auto* spacer = new QWidget(toolbar);
        spacer->setFixedWidth(10);
        toolbar->addWidget(spacer);
    };
    addRightPadding();
    toolbar->addSeparator();
    for (int i = 0; i < toolbarActions.size(); ++i)
    {
        toolbar->addAction(toolbarActions[i]);
    }
    addRightPadding();
    toolbar->addSeparator();
}

void MenuConnection::onConnectionSettings()
{
    QDialog dialog;
    dialog.setWindowTitle(tr("Connection Settings"));
    dialog.setMinimumWidth(300);

    QFormLayout* layout = new QFormLayout(&dialog);

    QLineEdit* ipEdit = new QLineEdit("127.0.0.1", &dialog);
    layout->addRow(tr("IP Address:"), ipEdit);

    QSpinBox* portSpin = new QSpinBox(&dialog);
    portSpin->setRange(1, 65535);
    portSpin->setValue(8080);
    layout->addRow(tr("Port:"), portSpin);

    QComboBox* protocolCombo = new QComboBox(&dialog);
    protocolCombo->addItems({"TCP", "UDP"});
    layout->addRow(tr("Protocol:"), protocolCombo);

    QDialogButtonBox* buttonBox =
        new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel, &dialog);
    layout->addWidget(buttonBox);

    connect(buttonBox, &QDialogButtonBox::accepted, &dialog, &QDialog::accept);
    connect(buttonBox, &QDialogButtonBox::rejected, &dialog, &QDialog::reject);

    if (dialog.exec() == QDialog::Accepted)
    {
        // Save settings
    }
}

void MenuConnection::onNewConnection()
{
    QDialog dialog;
    dialog.setWindowTitle(tr("New Connection"));
    dialog.setMinimumWidth(300);

    QFormLayout* layout = new QFormLayout(&dialog);

    QLineEdit* nameEdit = new QLineEdit(&dialog);
    layout->addRow(tr("Connection Name:"), nameEdit);

    QLineEdit* hostEdit = new QLineEdit(&dialog);
    layout->addRow(tr("Host/IP:"), hostEdit);

    QDialogButtonBox* buttonBox =
        new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel, &dialog);
    layout->addWidget(buttonBox);

    connect(buttonBox, &QDialogButtonBox::accepted, &dialog, &QDialog::accept);
    connect(buttonBox, &QDialogButtonBox::rejected, &dialog, &QDialog::reject);

    if (dialog.exec() == QDialog::Accepted)
    {
        QMessageBox::information(nullptr, tr("Success"), tr("New connection profile created."));
    }
}

void MenuConnection::onEditConnection()
{
    // Reuse New Connection dialog logic for editing
    QDialog dialog;
    dialog.setWindowTitle(tr("Edit Connection"));
    dialog.setMinimumWidth(300);

    QFormLayout* layout = new QFormLayout(&dialog);

    QComboBox* profileCombo = new QComboBox(&dialog);
    profileCombo->addItems({tr("Default Profile"), tr("Local Server")});
    layout->addRow(tr("Select Profile:"), profileCombo);

    QLineEdit* hostEdit = new QLineEdit("127.0.0.1", &dialog);
    layout->addRow(tr("Host/IP:"), hostEdit);

    QDialogButtonBox* buttonBox =
        new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel, &dialog);
    layout->addWidget(buttonBox);

    connect(buttonBox, &QDialogButtonBox::accepted, &dialog, &QDialog::accept);
    connect(buttonBox, &QDialogButtonBox::rejected, &dialog, &QDialog::reject);

    if (dialog.exec() == QDialog::Accepted)
    {
        QMessageBox::information(nullptr, tr("Success"), tr("Connection profile updated."));
    }
}

void MenuConnection::onConnectTo()
{
    QMessageBox::information(nullptr, tr("Connect"), tr("Connecting to game..."));
}

void MenuConnection::onShowDebugInfo()
{
    QMessageBox::information(nullptr, tr("Debug Info"), tr("Showing debug information."));
}

void MenuConnection::onManualMode()
{
    QMessageBox::information(nullptr, tr("Manual Mode"), tr("Switched to manual mode."));
}

void MenuConnection::onTransmitToGame()
{
    QMessageBox::information(nullptr, tr("Transmit"), tr("Transmitting data to game."));
}

void MenuConnection::onAutoClick()
{
    QMessageBox::information(nullptr, tr("Auto Click"), tr("Auto click activated."));
}
