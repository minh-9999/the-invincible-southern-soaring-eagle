#ifndef BOOK_SETTINGS_DIALOG_H
#define BOOK_SETTINGS_DIALOG_H

#include <QCheckBox>
#include <QComboBox>
#include <QDialog>
#include <QGroupBox>
#include <QPushButton>
#include <QRadioButton>
#include <QSpinBox>
#include <QTabWidget>
#include <QTableWidget>

/**
 * @brief Dialog for configuring local and cloud opening books.
 *
 * Allows managing book files, move selection strategies (highest score/win/count,
 * random), thresholds, and cloud book lookup endpoints.
 */
class BookSettingsDialog : public QDialog
{
    Q_OBJECT

public:
    /**
     * @brief Constructs the BookSettingsDialog and loads saved settings.
     * @param parent Optional parent widget.
     */
    explicit BookSettingsDialog(QWidget* parent = nullptr);

    /** @brief Destroys the BookSettingsDialog. */
    ~BookSettingsDialog() override;

private slots:
    /** @brief Creates an empty local book file and adds it to the table. */
    void onNewEmptyBook();

    /** @brief Adds a new local opening book file to the table. */
    void onAddBook();

    /** @brief Edits the selected opening book entry. */
    void onEditBook();

    /** @brief Removes the selected opening book entry from the table. */
    void onRemoveBook();

    /** @brief Moves the selected opening book entry up in priority. */
    void onMoveUpBook();

    /** @brief Moves the selected opening book entry down in priority. */
    void onMoveDownBook();

    /** @brief Saves all book settings and closes the dialog with accept(). */
    void onSaveAndClose();

private:
    /** @brief Builds the tabbed LocalBook and CloudBook UI. */
    void setupUi();

    /** @brief Restores opening book configuration from QSettings. */
    void loadSettings();

    /** @brief Persists opening book configuration to QSettings. */
    void saveSettings();

    /** @brief Returns the shared green-border QGroupBox stylesheet. */
    QString getGreenGroupStyle() const;

    // LocalBook Tab Components
    QTableWidget* bookTable;

    QRadioButton* highestScoreRadio;
    QRadioButton* highestWinRadio;
    QRadioButton* highestCountRadio;
    QRadioButton* fullRandomRadio;

    QSpinBox* outOfStepsRedSpin;
    QSpinBox* outOfStepsBlackSpin;

    QCheckBox* scoreCheck;
    QSpinBox* scoreSpin;

    QCheckBox* winCheck;
    QSpinBox* winSpin;

    QCheckBox* countCheck;
    QSpinBox* countSpin;

    QCheckBox* scoreOrWinCheck;

    // CloudBook Tab Components
    QCheckBox* getCloudMovesCheck;
    QCheckBox* autoTakeCheck;
    QComboBox* cloudUrlCombo;
    QSpinBox* timeoutSpin;
    QCheckBox* useEndgameOnlyCheck;
    QCheckBox* autoLearnCheck;
    QCheckBox* outOfStepsSameAsLocalCheck;
    QRadioButton* bestRadio;
    QRadioButton* randomRadio;
    QRadioButton* dtcRadio;
    QRadioButton* dtmRadio;
    QRadioButton* localBookFirstRadio;
    QRadioButton* cloudBookFirstRadio;
    QCheckBox* takeCloudMoveForcefullyCheck;
};

#endif // BOOK_SETTINGS_DIALOG_H
