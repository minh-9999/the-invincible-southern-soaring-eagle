#pragma once

#include <QDialog>
#include <QMap>
#include <QProcess>
#include <QStringList>
#include <QVariantMap>

class QLabel;
class QLineEdit;
class QFormLayout;
class QScrollArea;
class QWidget;

class EngineBranchSettingsDialog final : public QDialog
{
    Q_OBJECT

public:
    EngineBranchSettingsDialog(const QString& engineName, const QString& executablePath,
                               const QVariantMap& savedOptions, QWidget* parent = nullptr);
    ~EngineBranchSettingsDialog() override;

    QVariantMap optionValues() const;

signals:
    void optionButtonRequested(const QString& optionName);

private:
    struct UciOption
    {
        QString name;
        QString type;
        QString defaultValue;
        int minimum = 0;
        int maximum = 1000000;
        QStringList choices;
    };

    void retrieveOptions();
    void handleStandardOutput();
    void handleUciLine(const QString& line);
    void parseOption(const QString& line);
    void rebuildOptionForm();
    void restoreDefaults();
    QString controlValue(const UciOption& option) const;
    void stopProcess();

    QString m_engineName;
    QString m_executablePath;
    QVariantMap m_savedOptions;
    QMap<QString, UciOption> m_options;
    QStringList m_optionOrder;
    QMap<QString, QWidget*> m_controls;
    QProcess m_process;
    QString m_outputBuffer;
    bool m_receivedUciOk = false;
    QLineEdit* m_nameValue = nullptr;
    QLineEdit* m_authorValue = nullptr;
    QLineEdit* m_pathValue = nullptr;
    QLabel* m_statusLabel = nullptr;
    QFormLayout* m_optionForm = nullptr;
    QScrollArea* m_optionScroll = nullptr;
    QPushButton* m_clearHashButton = nullptr;
};
