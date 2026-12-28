#pragma once

#include <QHash>
#include <QObject>
#include <QProcess>
#include <QStringList>
#include <QVariantMap>

class UciAnalysisSession final : public QObject
{
    Q_OBJECT

public:
    explicit UciAnalysisSession(QObject* parent = nullptr);
    ~UciAnalysisSession() override;

    void start(const QString& program, const QString& fen, int threads, int hashMb,
               const QVariantMap& uciOptions = {});
    void stop();
    void setPosition(const QString& fen);
    void triggerUciButton(const QString& optionName);
    bool isRunning() const;

signals:
    void principalVariationChanged(int multiPv, const QStringList& moves);
    void outputLine(const QString& text);
    void analysisInfo(const QString& depth, const QString& score, const QString& time,
                      const QString& nps, const QString& hash, const QStringList& pv, int multiPv);
    void failed(const QString& message);

private:
    enum class State
    {
        Stopped,
        Starting,
        UciHandshake,
        ReadyHandshake,
        Searching,
        Stopping
    };

    void handleStandardOutput();
    void handleLine(const QString& line);
    void writeCommand(const QString& command);
    void writeConfiguredOptions();
    void writePendingButtonOptions();
    void beginSearch();

    struct InfoState
    {
        QString depth;
        QString score;
    };
    QHash<int, InfoState> m_infoByPv;
    bool m_supportsMultiPv = false;
    QString m_infoTime;
    QString m_infoNps;
    QString m_infoHash;
    QProcess m_process;
    State m_state = State::Stopped;
    QString m_program;
    QString m_pendingFen;
    QString m_outputBuffer;
    QVariantMap m_uciOptions;
    QStringList m_pendingButtonOptions;
    int m_threads = 1;
    int m_hashMb = 512;
    bool m_applyOptionsAfterStop = false;
};
