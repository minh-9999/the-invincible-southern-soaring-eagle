#include "../dialogs/engine_branch_settings_dialog.h"
#include "../engine/UciAnalysisSession.h"
#include "../menus/menu_view.h"
#include "../xiangqi/ChessBoardWidget.h"
#include "dock_style.h"

#include <QCheckBox>
#include <QColorDialog>
#include <QComboBox>
#include <QDebug>
#include <QDialog>
#include <QFrame>
#include <QHBoxLayout>
#include <QIcon>
#include <QIntValidator>
#include <QLabel>
#include <QMessageBox>
#include <QMouseEvent>
#include <QPlainTextEdit>
#include <QPushButton>
#include <QRegularExpression>
#include <QScrollArea>
#include <QSettings>
#include <QSignalBlocker>
#include <QSpinBox>
#include <QTimer>
#include <QToolButton>
#include <QUuid>
#include <QVBoxLayout>
#include <QVariant>
#include <memory>

void MenuView::createEngineDockWindow()
{
    if (!mMainWindow || m_engineDock)
        return;

    m_engineDock = new QDockWidget(tr("Engine"), mMainWindow);
    m_engineDock->setObjectName("EngineDock");
    m_engineDock->setMinimumSize(280, 180);
    m_engineDock->setAllowedAreas(Qt::LeftDockWidgetArea | Qt::RightDockWidgetArea |
                                  Qt::BottomDockWidgetArea);
    applyAuxiliaryDockStyle(m_engineDock);

    QWidget* content = new QWidget(m_engineDock);
    QVBoxLayout* mainLayout = new QVBoxLayout(content);
    mainLayout->setContentsMargins(15, 15, 15, 15);
    mainLayout->setSpacing(8);

    QHBoxLayout* tools = new QHBoxLayout;
    tools->setSpacing(18);
    QToolButton* addEngine = new QToolButton(content);
    addEngine->setIcon(QIcon(QStringLiteral(":/icons/engine_add.png")));
    addEngine->setIconSize(QSize(26, 26));
    addEngine->setToolTip(tr("Add an engine row"));
    QToolButton* removeEngine = new QToolButton(content);
    removeEngine->setIcon(QIcon(QStringLiteral(":/icons/engine_delete.png")));
    removeEngine->setIconSize(QSize(26, 26));
    removeEngine->setToolTip(tr("Remove the last engine row"));
    tools->addWidget(addEngine);
    tools->addWidget(removeEngine);
    tools->addStretch(1);
    // Top horizontal separator matching the divider below the toolbar icons.
    QFrame* topToolsSeparator = new QFrame(content);
    topToolsSeparator->setFrameShape(QFrame::HLine);
    topToolsSeparator->setFrameShadow(QFrame::Plain);
    topToolsSeparator->setFixedHeight(2);
    topToolsSeparator->setStyleSheet(QStringLiteral("background-color: #7a7a7a; border: none;"));
    mainLayout->addWidget(topToolsSeparator);

    mainLayout->addLayout(tools);

    // Prominent horizontal separator separating the toolbar icons from engine rows.
    QFrame* toolsSeparator = new QFrame(content);
    toolsSeparator->setFrameShape(QFrame::HLine);
    toolsSeparator->setFrameShadow(QFrame::Plain);
    toolsSeparator->setFixedHeight(2);
    toolsSeparator->setStyleSheet(QStringLiteral("background-color: #7a7a7a; border: none;"));
    mainLayout->addWidget(toolsSeparator);

    // Manage Engine persists engines only after they pass the UCI handshake.
    // Restore that list when the dock is recreated so closing/reopening the
    // Engine pane does not lose the available engine state.
    QSettings engineSettings(QStringLiteral("XiangqiApp"), QStringLiteral("Engines"));
    auto engineNames = std::make_shared<QStringList>(
        engineSettings.value(QStringLiteral("EngineNames")).toStringList());
    const QStringList colors = {QStringLiteral("#a000ff"), QStringLiteral("#0785ef"),
                                QStringLiteral("#008000")};
    auto* engineRowsScroll = new QScrollArea(content);
    engineRowsScroll->setWidgetResizable(true);
    engineRowsScroll->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    engineRowsScroll->setVerticalScrollBarPolicy(Qt::ScrollBarAsNeeded);
    auto* engineRowsContainer = new QWidget(engineRowsScroll);
    auto* engineRowsLayout = new QVBoxLayout(engineRowsContainer);
    engineRowsLayout->setContentsMargins(0, 0, 16, 0);
    engineRowsLayout->setSpacing(8);
    engineRowsLayout->addStretch(1);
    engineRowsScroll->setWidget(engineRowsContainer);
    mainLayout->addWidget(engineRowsScroll, 1);
    auto engineRows = std::make_shared<QList<QWidget*>>();
    auto addEngineRow =
        [this, engineRowsContainer, engineRowsLayout, engineRows, engineNames, colors]()
    {
        const int index = engineRows->size();
        QWidget* engineSlot = new QWidget(engineRowsContainer);
        QVBoxLayout* slotLayout = new QVBoxLayout(engineSlot);
        slotLayout->setContentsMargins(0, 0, 0, 0);
        slotLayout->setSpacing(4);

        QHBoxLayout* controls = new QHBoxLayout;
        controls->setContentsMargins(0, 0, 0, 0);
        controls->setSpacing(20);
        QCheckBox* enabled = new QCheckBox(tr("Engine"), engineSlot);
        enabled->setObjectName(QStringLiteral("engineEnabled"));
        enabled->setToolTip(tr("Enable this engine or not"));
        enabled->setChecked(false);

        QComboBox* engineChoice = new QComboBox(engineSlot);
        engineChoice->setObjectName(QStringLiteral("engineChoice"));
        engineChoice->setToolTip(tr("Select engine"));
        engineChoice->setMinimumWidth(180);
        engineChoice->setMinimumContentsLength(18);
        engineChoice->setSizeAdjustPolicy(QComboBox::AdjustToContents);
        engineChoice->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Preferred);
        engineChoice->addItems(*engineNames);
        // A row must have a usable engine selection so the settings button
        // can open Engine Info without requiring an extra selection click.
        int firstConfiguredEngine = -1;
        for (int engineIndex = 0; engineIndex < engineChoice->count(); ++engineIndex)
        {
            if (!engineChoice->itemText(engineIndex).trimmed().isEmpty())
            {
                firstConfiguredEngine = engineIndex;
                break;
            }
        }
        if (firstConfiguredEngine >= 0)
            engineChoice->setCurrentIndex(firstConfiguredEngine);
        qInfo() << "[EngineInfo] Engine row initialized; available engines:"
                << engineChoice->count() << "selected:" << engineChoice->currentText();
        if (firstConfiguredEngine < 0)
        {
            enabled->setEnabled(false);
            engineChoice->setEnabled(false);
        }
        else
            enabled->setEnabled(true);

        QComboBox* depth = new QComboBox(engineSlot);
        depth->setObjectName(QStringLiteral("engineThreads"));
        depth->addItems({QStringLiteral("1"), QStringLiteral("2"), QStringLiteral("4"),
                         QStringLiteral("8"), QStringLiteral("16"), QStringLiteral("32"),
                         QStringLiteral("64"), QStringLiteral("128"), QStringLiteral("256"),
                         QStringLiteral("512"), QStringLiteral("1024")});
        depth->setCurrentText(QStringLiteral("4"));
        depth->setEditable(true);
        depth->setInsertPolicy(QComboBox::NoInsert);
        depth->setValidator(new QIntValidator(1, 1024, depth));
        depth->setFixedWidth(70);
        depth->setToolTip(tr("Number of threads (can be input by keyboard)"));

        QComboBox* hash = new QComboBox(engineSlot);
        hash->setObjectName(QStringLiteral("engineHash"));
        hash->addItems({QStringLiteral("16"), QStringLiteral("32"), QStringLiteral("64"),
                        QStringLiteral("128"), QStringLiteral("256"), QStringLiteral("512"),
                        QStringLiteral("1024"), QStringLiteral("2048"), QStringLiteral("4096"),
                        QStringLiteral("8192"), QStringLiteral("16384"), QStringLiteral("32768"),
                        QStringLiteral("65536")});
        hash->setCurrentText(QStringLiteral("512"));
        hash->setEditable(true);
        hash->setInsertPolicy(QComboBox::NoInsert);
        hash->setValidator(new QIntValidator(1, 65536, hash));
        hash->setMinimumWidth(80);
        hash->setToolTip(tr("Size of hash table (can be input by keyboard)"));

        QPushButton* color = new QPushButton(engineSlot);
        color->setFixedSize(26, 24);
        color->setCursor(Qt::PointingHandCursor);
        color->setToolTip(tr("The color of this engine's arrow"));
        const QString engineId = QUuid::createUuid().toString(QUuid::WithoutBraces);
        const QColor defaultSlotColor(colors.at(index % colors.size()));
        auto slotColor = std::make_shared<QColor>(defaultSlotColor);
        // Horizontal separator between engine rows, synced with this engine's arrow color.
        // Also acts as a vertical drag handle to resize the engine region above it.
        QFrame* rowSeparator = nullptr;
        if (index > 0)
        {
            QWidget* prevSlot = engineRows->at(index - 1);
            struct RowResizeHandle : QFrame
            {
                QWidget* target = nullptr;
                int startY = 0;
                int startH = 0;
                bool dragging = false;
                explicit RowResizeHandle(QWidget* tgt, QWidget* parent)
                    : QFrame(parent), target(tgt)
                {
                    setCursor(Qt::SplitVCursor);
                    setFixedHeight(4);
                    setFrameShape(QFrame::HLine);
                    setFrameShadow(QFrame::Plain);
                    setToolTip(tr("Drag to resize engine panel"));
                }
                void mousePressEvent(QMouseEvent* e) override
                {
                    if (e->button() == Qt::LeftButton && target)
                    {
                        dragging = true;
                        startY = static_cast<int>(e->globalPosition().y());
                        startH = target->height();
                        e->accept();
                    }
                }
                void mouseMoveEvent(QMouseEvent* e) override
                {
                    if (dragging && target)
                    {
                        const int dy = static_cast<int>(e->globalPosition().y()) - startY;
                        const int newH = qMax(140, startH + dy);
                        target->setFixedHeight(newH);
                        e->accept();
                    }
                }
                void mouseReleaseEvent(QMouseEvent* e) override
                {
                    if (e->button() == Qt::LeftButton)
                    {
                        dragging = false;
                        e->accept();
                    }
                }
            };
            rowSeparator = new RowResizeHandle(prevSlot, engineSlot);
            rowSeparator->setStyleSheet(
                QStringLiteral("background-color: %1; border: none;").arg(slotColor->name()));
            slotLayout->insertWidget(0, rowSeparator);
            slotLayout->insertSpacing(1, 4); // Double the 4px gap between separator and Engine row
        }
        auto lastPv = std::make_shared<QMap<int, QStringList>>();
        auto uciOptionValues = std::make_shared<QVariantMap>();
        auto analysis = std::make_shared<UciAnalysisSession>();
        color->setStyleSheet(
            QStringLiteral("background:%1; border:1px solid #747474;").arg(slotColor->name()));

        QToolButton* settingsButton = new QToolButton(engineSlot);
        settingsButton->setIcon(QIcon(QStringLiteral(":/icons/engine_setting.png")));
        settingsButton->setIconSize(QSize(22, 22));
        settingsButton->setToolTip(tr("Edit this engine"));
        const auto updateEditableControls =
            [engineChoice, depth, hash, color, settingsButton](bool checked)
        {
            const bool hasSelection = !engineChoice->currentText().trimmed().isEmpty();
            engineChoice->setEnabled(checked && hasSelection);
            depth->setEnabled(checked);
            hash->setEnabled(checked);
            color->setEnabled(checked);
            settingsButton->setEnabled(checked && hasSelection);
            settingsButton->setVisible(checked);
        };
        updateEditableControls(enabled->isChecked());
        connect(enabled, &QCheckBox::toggled, engineSlot, updateEditableControls);
        controls->addWidget(enabled);
        controls->addWidget(engineChoice, 1);
        controls->addWidget(depth);

        QHBoxLayout* hashWithUnits = new QHBoxLayout;
        hashWithUnits->setContentsMargins(0, 0, 0, 0);
        hashWithUnits->setSpacing(6);
        hashWithUnits->addWidget(hash);
        auto* hashUnits = new QLabel(tr("MB"), engineSlot);
        hashUnits->setToolTip(tr("Hash"));
        hashWithUnits->addWidget(hashUnits);
        controls->addLayout(hashWithUnits);
        controls->addWidget(color);
        controls->addWidget(settingsButton);
        slotLayout->addLayout(controls);

        auto* output = new AnalysisOutput(engineSlot);
        output->setReadOnly(true);
        output->setStyleSheet(QStringLiteral(
            "QPlainTextEdit { background-color: #ffffff; border: 1.5px solid #7a7a7a; }"));
        // Let the output pane absorb the row's vertical stretch. Keeping it
        // fixed-height makes QVBoxLayout distribute spare height as a gap
        // between the engine controls and their analysis output.
        output->setMinimumHeight(76);
        output->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Expanding);
        output->document()->setMaximumBlockCount(300);
        slotLayout->addWidget(output, 2);

        // Per-engine Show Engine Log row placed directly above its log box.
        QHBoxLayout* logControls = new QHBoxLayout;
        logControls->setContentsMargins(0, 2, 0, 0);
        logControls->setSpacing(12);
        QCheckBox* showEngineLog = new QCheckBox(tr("Show Engine Log"), engineSlot);
        showEngineLog->setChecked(false);
        QLabel* maxLineLabel = new QLabel(tr("Max lines:"), engineSlot);
        QSpinBox* maxLineCount = new QSpinBox(engineSlot);
        maxLineCount->setRange(1, 1000000);
        maxLineCount->setValue(50000);
        logControls->addWidget(showEngineLog);
        logControls->addWidget(maxLineLabel);
        logControls->addWidget(maxLineCount);
        logControls->addStretch(1);
        slotLayout->addLayout(logControls);

        // Per-engine raw UCI log pane shown directly below the analysis output.
        QPlainTextEdit* engineLog = new QPlainTextEdit(engineSlot);
        engineLog->setObjectName(QStringLiteral("engineLog"));
        engineLog->setReadOnly(true);
        engineLog->setPlaceholderText(tr("Engine log..."));
        engineLog->setStyleSheet(QStringLiteral(
            "QPlainTextEdit { background-color: #ffffff; border: 1.5px solid #7a7a7a; "
            "font-family: 'Courier New', monospace; font-size: 12pt; }"));
        engineLog->setMinimumHeight(56);
        engineLog->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Expanding);
        engineLog->document()->setMaximumBlockCount(maxLineCount->value());
        engineLog->setVisible(false);
        slotLayout->addWidget(engineLog, 1);

        connect(
            showEngineLog, &QCheckBox::toggled, engineLog,
            [this, engineLog](bool checked)
            {
                if (checked)
                {
                    QDialog warnDlg(mMainWindow);
                    warnDlg.setWindowTitle(tr("Engine Log"));
                    warnDlg.setWindowFlags(Qt::Dialog | Qt::WindowCloseButtonHint);
                    auto* dlgLayout = new QVBoxLayout(&warnDlg);
                    dlgLayout->setContentsMargins(20, 18, 20, 14);
                    dlgLayout->setSpacing(16);

                    auto* msg = new QLabel(
                        tr("Caution: Show the engine log will occupy some CPU resource"), &warnDlg);
                    dlgLayout->addWidget(msg);

                    auto* okButton = new QPushButton(tr("OK"), &warnDlg);
                    okButton->setDefault(true);
                    okButton->setFixedWidth(80);
                    okButton->setMinimumHeight(32);
                    okButton->setStyleSheet(
                        QStringLiteral("QPushButton { border: 2px solid #2196f3; padding: 0px; }"));
                    auto* btnRow = new QHBoxLayout;
                    btnRow->addStretch(1);
                    btnRow->addWidget(okButton);
                    btnRow->addStretch(1);
                    dlgLayout->addLayout(btnRow);

                    connect(okButton, &QPushButton::clicked, &warnDlg, &QDialog::accept);
                    warnDlg.exec();
                }
                engineLog->setVisible(checked);
            });
        connect(maxLineCount, qOverload<int>(&QSpinBox::valueChanged), engineLog,
                [engineLog](int value) { engineLog->document()->setMaximumBlockCount(value); });

        engineRowsLayout->insertWidget(engineRowsLayout->count() - 1, engineSlot);
        engineRows->append(engineSlot);

        const auto saveArrowColor = [](const QString& name, const QColor& value)
        {
            QSettings preferences(QStringLiteral("XiangqiApp"), QStringLiteral("Preferences"));
            QVariantMap saved =
                preferences.value(QStringLiteral("engine/analysisArrowColors")).toMap();
            if (!name.isEmpty())
            {
                saved.insert(name, value.name(QColor::HexArgb));
                preferences.setValue(QStringLiteral("engine/analysisArrowColors"), saved);
            }
        };

        const auto restoreArrowColor =
            [slotColor, color, rowSeparator, defaultSlotColor](const QString& name)
        {
            QColor restored = defaultSlotColor;
            if (!name.isEmpty())
            {
                QSettings preferences(QStringLiteral("XiangqiApp"), QStringLiteral("Preferences"));
                const QVariantMap saved =
                    preferences.value(QStringLiteral("engine/analysisArrowColors")).toMap();
                const QColor stored(saved.value(name).toString());
                if (stored.isValid())
                    restored = stored;
            }
            *slotColor = restored;
            color->setStyleSheet(
                QStringLiteral("background:%1; border:1px solid #747474;").arg(slotColor->name()));
            if (rowSeparator)
                rowSeparator->setStyleSheet(
                    QStringLiteral("background-color: %1; border: none;").arg(slotColor->name()));
        };

        const auto restoreUciOptions = [uciOptionValues](const QString& name)
        {
            QVariantMap saved;
            if (!name.isEmpty())
            {
                QSettings preferences(QStringLiteral("XiangqiApp"), QStringLiteral("Preferences"));
                saved = preferences.value(QStringLiteral("engine/uciOptions"))
                            .toMap()
                            .value(name)
                            .toMap();
            }
            *uciOptionValues = saved;
        };

        const auto refreshEnginePosition = [this, analysis, enabled, engineChoice, depth, hash,
                                            engineId, lastPv, uciOptionValues, output]()
        {
            if (!enabled->isChecked() || !mChessBoard || !mChessBoard->isAnalyzeModeEnabled() ||
                engineChoice->currentText().trimmed().isEmpty())
            {
                analysis->stop();
                lastPv->clear();
                if (mChessBoard)
                    mChessBoard->clearEngineAnalysisLine(engineId);
                return;
            }

            QSettings engines(QStringLiteral("XiangqiApp"), QStringLiteral("Engines"));
            const QStringList names = engines.value(QStringLiteral("EngineNames")).toStringList();
            const QStringList paths = engines.value(QStringLiteral("EnginePaths")).toStringList();
            const int engineIndex = names.indexOf(engineChoice->currentText());
            if (engineIndex < 0 || engineIndex >= paths.size() || paths.at(engineIndex).isEmpty())
            {
                output->appendPlainText(tr("Engine executable path is not configured."));
                analysis->stop();
                if (mChessBoard)
                    mChessBoard->clearEngineAnalysisLine(engineId);
                return;
            }

            lastPv->clear();
            analysis->start(
                paths.at(engineIndex), mChessBoard ? mChessBoard->getPositionData() : QString(),
                depth->currentText().toInt(), hash->currentText().toInt(), *uciOptionValues);
        };

        connect(analysis.get(), &UciAnalysisSession::principalVariationChanged, engineSlot,
                [this, engineId, slotColor, lastPv](int multiPv, const QStringList& pv)
                {
                    if (multiPv <= 0)
                        lastPv->clear();
                    else if (pv.isEmpty())
                        lastPv->remove(multiPv);
                    else
                        lastPv->insert(multiPv, pv);
                    if (mChessBoard)
                        mChessBoard->setEngineAnalysisLines(engineId, *lastPv, *slotColor);
                });

        const QObject* statusSession = analysis.get();
        connect(analysis.get(), &UciAnalysisSession::analysisInfo, engineSlot,
                [this, statusSession, slotColor](const QString& depth, const QString& score,
                                                 const QString& time, const QString& nps,
                                                 const QString&, const QStringList& pv)
                {
                    const QString move = pv.isEmpty() ? QString() : pv.first();
                    updateAnalysisStatus(statusSession, depth, score, time, nps, move, *slotColor);
                });
        connect(analysis.get(), &QObject::destroyed, this,
                [this, statusSession]() { clearAnalysisStatus(statusSession); });

        connect(analysis.get(), &UciAnalysisSession::outputLine, engineSlot,
                [engineLog, showEngineLog](const QString& line)
                {
                    if (showEngineLog->isChecked())
                        engineLog->appendPlainText(line);
                });
        connect(
            analysis.get(), &UciAnalysisSession::outputLine, engineSlot,
            [this, output](const QString& line)
            {
                if (line.startsWith(QLatin1String("bestmove ")))
                {
                    const QString result = line.mid(9);
                    const int ponderIndex = result.indexOf(QLatin1String(" ponder "));
                    const QString rawBest = ponderIndex >= 0 ? result.left(ponderIndex) : result;
                    const QString rawPonder =
                        ponderIndex >= 0 ? result.mid(ponderIndex + 8) : QString();
                    QStringList moves{rawBest};
                    if (!rawPonder.isEmpty())
                        moves.append(rawPonder);
                    QStringList variants;
                    for (MoveNotation mode :
                         {MoveNotation::Chinese, MoveNotation::Wxf, MoveNotation::Coordinate})
                    {
                        const QStringList formatted =
                            mChessBoard ? mChessBoard->analysisLineNotation(moves, mode) : moves;
                        const QString best = formatted.value(0, rawBest);
                        QString html = QStringLiteral("<b>%1</b>&nbsp;&nbsp;%2")
                                           .arg(QObject::tr("best move:").toHtmlEscaped(),
                                                best.toHtmlEscaped());
                        if (ponderIndex >= 0)
                        {
                            const QString ponder = formatted.value(1, rawPonder);
                            html += QStringLiteral("&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;") +
                                    QStringLiteral("<b>%1</b>&nbsp;&nbsp;%2")
                                        .arg(QObject::tr("ponder:").toHtmlEscaped(),
                                             ponder.toHtmlEscaped());
                        }
                        variants.append(html);
                    }
                    output->appendResult(variants, m_moveNotation);
                }
                else if (!line.startsWith(QLatin1String("info ")))
                    output->appendPlainText(line);
            });
        connect(this, &MenuView::notationChanged, output,
                [output](MoveNotation notation) { output->setNotation(notation); });
        connect(
            analysis.get(), &UciAnalysisSession::analysisInfo, engineSlot,
            [this, output, slotColor](const QString& depth, const QString& score,
                                      const QString& time, const QString& nps, const QString& hash,
                                      const QStringList& pv, int multiPv)
            {
                const auto display = [](const QString& value)
                {
                    return value.isEmpty() ? QStringLiteral("—") : value;
                };
                const QString heading =
                    multiPv > 0
                        ? QObject::tr(
                              "Depth: %1\u00a0\u00a0\u00a0\u00a0PV: "
                              "%2\u00a0\u00a0\u00a0\u00a0Score: %3\u00a0\u00a0\u00a0\u00a0Time: "
                              "%4\u00a0\u00a0\u00a0\u00a0NPS: %5K\u00a0\u00a0\u00a0\u00a0HF: %6%")
                              .arg(depth, QString::number(multiPv), display(score), display(time),
                                   display(nps), display(hash))
                        : QObject::tr(
                              "Depth: %1\u00a0\u00a0\u00a0\u00a0Score: "
                              "%2\u00a0\u00a0\u00a0\u00a0Time: %3\u00a0\u00a0\u00a0\u00a0NPS: "
                              "%4K\u00a0\u00a0\u00a0\u00a0HF: %5%")
                              .arg(depth, display(score), display(time), display(nps),
                                   display(hash));
                output->appendHtml(QStringLiteral("<b><span style='color:%1'>%2</span></b>")
                                       .arg(slotColor->name(), heading.toHtmlEscaped()));
                const QStringList chinese =
                    mChessBoard ? mChessBoard->analysisLineNotation(pv, MoveNotation::Chinese) : pv;
                const QStringList wxf =
                    mChessBoard ? mChessBoard->analysisLineNotation(pv, MoveNotation::Wxf) : pv;
                const QStringList coordinates =
                    mChessBoard ? mChessBoard->analysisLineNotation(pv, MoveNotation::Coordinate)
                                : pv;
                output->appendVariation(chinese, wxf, coordinates, m_moveNotation);
                output->appendSeparator();
            });

        connect(analysis.get(), &UciAnalysisSession::failed, engineSlot,
                [output](const QString& message)
                { output->appendPlainText(QObject::tr("Engine process error: %1").arg(message)); });
        connect(enabled, &QCheckBox::toggled, engineSlot,
                [refreshEnginePosition](bool) { refreshEnginePosition(); });
        connect(engineChoice, &QComboBox::currentTextChanged, engineSlot,
                [refreshEnginePosition, restoreArrowColor, restoreUciOptions](const QString& name)
                {
                    restoreArrowColor(name);
                    restoreUciOptions(name);
                    refreshEnginePosition();
                });
        if (!engineChoice->currentText().trimmed().isEmpty())
        {
            restoreArrowColor(engineChoice->currentText());
            restoreUciOptions(engineChoice->currentText());
        }
        connect(depth, &QComboBox::currentTextChanged, engineSlot,
                [refreshEnginePosition](const QString&) { refreshEnginePosition(); });
        connect(hash, &QComboBox::currentTextChanged, engineSlot,
                [refreshEnginePosition](const QString&) { refreshEnginePosition(); });
        connect(mChessBoard, &ChessBoardWidget::analysisModeChanged, engineSlot,
                [refreshEnginePosition](bool) { refreshEnginePosition(); });
        connect(mChessBoard, &ChessBoardWidget::moveIndexChanged, engineSlot,
                [this, analysis, enabled](int)
                {
                    if (enabled->isChecked() && analysis->isRunning() && mChessBoard)
                        analysis->setPosition(mChessBoard->getPositionData());
                });
        connect(mChessBoard, &ChessBoardWidget::movePerformed, engineSlot,
                [this, analysis, enabled]()
                {
                    if (enabled->isChecked() && analysis->isRunning() && mChessBoard)
                        analysis->setPosition(mChessBoard->getPositionData());
                });
        connect(mChessBoard, &ChessBoardWidget::positionEdited, engineSlot,
                [this, analysis, enabled]()
                {
                    if (enabled->isChecked() && analysis->isRunning() && mChessBoard)
                        analysis->setPosition(mChessBoard->getPositionData());
                });
        connect(mChessBoard, &ChessBoardWidget::moveListChanged, engineSlot,
                [this, analysis, enabled]()
                {
                    if (enabled->isChecked() && analysis->isRunning() && mChessBoard)
                        analysis->setPosition(mChessBoard->getPositionData());
                });
        connect(
            color, &QPushButton::clicked, engineSlot,
            [this, color, rowSeparator, engineChoice, slotColor, lastPv, engineId, saveArrowColor]()
            {
                const QColor chosen = QColorDialog::getColor(*slotColor, color->window(),
                                                             tr("Engine analysis arrow color"));
                if (!chosen.isValid())
                    return;
                *slotColor = chosen;
                color->setStyleSheet(QStringLiteral("background:%1; border:1px solid #747474;")
                                         .arg(slotColor->name()));
                if (rowSeparator)
                    rowSeparator->setStyleSheet(
                        QStringLiteral("background-color: %1; border: none;")
                            .arg(slotColor->name()));
                saveArrowColor(engineChoice->currentText(), *slotColor);
                if (mChessBoard)
                    mChessBoard->setEngineAnalysisLines(engineId, *lastPv, *slotColor);
            });

        connect(
            settingsButton, &QToolButton::clicked, this,
            [this, analysis, refreshEnginePosition, engineChoice, uciOptionValues]()
            {
                const QString name = engineChoice->currentText().trimmed();
                qInfo() << "[EngineInfo] Edit button clicked; selected engine:" << name;
                if (name.isEmpty())
                {
                    qWarning() << "[EngineInfo] Dialog not opened: engine selection is empty";
                    return;
                }
                QSettings engines(QStringLiteral("XiangqiApp"), QStringLiteral("Engines"));
                const QStringList names =
                    engines.value(QStringLiteral("EngineNames")).toStringList();
                const QStringList paths =
                    engines.value(QStringLiteral("EnginePaths")).toStringList();
                const int index = names.indexOf(name);
                qInfo() << "[EngineInfo] Engine lookup; index:" << index
                        << "registered names:" << names.size()
                        << "registered paths:" << paths.size();
                if (index < 0 || index >= paths.size() || paths.at(index).isEmpty())
                {
                    qWarning() << "[EngineInfo] Dialog not opened: executable path missing for"
                               << name;
                    QMessageBox::warning(mMainWindow, tr("Engine Info"),
                                         tr("The selected engine has no executable path."));
                    return;
                }
                qInfo() << "[EngineInfo] Opening dialog for" << name
                        << "executable:" << paths.at(index);
                EngineBranchSettingsDialog dialog(name, paths.at(index), *uciOptionValues,
                                                  mMainWindow);
                connect(&dialog, &EngineBranchSettingsDialog::optionButtonRequested, &dialog,
                        [analysis](const QString& optionName)
                        { analysis->triggerUciButton(optionName); });
                const int dialogResult = dialog.exec();
                qInfo() << "[EngineInfo] Dialog closed; result:" << dialogResult;
                if (dialogResult != QDialog::Accepted)
                    return;
                *uciOptionValues = dialog.optionValues();
                qInfo() << "[EngineInfo] Applying saved options; count:" << uciOptionValues->size();
                if (uciOptionValues->contains(QStringLiteral("Threads")))
                {
                    if (auto* threads = engineChoice->parentWidget()->findChild<QComboBox*>(
                            QStringLiteral("engineThreads")))
                    {
                        const QSignalBlocker blocker(threads);
                        threads->setCurrentText(
                            uciOptionValues->value(QStringLiteral("Threads")).toString());
                    }
                }
                if (uciOptionValues->contains(QStringLiteral("Hash")))
                {
                    if (auto* hashControl = engineChoice->parentWidget()->findChild<QComboBox*>(
                            QStringLiteral("engineHash")))
                    {
                        const QSignalBlocker blocker(hashControl);
                        hashControl->setCurrentText(
                            uciOptionValues->value(QStringLiteral("Hash")).toString());
                    }
                }
                QSettings preferences(QStringLiteral("XiangqiApp"), QStringLiteral("Preferences"));
                QVariantMap saved = preferences.value(QStringLiteral("engine/uciOptions")).toMap();
                saved.insert(name, *uciOptionValues);
                preferences.setValue(QStringLiteral("engine/uciOptions"), saved);
                refreshEnginePosition();
            });
    };
    const QString rowCountKey = QStringLiteral("engine/rowCount");
    QSettings rowSettings(QStringLiteral("XiangqiApp"), QStringLiteral("Preferences"));
    const int savedRowCount = qMax(1, rowSettings.value(rowCountKey, 1).toInt());
    for (int i = 0; i < savedRowCount; ++i)
        addEngineRow();

    const auto saveRowCount = [engineRows, rowCountKey]()
    {
        QSettings settings(QStringLiteral("XiangqiApp"), QStringLiteral("Preferences"));
        settings.setValue(rowCountKey, engineRows->size());
    };
    connect(addEngine, &QToolButton::clicked, this,
            [addEngineRow, saveRowCount]()
            {
                addEngineRow();
                saveRowCount();
            });
    connect(removeEngine, &QToolButton::clicked, this,
            [engineRowsLayout, engineRows, saveRowCount]()
            {
                if (engineRows->size() <= 1)
                    return;
                QWidget* lastRow = engineRows->takeLast();
                engineRowsLayout->removeWidget(lastRow);
                lastRow->deleteLater();
                saveRowCount();
            });

    m_engineDock->setWidget(content);
    mMainWindow->addDockWidget(Qt::RightDockWidgetArea, m_engineDock);
    m_engineDock->setVisible(m_engineAction && m_engineAction->isChecked());
    // Initial dock sizes can only be applied after QMainWindow has laid out
    // its central widget and dock splitters. Doing this during construction
    // leaves the first pane sizes arbitrary and can make split handles vanish.
    QTimer::singleShot(
        0, mMainWindow,
        [this]()
        {
            if (!mMainWindow || !m_bookDock || !m_engineDock || !m_moveListDock ||
                !m_secondaryBookDock)
                return;
            // Rebuild this initial layout after the main window
            // is visible. Splitting docks while the main window
            // is still being constructed can leave them in one
            // hidden tab stack on some Qt platform styles.
            for (QDockWidget* dock :
                 {m_bookDock, m_engineDock, m_moveListDock, m_secondaryBookDock})
            {
                mMainWindow->removeDockWidget(dock);
                dock->setFloating(false);
                mMainWindow->addDockWidget(Qt::RightDockWidgetArea, dock);
            }
            mMainWindow->splitDockWidget(m_bookDock, m_engineDock, Qt::Vertical);
            mMainWindow->splitDockWidget(m_engineDock, m_moveListDock, Qt::Vertical);
            mMainWindow->splitDockWidget(m_moveListDock, m_secondaryBookDock, Qt::Vertical);
            if (m_bookAction && m_bookAction->isChecked())
                m_bookDock->show();
            else
                m_bookDock->hide();
            m_engineDock->setVisible(m_engineAction && m_engineAction->isChecked());
            m_moveListDock->setVisible(m_moveListAction && m_moveListAction->isChecked());
            m_secondaryBookDock->hide();
            mMainWindow->resizeDocks({m_bookDock, m_engineDock, m_moveListDock}, {300, 360, 460},
                                     Qt::Vertical);
            mMainWindow->resizeDocks({m_bookDock, m_engineDock, m_moveListDock}, {480, 480, 480},
                                     Qt::Horizontal);
        });

    connect(m_engineDock, &QDockWidget::visibilityChanged, this,
            [this](bool visible)
            {
                if (m_windowStateChanging)
                    return;
                if (m_engineAction && m_engineAction->isChecked() != visible)
                    m_engineAction->setChecked(visible);
            });
}
