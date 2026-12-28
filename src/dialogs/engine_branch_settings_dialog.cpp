#include "engine_branch_settings_dialog.h"

#include <QCheckBox>
#include <QComboBox>
#include <QDebug>
#include <QDialogButtonBox>
#include <QFileInfo>
#include <QFont>
#include <QFormLayout>
#include <QFrame>
#include <QHBoxLayout>
#include <QIcon>
#include <QLabel>
#include <QLineEdit>
#include <QPushButton>
#include <QRegularExpression>
#include <QScrollArea>
#include <QSet>
#include <QSpinBox>
#include <QSplitter>
#include <QVBoxLayout>

EngineBranchSettingsDialog::EngineBranchSettingsDialog(const QString& engineName,
                                                       const QString& executablePath,
                                                       const QVariantMap& savedOptions,
                                                       QWidget* parent)
    : QDialog(parent), m_engineName(engineName), m_executablePath(executablePath),
      m_savedOptions(savedOptions)
{
    qInfo() << "[EngineInfo] Constructing dialog; engine:" << m_engineName
            << "path:" << m_executablePath;
    setWindowTitle(tr("Engine Info"));
    setWindowIcon(QIcon(QStringLiteral(":/app_icon.ico")));
    // Keep the main content pane white and leave the bottom OK/Cancel bar on the default
    // light-gray surface so the action buttons stand out like in Engine Settings.
    setStyleSheet(QStringLiteral(
        "QSplitter#engineInfoSplitter { background-color: #ffffff; }"
        "QScrollArea#engineOptionsScroll { background-color: #ffffff; border: 1px solid #a0a0a0; }"
        "QWidget#engineOptionsContent { background-color: #ffffff; }"));
    // Match the fixed-width type used by the reference Engine Info dialog.
    QFont dialogFont = font();
    dialogFont.setFamily(QStringLiteral("Courier New"));
    setFont(dialogFont);
    resize(980, 460);
    setMinimumSize(900, 400);

    auto* root = new QVBoxLayout(this);
    root->setContentsMargins(0, 0, 0, 0);
    root->setSpacing(0);
    auto* content = new QSplitter(Qt::Horizontal, this);
    content->setObjectName(QStringLiteral("engineInfoSplitter"));
    content->setChildrenCollapsible(false);
    content->setHandleWidth(4);
    content->setStyleSheet(
        QStringLiteral("QSplitter::handle:horizontal { background-color: #d43b3b; width: 10px; }"
                       "QSplitter::handle:horizontal:hover { background-color: #b82020; }"));
    content->setContentsMargins(12, 12, 12, 8);
    auto* metadataPane = new QWidget(content);
    auto* metadata = new QFormLayout(metadataPane);
    metadata->setLabelAlignment(Qt::AlignLeft | Qt::AlignVCenter);
    metadata->setFieldGrowthPolicy(QFormLayout::AllNonFixedFieldsGrow);
    metadata->setHorizontalSpacing(12);
    metadata->setVerticalSpacing(12);

    m_nameValue = new QLineEdit(m_engineName, metadataPane);
    m_nameValue->setReadOnly(true);
    m_nameValue->setCursorPosition(0);
    m_authorValue = new QLineEdit(tr("Reading engine info…"), metadataPane);
    m_authorValue->setReadOnly(true);
    m_pathValue = new QLineEdit(m_executablePath, metadataPane);
    m_pathValue->setReadOnly(true);
    m_pathValue->setCursorPosition(0);

    const QString whiteComboStyle = QStringLiteral(
        "QComboBox { background-color: #ffffff; color: #171717; }"
        "QComboBox:disabled { background-color: #ffffff; color: #171717; }"
        "QComboBox QLineEdit { background-color: #ffffff; color: #171717; }"
        "QComboBox QAbstractItemView { background-color: #ffffff; color: #171717; }");
    auto* protocolValue = new QComboBox(metadataPane);
    protocolValue->addItems({QStringLiteral("ucci"), QStringLiteral("uci")});
    protocolValue->setCurrentText(QStringLiteral("uci"));
    protocolValue->setFixedWidth(60);
    protocolValue->setStyleSheet(whiteComboStyle);
    auto* startParameters = new QLineEdit(metadataPane);
    startParameters->setReadOnly(true);

    auto* fenCommand = new QComboBox(metadataPane);
    fenCommand->addItems({QStringLiteral("position fen"), QStringLiteral("fen")});
    fenCommand->setCurrentText(QStringLiteral("position fen"));
    fenCommand->setFixedWidth(120);
    fenCommand->setStyleSheet(whiteComboStyle);

    metadata->addRow(tr("Name"), m_nameValue);
    metadata->addRow(tr("Protocol"), protocolValue);
    metadata->addRow(tr("Author"), m_authorValue);
    metadata->addRow(tr("File path"), m_pathValue);
    metadata->addRow(tr("Start parameters"), startParameters);
    metadata->addRow(tr("FEN command"), fenCommand);

    auto* optionsPane = new QWidget(content);
    auto* optionsColumn = new QVBoxLayout(optionsPane);
    optionsColumn->setContentsMargins(16, 0, 0, 0);
    optionsColumn->setSpacing(6);
    auto* optionsTitle = new QLabel(tr("Engine Options:"), optionsPane);
    optionsColumn->addWidget(optionsTitle);
    auto* optionsPanel = new QFrame(optionsPane);
    optionsPanel->setFrameShape(QFrame::NoFrame);
    auto* optionsLayout = new QVBoxLayout(optionsPanel);
    optionsLayout->setContentsMargins(0, 0, 0, 0);
    optionsLayout->setSpacing(4);
    m_optionScroll = new QScrollArea(optionsPanel);
    m_optionScroll->setObjectName(QStringLiteral("engineOptionsScroll"));
    m_optionScroll->setWidgetResizable(true);
    m_optionScroll->setFrameShape(QFrame::StyledPanel);
    m_optionScroll->setFrameShadow(QFrame::Sunken);
    m_optionScroll->setVerticalScrollBarPolicy(Qt::ScrollBarAlwaysOn);
    m_optionScroll->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    auto* optionContent = new QWidget(m_optionScroll);
    optionContent->setObjectName(QStringLiteral("engineOptionsContent"));
    auto* optionContentLayout = new QVBoxLayout(optionContent);
    optionContentLayout->setContentsMargins(8, 16, 8, 16);
    optionContentLayout->setSpacing(8);

    auto* actionRow = new QHBoxLayout;
    auto* retrieveButton = new QPushButton(tr("Retrieve"), optionContent);
    retrieveButton->setMinimumHeight(32);
    retrieveButton->setFixedWidth(80);
    auto* restoreButton = new QPushButton(tr("Restore All"), optionContent);
    restoreButton->setMinimumHeight(32);
    restoreButton->setFixedWidth(90);
    m_clearHashButton = new QPushButton(tr("Clear Hash"), optionContent);
    m_clearHashButton->setMinimumHeight(32);
    m_clearHashButton->setFixedWidth(90);
    m_clearHashButton->setVisible(false);
    const QString optionActionStyle =
        QStringLiteral("QPushButton { border: 2px solid #20b2aa; padding: 0px; }");
    retrieveButton->setStyleSheet(optionActionStyle);
    restoreButton->setStyleSheet(optionActionStyle);
    m_clearHashButton->setStyleSheet(optionActionStyle);
    actionRow->addWidget(retrieveButton);
    actionRow->setSpacing(16);
    actionRow->addWidget(restoreButton);
    actionRow->addWidget(m_clearHashButton);
    actionRow->addStretch();
    connect(m_clearHashButton, &QPushButton::clicked, this,
            [this]() { emit optionButtonRequested(QStringLiteral("Clear Hash")); });
    optionContentLayout->addLayout(actionRow);
    m_optionForm = new QFormLayout;
    m_optionForm->setFieldGrowthPolicy(QFormLayout::FieldsStayAtSizeHint);
    m_optionForm->setHorizontalSpacing(12);
    m_optionForm->setVerticalSpacing(8);
    m_optionForm->setLabelAlignment(Qt::AlignLeft | Qt::AlignVCenter);
    optionContentLayout->addLayout(m_optionForm);
    optionContentLayout->addStretch(1);
    m_optionScroll->setWidget(optionContent);
    optionsLayout->addWidget(m_optionScroll, 1);
    optionsLayout->addSpacing(8);
    m_statusLabel = new QLabel(optionsPanel);
    m_statusLabel->setWordWrap(true);
    m_statusLabel->setStyleSheet(QStringLiteral("color: #d43b3b;"));
    optionsLayout->addWidget(m_statusLabel);
    optionsLayout->addSpacing(8);

    optionsColumn->addWidget(optionsPanel, 1);
    content->addWidget(metadataPane);
    content->addWidget(optionsPane);
    content->setStretchFactor(0, 1);
    content->setStretchFactor(1, 1);
    content->setSizes({480, 480});
    root->addWidget(content, 1);
    auto* okButton = new QPushButton(tr("OK"), this);
    okButton->setDefault(true);
    okButton->setFixedWidth(80);
    okButton->setMinimumHeight(32);
    auto* cancelButton = new QPushButton(tr("Cancel"), this);
    cancelButton->setFixedWidth(80);
    cancelButton->setMinimumHeight(32);
    const QString actionButtonStyle =
        QStringLiteral("QPushButton { border: 2px solid #2196f3; padding: 0px; }");
    okButton->setStyleSheet(actionButtonStyle);
    cancelButton->setStyleSheet(actionButtonStyle);
    auto* buttonRow = new QHBoxLayout;
    buttonRow->setContentsMargins(12, 10, 12, 12);
    buttonRow->addStretch(1);
    buttonRow->addWidget(okButton);
    buttonRow->addSpacing(48);
    buttonRow->addWidget(cancelButton);
    buttonRow->addStretch(1);
    root->addLayout(buttonRow);

    connect(retrieveButton, &QPushButton::clicked, this,
            &EngineBranchSettingsDialog::retrieveOptions);
    connect(restoreButton, &QPushButton::clicked, this,
            &EngineBranchSettingsDialog::restoreDefaults);
    connect(okButton, &QPushButton::clicked, this, &QDialog::accept);
    connect(cancelButton, &QPushButton::clicked, this, &QDialog::reject);
    connect(&m_process, &QProcess::readyReadStandardOutput, this,
            &EngineBranchSettingsDialog::handleStandardOutput);
    connect(&m_process, &QProcess::started, this,
            [this]()
            {
                qInfo() << "[EngineInfo] Process started; sending UCI handshake to" << m_engineName;
                m_process.write("uci\n");
            });
    connect(&m_process, &QProcess::errorOccurred, this,
            [this](QProcess::ProcessError)
            {
                qWarning() << "[EngineInfo] Process error for" << m_engineName
                           << "error:" << m_process.errorString();
                m_statusLabel->setText(
                    tr("Could not read engine options: %1").arg(m_process.errorString()));
            });
    connect(&m_process, &QProcess::finished, this,
            [this](int exitCode, QProcess::ExitStatus exitStatus)
            {
                qInfo() << "[EngineInfo] Process finished; engine:" << m_engineName
                        << "exit code:" << exitCode
                        << "normal exit:" << (exitStatus == QProcess::NormalExit)
                        << "received uciok:" << m_receivedUciOk;
                if (!m_receivedUciOk &&
                    m_statusLabel->text().contains(QStringLiteral("Retrieving")))
                    m_statusLabel->setText(
                        tr("Engine exited before returning uciok (exit code %1).").arg(exitCode));
            });

    retrieveOptions();
}

EngineBranchSettingsDialog::~EngineBranchSettingsDialog()
{
    stopProcess();
}

QVariantMap EngineBranchSettingsDialog::optionValues() const
{
    QVariantMap values;
    for (auto it = m_options.cbegin(); it != m_options.cend(); ++it)
    {
        if (it->type == QLatin1String("button"))
            continue;
        values.insert(it.key(), controlValue(it.value()));
    }
    return values;
}

void EngineBranchSettingsDialog::retrieveOptions()
{
    qInfo() << "[EngineInfo] Starting option retrieval; engine:" << m_engineName
            << "path:" << m_executablePath;
    stopProcess();
    m_options.clear();
    m_optionOrder.clear();
    m_controls.clear();
    m_outputBuffer.clear();
    m_receivedUciOk = false;
    rebuildOptionForm();
    if (m_executablePath.trimmed().isEmpty())
    {
        qWarning() << "[EngineInfo] Cannot retrieve options: executable path is empty";
        m_statusLabel->setText(tr("This engine has no executable path."));
        return;
    }

    m_statusLabel->setText(tr("Retrieving UCI options…"));
    m_process.setProgram(m_executablePath);
    m_process.setWorkingDirectory(QFileInfo(m_executablePath).absolutePath());
    m_process.start();
    qInfo() << "[EngineInfo] QProcess start requested; state:" << m_process.state();
}

void EngineBranchSettingsDialog::handleStandardOutput()
{
    m_outputBuffer += QString::fromLocal8Bit(m_process.readAllStandardOutput());
    int newline = -1;
    while ((newline = m_outputBuffer.indexOf(QLatin1Char('\n'))) >= 0)
    {
        const QString line = m_outputBuffer.left(newline).trimmed();
        m_outputBuffer.remove(0, newline + 1);
        if (!line.isEmpty())
            handleUciLine(line);
    }
}

void EngineBranchSettingsDialog::handleUciLine(const QString& line)
{
    if (line.startsWith(QLatin1String("id name ")))
    {
        m_nameValue->setText(line.mid(8).trimmed());
        qInfo() << "[EngineInfo] UCI engine name:" << m_nameValue->text();
    }
    else if (line.startsWith(QLatin1String("id author ")))
    {
        m_authorValue->setText(line.mid(10).trimmed());
        qInfo() << "[EngineInfo] UCI engine author:" << m_authorValue->text();
    }
    else if (line.startsWith(QLatin1String("option name ")))
        parseOption(line);
    else if (line == QLatin1String("uciok"))
    {
        m_receivedUciOk = true;
        rebuildOptionForm();
        m_statusLabel->setText(tr("Retrieved %1 UCI options.").arg(m_options.size()));
        qInfo() << "[EngineInfo] UCI handshake complete; option count:" << m_options.size();
        m_process.write("quit\n");
    }
}

void EngineBranchSettingsDialog::parseOption(const QString& line)
{
    const QStringList tokens =
        line.split(QRegularExpression(QStringLiteral("\\s+")), Qt::SkipEmptyParts);
    const int typeIndex = tokens.indexOf(QStringLiteral("type"));
    if (typeIndex <= 2 || typeIndex + 1 >= tokens.size())
        return;

    UciOption option;
    option.name = tokens.mid(2, typeIndex - 2).join(QLatin1Char(' '));
    option.type = tokens.at(typeIndex + 1);
    const QSet<QString> markers = {QStringLiteral("default"), QStringLiteral("min"),
                                   QStringLiteral("max"), QStringLiteral("var")};

    for (int index = typeIndex + 2; index < tokens.size();)
    {
        const QString marker = tokens.at(index++);
        const int valueStart = index;
        while (index < tokens.size() && !markers.contains(tokens.at(index)))
            ++index;
        const QString value = tokens.mid(valueStart, index - valueStart).join(QLatin1Char(' '));
        if (marker == QLatin1String("default"))
            option.defaultValue = value;
        else if (marker == QLatin1String("min"))
            option.minimum = value.toInt();
        else if (marker == QLatin1String("max"))
            option.maximum = value.toInt();
        else if (marker == QLatin1String("var"))
            option.choices.append(value);
    }
    if (option.maximum < option.minimum)
        option.maximum = option.minimum;
    if (!m_options.contains(option.name))
        m_optionOrder.append(option.name);
    m_options.insert(option.name, option);

    if (option.name.compare(QStringLiteral("MultiPV"), Qt::CaseInsensitive) == 0)
        qInfo() << "[EngineInfo] Found MultiPV option; default:" << option.defaultValue
                << "range:" << option.minimum << "to" << option.maximum;
}

void EngineBranchSettingsDialog::rebuildOptionForm()
{
    if (!m_optionForm || !m_optionScroll)
        return;
    while (QLayoutItem* item = m_optionForm->takeAt(0))
    {
        delete item->widget();
        delete item;
    }
    m_controls.clear();

    if (m_options.isEmpty())
    {
        auto* empty = new QLabel(tr("No UCI options reported by this engine."), m_optionScroll);
        m_optionForm->addRow(empty);
        return;
    }

    // Match the reference Engine Options list order; hide Threads/Hash/Ponder which are
    // configured from the engine bar directly.
    const QSet<QString> hiddenOptions = {QStringLiteral("Threads"), QStringLiteral("Hash"),
                                         QStringLiteral("Ponder")};
    const QStringList preferredOrder = {
        QStringLiteral("Debug Log File"), QStringLiteral("NumaPolicy"),
        QStringLiteral("Clear Hash"),     QStringLiteral("MultiPV"),
        QStringLiteral("Move Overhead"),  QStringLiteral("Nodestime"),
        QStringLiteral("UCI_ShowWDL"),    QStringLiteral("EvalFile")};
    QStringList orderedOptions;
    for (const QString& name : preferredOrder)
    {
        if (m_options.contains(name))
            orderedOptions.append(name);
    }
    for (const QString& name : m_optionOrder)
    {
        if (!hiddenOptions.contains(name) && !orderedOptions.contains(name))
            orderedOptions.append(name);
    }

    if (m_clearHashButton)
        m_clearHashButton->setVisible(m_options.contains(QStringLiteral("Clear Hash")));

    for (const QString& optionName : orderedOptions)
    {
        const UciOption& option = m_options.value(optionName);
        const QString initial = m_savedOptions.contains(option.name)
                                    ? m_savedOptions.value(option.name).toString()
                                    : option.defaultValue;
        QWidget* editor = nullptr;
        if (option.type == QLatin1String("button"))
        {
            // Clear Hash is placed in the top action row alongside Retrieve / Restore All.
            if (option.name == QLatin1String("Clear Hash"))
                continue;
            auto* button = new QPushButton(option.name, m_optionScroll);
            button->setFixedWidth(qMax(100, button->sizeHint().width() + 20));
            button->setMinimumHeight(28);
            connect(button, &QPushButton::clicked, this,
                    [this, name = option.name]() { emit optionButtonRequested(name); });
            button->setToolTip(tr("Default: %1").arg(option.defaultValue));
            // Place action buttons directly on the left column without a duplicate label.
            m_optionForm->addRow(button);
            m_controls.insert(option.name, button);
            continue;
        }
        else if (option.type == QLatin1String("check"))
        {
            auto* check = new QCheckBox(tr("Enable"), m_optionScroll);
            check->setChecked(initial.compare(QStringLiteral("true"), Qt::CaseInsensitive) == 0 ||
                              initial == QLatin1String("1"));
            editor = check;
        }
        else if (option.type == QLatin1String("spin"))
        {
            auto* spin = new QSpinBox(m_optionScroll);
            spin->setRange(option.minimum, option.maximum);
            spin->setFixedWidth(100);
            bool ok = false;
            const int value = initial.toInt(&ok);
            spin->setValue(ok ? value : option.minimum);
            spin->setToolTip(tr("Default: %1  Range: %2~%3")
                                 .arg(option.defaultValue)
                                 .arg(option.minimum)
                                 .arg(option.maximum));
            m_optionForm->addRow(option.name, spin);
            m_controls.insert(option.name, spin);
            continue;
        }
        else
        {
            auto* text = new QLineEdit(initial, m_optionScroll);
            text->setFixedWidth(240);
            editor = text;
        }
        editor->setToolTip(tr("Default: %1").arg(option.defaultValue));
        m_optionForm->addRow(option.name, editor);
        m_controls.insert(option.name, editor);
    }
}

void EngineBranchSettingsDialog::restoreDefaults()
{
    for (auto it = m_options.cbegin(); it != m_options.cend(); ++it)
    {
        if (it->type == QLatin1String("button"))
            continue;
        QWidget* control = m_controls.value(it.key());
        if (!control)
            continue;
        if (auto* check = qobject_cast<QCheckBox*>(control))
            check->setChecked(
                it->defaultValue.compare(QStringLiteral("true"), Qt::CaseInsensitive) == 0);
        else if (auto* spin = qobject_cast<QSpinBox*>(control))
        {
            bool ok = false;
            const int value = it->defaultValue.toInt(&ok);
            if (ok)
                spin->setValue(value);
        }
        else if (auto* text = qobject_cast<QLineEdit*>(control))
            text->setText(it->defaultValue);
    }
}

QString EngineBranchSettingsDialog::controlValue(const UciOption& option) const
{
    QWidget* control = m_controls.value(option.name);
    if (const auto* check = qobject_cast<QCheckBox*>(control))
        return check->isChecked() ? QStringLiteral("true") : QStringLiteral("false");
    if (const auto* spin = qobject_cast<QSpinBox*>(control))
        return QString::number(spin->value());
    if (const auto* text = qobject_cast<QLineEdit*>(control))
        return text->text();
    return option.defaultValue;
}

void EngineBranchSettingsDialog::stopProcess()
{
    if (m_process.state() == QProcess::NotRunning)
        return;
    m_process.write("quit\n");
    if (!m_process.waitForFinished(500))
    {
        m_process.terminate();
        if (!m_process.waitForFinished(300))
            m_process.kill();
    }
}
