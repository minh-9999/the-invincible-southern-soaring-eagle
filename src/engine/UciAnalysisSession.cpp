#include "UciAnalysisSession.h"

#include <QFileInfo>
#include <QRegularExpression>

UciAnalysisSession::UciAnalysisSession(QObject* parent) : QObject(parent)
{
    connect(&m_process, &QProcess::started, this,
            [this]()
            {
                m_state = State::UciHandshake;
                writeCommand(QStringLiteral("uci"));
            });
    connect(&m_process, &QProcess::readyReadStandardOutput, this,
            &UciAnalysisSession::handleStandardOutput);
    connect(&m_process, &QProcess::readyReadStandardError, this,
            [this]()
            {
                const QString text =
                    QString::fromLocal8Bit(m_process.readAllStandardError()).trimmed();
                if (!text.isEmpty())
                    emit outputLine(text);
            });
    connect(&m_process, &QProcess::errorOccurred, this,
            [this](QProcess::ProcessError) { emit failed(m_process.errorString()); });
    connect(&m_process, &QProcess::finished, this,
            [this](int, QProcess::ExitStatus)
            {
                m_state = State::Stopped;
                emit principalVariationChanged(0, {});
            });
}

UciAnalysisSession::~UciAnalysisSession()
{
    stop();
}

void UciAnalysisSession::start(const QString& program, const QString& fen, int threads, int hashMb,
                               const QVariantMap& uciOptions)
{
    const bool optionsChanged = m_threads != qBound(1, threads, 1024) ||
                                m_hashMb != qBound(1, hashMb, 65536) || m_uciOptions != uciOptions;
    m_pendingFen = fen.trimmed();
    m_threads = qBound(1, threads, 1024);
    m_hashMb = qBound(1, hashMb, 65536);
    m_uciOptions = uciOptions;

    if (m_process.state() != QProcess::NotRunning)
    {
        if (m_program != program)
        {
            stop();
        }
        else
        {
            if (optionsChanged && m_state == State::Searching)
            {
                writeCommand(QStringLiteral("stop"));
                m_applyOptionsAfterStop = true;
                m_state = State::Stopping;
            }
            else if (optionsChanged && m_state == State::Stopping)
            {
                m_applyOptionsAfterStop = true;
            }
            else if (optionsChanged && m_state != State::UciHandshake && m_state != State::Starting)
            {
                writeConfiguredOptions();
                writePendingButtonOptions();
                writeCommand(QStringLiteral("isready"));
                m_state = State::ReadyHandshake;
            }
            else
            {
                setPosition(m_pendingFen);
            }
            return;
        }
    }

    m_program = program;
    m_supportsMultiPv = false;
    m_outputBuffer.clear();
    m_state = State::Starting;
    m_process.setProgram(program);
    m_process.setWorkingDirectory(QFileInfo(program).absolutePath());
    m_process.start();
}

void UciAnalysisSession::stop()
{
    if (m_process.state() == QProcess::NotRunning)
    {
        m_state = State::Stopped;
        emit principalVariationChanged(0, {});
        return;
    }

    writeCommand(QStringLiteral("stop"));
    writeCommand(QStringLiteral("quit"));
    if (!m_process.waitForFinished(1200))
    {
        m_process.terminate();
        if (!m_process.waitForFinished(800))
            m_process.kill();
    }
    m_state = State::Stopped;
    emit principalVariationChanged(0, {});
}

void UciAnalysisSession::setPosition(const QString& fen)
{
    m_pendingFen = fen.trimmed();
    if (m_pendingFen.isEmpty() || m_state == State::Stopping)
        return;

    if (m_state == State::Searching)
    {
        writeCommand(QStringLiteral("stop"));
        m_state = State::Stopping;
    }
    else if (m_state == State::ReadyHandshake)
    {
        // The next readyok will start analysis with the latest requested position.
    }
}

void UciAnalysisSession::triggerUciButton(const QString& optionName)
{
    if (optionName.trimmed().isEmpty() || m_process.state() == QProcess::NotRunning)
        return;
    if (m_state == State::Searching)
    {
        m_pendingButtonOptions.append(optionName);
        m_applyOptionsAfterStop = true;
        writeCommand(QStringLiteral("stop"));
        m_state = State::Stopping;
    }
    else if (m_state == State::Stopping)
    {
        m_pendingButtonOptions.append(optionName);
        m_applyOptionsAfterStop = true;
    }
    else if (m_state == State::UciHandshake || m_state == State::Starting)
        m_pendingButtonOptions.append(optionName);
    else
    {
        writeCommand(QStringLiteral("setoption name %1").arg(optionName));
        writeCommand(QStringLiteral("isready"));
        m_state = State::ReadyHandshake;
    }
}

bool UciAnalysisSession::isRunning() const
{
    return m_process.state() != QProcess::NotRunning;
}

void UciAnalysisSession::handleStandardOutput()
{
    m_outputBuffer += QString::fromLocal8Bit(m_process.readAllStandardOutput());
    int newline = -1;
    while ((newline = m_outputBuffer.indexOf(QLatin1Char('\n'))) >= 0)
    {
        const QString line = m_outputBuffer.left(newline).trimmed();
        m_outputBuffer.remove(0, newline + 1);
        if (!line.isEmpty())
            handleLine(line);
    }
}

void UciAnalysisSession::handleLine(const QString& line)
{
    emit outputLine(line);
    if (m_state == State::UciHandshake &&
        line.startsWith(QLatin1String("option name MultiPV type spin"), Qt::CaseInsensitive))
        m_supportsMultiPv = true;
    if (m_state == State::Stopping && line.startsWith(QLatin1String("bestmove ")))
    {
        if (m_applyOptionsAfterStop)
        {
            m_applyOptionsAfterStop = false;
            writeConfiguredOptions();
            writePendingButtonOptions();
            writeCommand(QStringLiteral("isready"));
            m_state = State::ReadyHandshake;
        }
        else
            beginSearch();
        return;
    }
    if (m_state == State::UciHandshake && line == QLatin1String("uciok"))
    {
        writeConfiguredOptions();
        writePendingButtonOptions();
        writeCommand(QStringLiteral("isready"));
        m_state = State::ReadyHandshake;
        return;
    }
    if (m_state == State::ReadyHandshake && line == QLatin1String("readyok"))
    {
        beginSearch();
        return;
    }

    if (m_state != State::Searching || !line.startsWith(QLatin1String("info ")))
        return;

    const QStringList tokens =
        line.split(QRegularExpression(QStringLiteral("\\s+")), Qt::SkipEmptyParts);
    int multiPv = 1;
    const int multiPvIndex = tokens.indexOf(QStringLiteral("multipv"));
    if (multiPvIndex >= 0 && multiPvIndex + 1 < tokens.size())
    {
        bool ok = false;
        const int reportedPv = tokens.at(multiPvIndex + 1).toInt(&ok);
        if (ok && reportedPv > 0)
        {
            multiPv = reportedPv;
            m_supportsMultiPv = true;
        }
    }

    // Engines may split search statistics and PV across several info lines.
    // Ignore "info string", whose remaining tokens are free-form text.
    if (tokens.size() < 2 || tokens.at(1) == QLatin1String("string"))
        return;
    const int pvIndex = tokens.indexOf(QStringLiteral("pv"));
    const int fieldEnd = pvIndex >= 0 ? pvIndex : tokens.size();
    const auto fieldIndex = [&tokens, fieldEnd](const QString& key)
    {
        const int index = tokens.indexOf(key);
        return index >= 0 && index + 1 < fieldEnd ? index : -1;
    };
    const auto numberField = [&tokens, &fieldIndex](const QString& key) -> QString
    {
        const int index = fieldIndex(key);
        if (index < 0)
            return {};
        bool ok = false;
        const qint64 value = tokens.at(index + 1).toLongLong(&ok);
        return ok && value >= 0 ? QString::number(value) : QString();
    };
    InfoState& info = m_infoByPv[multiPv];
    const QString depth = numberField(QStringLiteral("depth"));
    if (!depth.isEmpty() && depth != info.depth)
    {
        info.depth = depth;
        info.score.clear();
    }
    // Some UCI engines emit "score 29" or "score: 29" instead of
    // the standard "score cp 29". Keep mate scores distinct.
    static const QRegularExpression scorePattern(
        QStringLiteral(R"((?:^|\s)score(?:\s*:\s*|\s+)(?:(cp|mate)\s+)?([+-]?\d+)(?=\s|$))"),
        QRegularExpression::CaseInsensitiveOption);
    const auto scoreMatch = scorePattern.match(tokens.mid(0, fieldEnd).join(QLatin1Char(' ')));
    if (scoreMatch.hasMatch())
    {
        bool ok = false;
        const int value = scoreMatch.captured(2).toInt(&ok);
        if (ok)
            info.score =
                scoreMatch.captured(1).compare(QLatin1String("mate"), Qt::CaseInsensitive) == 0
                    ? QStringLiteral("M%1").arg(value)
                    : QString::number(value);
    }
    const QString time = numberField(QStringLiteral("time"));
    const QString nps = numberField(QStringLiteral("nps"));
    const QString hash = numberField(QStringLiteral("hashfull"));
    if (!time.isEmpty())
        m_infoTime = QString::number(time.toDouble() / 1000.0, 'f', 1);
    if (!nps.isEmpty())
        m_infoNps = QString::number(nps.toDouble() / 1000.0, 'f', 0);
    if (!hash.isEmpty())
        m_infoHash = QString::number(qRound(hash.toDouble() / 10.0));
    if (pvIndex >= 0 && pvIndex + 1 < tokens.size())
    {
        const QStringList pv = tokens.mid(pvIndex + 1);
        emit principalVariationChanged(multiPv, pv);
        if (!info.depth.isEmpty())
            emit analysisInfo(info.depth, info.score, m_infoTime, m_infoNps, m_infoHash, pv,
                              m_supportsMultiPv ? multiPv : 0);
    }
}

void UciAnalysisSession::writeCommand(const QString& command)
{
    if (m_process.state() == QProcess::NotRunning)
        return;
    m_process.write((command + QLatin1Char('\n')).toUtf8());
}

void UciAnalysisSession::writeConfiguredOptions()
{
    for (auto it = m_uciOptions.cbegin(); it != m_uciOptions.cend(); ++it)
    {
        if (it.key().compare(QLatin1String("Threads"), Qt::CaseInsensitive) == 0 ||
            it.key().compare(QLatin1String("Hash"), Qt::CaseInsensitive) == 0)
            continue;
        writeCommand(
            QStringLiteral("setoption name %1 value %2").arg(it.key(), it.value().toString()));
    }
    writeCommand(QStringLiteral("setoption name Threads value %1").arg(m_threads));
    writeCommand(QStringLiteral("setoption name Hash value %1").arg(m_hashMb));
}

void UciAnalysisSession::writePendingButtonOptions()
{
    while (!m_pendingButtonOptions.isEmpty())
        writeCommand(QStringLiteral("setoption name %1").arg(m_pendingButtonOptions.takeFirst()));
}

void UciAnalysisSession::beginSearch()
{
    if (m_pendingFen.isEmpty() || m_process.state() == QProcess::NotRunning)
        return;
    m_infoByPv.clear();
    m_infoTime.clear();
    m_infoNps.clear();
    m_infoHash.clear();
    emit principalVariationChanged(0, {});
    writeCommand(QStringLiteral("position fen %1").arg(m_pendingFen));
    writeCommand(QStringLiteral("go infinite"));
    m_state = State::Searching;
}
