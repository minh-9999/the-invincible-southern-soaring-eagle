#ifndef ENGINE_TOURNAMENT_DIALOG_H
#define ENGINE_TOURNAMENT_DIALOG_H

#include <QCheckBox>
#include <QComboBox>
#include <QDialog>
#include <QLineEdit>
#include <QPushButton>
#include <QRadioButton>
#include <QSpinBox>
#include <QTableWidget>

/**
 * @brief Dialog for configuring and starting an automated engine-vs-engine tournament.
 */
class EngineTournamentDialog : public QDialog
{
    Q_OBJECT

public:
    explicit EngineTournamentDialog(QWidget* parent = nullptr);

private slots:
    void onSelectDestPath();
    void onOpenDestFolder();
    void onAddEngine();
    void onRemoveEngine();
    void onMoveEngineUp();
    void onMoveEngineDown();
    void onSelectFenFile();
    void onStartTournament();

private:
    void setupUI();
    void loadAvailableEngines();

    // Destination folder
    QLineEdit* destPathEdit = nullptr;

    // Engine lists
    QTableWidget* activeEnginesTable = nullptr;
    QTableWidget* allEnginesTable = nullptr;

    // Global thinking config
    QRadioButton* timeDepthRadio = nullptr;
    QRadioButton* nodesRadio = nullptr;
    QRadioButton* matchTimeRadio = nullptr;
    QCheckBox* timeCheck = nullptr;
    QComboBox* timeCombo = nullptr;
    QCheckBox* depthCheck = nullptr;
    QComboBox* depthCombo = nullptr;
    QLineEdit* nodesEdit = nullptr;
    QLineEdit* allTimeEdit = nullptr;
    QLineEdit* byoTimeEdit = nullptr;
    QLineEdit* stepTimeEdit = nullptr;
    QLineEdit* incTimeEdit = nullptr;
    QSpinBox* threadsSpin = nullptr;
    QCheckBox* ponderCheck = nullptr;
    QComboBox* hashCombo = nullptr;
    QCheckBox* openBookCheck = nullptr;

    // Tournament options
    QCheckBox* fenFileCheck = nullptr;
    QLineEdit* fenFileEdit = nullptr;
    QPushButton* fenSelectBtn = nullptr;
    QCheckBox* chooseRandomCheck = nullptr;
    QComboBox* arrangeModeCombo = nullptr;
    QSpinBox* loopsSpin = nullptr;
    QSpinBox* multiRunSpin = nullptr;
    QComboBox* ruleCombo = nullptr;
    QCheckBox* exchangeSidesCheck = nullptr;
    QSpinBox* timeoutSpin = nullptr;
    QCheckBox* autoDrawCheck = nullptr;
    QSpinBox* autoDrawMovesSpin = nullptr;
    QSpinBox* autoDrawScoreSpin = nullptr;
    QCheckBox* autoWinCheck = nullptr;
    QSpinBox* autoWinMovesSpin = nullptr;
    QSpinBox* autoWinScoreSpin = nullptr;
    QCheckBox* watchingGameCheck = nullptr;
    QCheckBox* reloadEngineCheck = nullptr;
    QCheckBox* copyWinLostCheck = nullptr;
    QCheckBox* saveLogCheck = nullptr;
};

#endif // ENGINE_TOURNAMENT_DIALOG_H
