#include "networkrunevidence.h"

#include <algorithm>

namespace {
QVariantList maps(const QList<QVariantMap> &rows)
{
    QVariantList list;
    list.reserve(rows.size());
    for (const auto &row : rows)
        list.append(row);
    return list;
}
}

void NetworkRunEvidence::appendSample(QVariantMap sample)
{
    auto &series = sample.value("method") == QStringLiteral("TCP") ? m_tcp : m_ping;
    const auto status = sample.value("status").toString();
    const auto at = sample.value("observedAtUtc");
    const QString failureCategory = sample.value("failureCategory").toString();
    const bool isObservedProbeFailure = failureCategory == QStringLiteral("timeout")
        || failureCategory == QStringLiteral("tcpRefused")
        || failureCategory == QStringLiteral("echoUnavailable");
    if (status == QStringLiteral("Failed") && isObservedProbeFailure) {
        if (series.active.isEmpty())
            series.active = {{"firstFailureUtc", at}, {"failedSamples", 0},
                             {"firstReason", sample.value("reason")}};
        series.active["lastFailureUtc"] = at;
        series.active["lastReason"] = sample.value("reason");
        series.active["lastFailureCategory"] = failureCategory;
        series.active["failedSamples"] = series.active.value("failedSamples").toInt() + 1;
    } else if (status == QStringLiteral("Success") && !series.active.isEmpty()) {
        series.active["firstSuccessUtc"] = at;
        if (series.recovered.size() >= InterruptionLimit) {
            series.recovered.removeFirst();
            ++series.dropped;
        }
        series.recovered.append(std::move(series.active));
        series.active.clear();
    }
    if (m_samples.size() >= SampleLimit) {
        m_samples.removeFirst();
        ++m_droppedSamples;
    }
    m_samples.append(std::move(sample));
}

void NetworkRunEvidence::appendLog(QString line)
{
    // Bound the retained UTF-8 content independently of UI log clearing.
    const qsizetype bytes = line.toUtf8().size() + 1;
    if (bytes > RawLogByteLimit) {
        ++m_droppedLogs;
        return;
    }
    while (m_logBytes + bytes > RawLogByteLimit) {
        m_logBytes -= m_logs.takeFirst().second;
        ++m_droppedLogs;
    }
    m_logBytes += bytes;
    m_logs.append(qMakePair(std::move(line), bytes));
}

QVariantMap NetworkRunEvidence::trend(qint64 elapsedMs, int minutes, const QString &method) const
{
    const qint64 cutoff = std::max<qint64>(0, elapsedMs - qint64(minutes) * 60000);
    int success = 0, failed = 0, measured = 0;
    double sum = 0, peak = 0;
    for (auto it = m_samples.crbegin(); it != m_samples.crend(); ++it) {
        if (it->value("elapsedMs").toLongLong() < cutoff)
            break;
        if (it->value("method") != method)
            continue;
        const auto status = it->value("status").toString();
        if (status == QStringLiteral("Failed"))
            ++failed;
        else if (status == QStringLiteral("Success")) {
            ++success;
            const auto latency = it->value("latencyMs");
            if (latency.isValid()) {
                ++measured;
                sum += latency.toDouble();
                peak = std::max(peak, latency.toDouble());
            }
        }
    }
    const int complete = success + failed;
    return {{"succeeded", success}, {"failed", failed},
            {"successPercent", complete ? QVariant(100.0 * success / complete) : QVariant()},
            {"latencySamples", measured},
            {"meanLatencyMs", measured ? QVariant(sum / measured) : QVariant()},
            {"maxLatencyMs", measured ? QVariant(peak) : QVariant()},
            {"observedDurationMs", elapsedMs - cutoff},
            {"retentionClipped", m_droppedSamples > 0 && !m_samples.isEmpty()
                 && m_samples.constFirst().value("elapsedMs").toLongLong() >= cutoff}};
}

QVariantMap NetworkRunEvidence::lastInterruption(const QString &method) const
{
    const auto &s = method == QStringLiteral("TCP") ? m_tcp : m_ping;
    return !s.active.isEmpty() ? s.active : s.recovered.value(s.recovered.size() - 1);
}

QVariantMap NetworkRunEvidence::snapshot() const
{
    const auto series = [](const Series &s) {
        return QVariantMap{{"recovered", maps(s.recovered)}, {"notObservedRecovered", s.active},
                           {"droppedRecovered", s.dropped}};
    };
    QStringList raw;
    raw.reserve(m_logs.size());
    for (const auto &line : m_logs)
        raw.append(line.first);
    return {{"samples", maps(m_samples)}, {"rawLogs", raw}, {"droppedSamples", m_droppedSamples},
            {"droppedRawLogLines", m_droppedLogs},
            {"interruptionSeries", QVariantMap{{"Ping", series(m_ping)}, {"TCP", series(m_tcp)}}}};
}
