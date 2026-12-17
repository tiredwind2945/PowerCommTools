#pragma once

#include <QDateTime>
#include <QVariantMap>

class NetworkRunEvidence
{
public:
    static constexpr int SampleLimit = 1800;
    static constexpr int InterruptionLimit = 128;
    static constexpr int RawLogByteLimit = 256 * 1024;

    void appendSample(QVariantMap sample);
    void appendLog(QString line);
    QVariantMap trend(qint64 elapsedMs, int minutes, const QString &method) const;
    QVariantMap lastInterruption(const QString &method) const;
    QVariantMap snapshot() const;

private:
    struct Series {
        QVariantMap active;
        QList<QVariantMap> recovered;
        quint64 dropped = 0;
    };
    QList<QVariantMap> m_samples;
    QList<QPair<QString, qsizetype>> m_logs;
    qsizetype m_logBytes = 0;
    quint64 m_droppedSamples = 0;
    quint64 m_droppedLogs = 0;
    Series m_tcp;
    Series m_ping;
};
