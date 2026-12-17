#include "networkdiagnosticscontroller.h"
#include "networkdiagnostichelpers.h"
#include "settingsservice.h"
#include <QCoreApplication>
#include <QEvent>
#include <QNetworkInterface>
#include <QDateTime>
#include <QSaveFile>
#include <QGuiApplication>
#include <QClipboard>
#include <QRegularExpression>
#include <QSet>
#include <QJsonDocument>
#include <QJsonObject>
#include <QtConcurrentRun>

namespace {
constexpr auto settingsGroup = "tools/network/diagnostics";
constexpr auto legacySettingsGroup = "networkDiagnostics";
constexpr int settingsSchemaVersion = 1;
constexpr int tcpRepeatDelayMs = 5000;

QString nowUtc()
{
    return QDateTime::currentDateTimeUtc().toString(Qt::ISODateWithMs);
}

}

NetworkDiagnosticsController::NetworkDiagnosticsController(QObject *parent)
    : QObject(parent), m_results(this), m_ping(this), m_tcp(this)
{
    QCoreApplication::instance()->installEventFilter(this);
    m_currentResults.setSourceModel(&m_results);
    m_currentResults.setFilterRole(Qt::UserRole + 3);
    m_currentResults.setFilterKeyColumn(0);
    m_configuration = SettingsService::readVersionedGroup(
        QString::fromLatin1(settingsGroup), settingsSchemaVersion,
        {QString::fromLatin1(legacySettingsGroup)});
    refreshInterfaces();
    for (const auto &row : QList<QVariantList>{
             {"IEC 104", 2404, QString::fromUtf8(QT_TR_NOOP("电力远动通信"))},
             {"IEC 61850 MMS", 102, QString::fromUtf8(QT_TR_NOOP("MMS over TCP"))},
             {"Modbus TCP", 502, QString::fromUtf8(QT_TR_NOOP("工业自动化通信"))},
             {"HTTP", 80, QString::fromUtf8(QT_TR_NOOP("Web 服务"))},
             {"HTTPS", 443, QString::fromUtf8(QT_TR_NOOP("HTTPS Web 服务"))},
             {"SSH", 22, QString::fromUtf8(QT_TR_NOOP("远程登录"))}}) {
        m_presets.append(QVariantMap{{"name", row[0]}, {"port", row[1]}, {"description", row[2]}});
    }
    m_interval.setSingleShot(true);
    m_tcpInterval.setSingleShot(true);
    m_tcpInterval.setTimerType(Qt::PreciseTimer);
    connect(&m_tcpInterval, &QTimer::timeout, this, &NetworkDiagnosticsController::nextTcp);
    connect(&m_export, &QFutureWatcher<QString>::finished, this, [this] {
        const auto error = m_export.result();
        m_exporting = false;
        setError(error.isEmpty() ? tr("检测证据已导出") : tr("导出检测证据失败：%1").arg(error));
        emit exportingChanged();
    });
    connect(&m_interval, &QTimer::timeout, this, &NetworkDiagnosticsController::nextPing);
    connect(&m_ping, &NetworkProbeAdapter::finished, this,
            [this](const QString &s, double l, const QString &r, const QString &kind) { complete(false, s, l, r, kind); });
    connect(&m_tcp, &NetworkProbeAdapter::finished, this,
            [this](const QString &s, double l, const QString &r, const QString &kind) { complete(true, s, l, r, kind); });
    connect(&m_tcp, &NetworkProbeAdapter::connectedSource, this, [this](const QHostAddress &address) {
        if (m_state != "Running" || !m_tcpPending || address.isNull())
            return;
        const auto ip = address.toString();
        QStringList interfaces;
        for (const auto &iface : QNetworkInterface::allInterfaces()) {
            for (const auto &entry : iface.addressEntries()) {
                if (entry.ip().isEqual(address, QHostAddress::ConvertV4MappedToIPv4)) {
                    const auto name = iface.humanReadableName();
                    interfaces.append(name.isEmpty() ? iface.name() : name);
                    break;
                }
            }
        }
        m_observedTcpSource = {{"observedSourceIp", ip}};
        m_runSummary["tcpObservedSource"] = ip;
        m_runSummary.remove("tcpSourceOwner");
        // Owning an observed address is not proof of the physical egress path.
        if (interfaces.size() == 1) {
            m_runSummary["tcpSourceOwner"] = interfaces.constFirst();
            m_observedTcpSource["sourceAddressOwner"] = interfaces.constFirst();
        }
        log(tr("[TCP] 已观测本地端点：%1").arg(ip));
        emit runSummaryChanged();
    });
    connect(&m_ping, &NetworkProbeAdapter::resolvedAddress, this,
            [this](const QHostAddress &addr) { m_pingResolvedTarget = addr.toString(); });
    connect(&m_tcp, &NetworkProbeAdapter::resolvedAddress, this,
            [this](const QHostAddress &addr) { m_tcpResolvedTarget = addr.toString(); });
    connect(&m_ping, &NetworkProbeAdapter::log, this, [this](const QString &s) { log("[Ping] " + s); });
    connect(&m_tcp, &NetworkProbeAdapter::log, this, [this](const QString &s) { log("[TCP] " + s); });
}

bool NetworkDiagnosticsController::eventFilter(QObject *watched, QEvent *event)
{
    if (watched == QCoreApplication::instance() && event->type() == QEvent::LanguageChange)
        m_results.refreshTranslations();
    return QObject::eventFilter(watched, event);
}
NetworkDiagnosticsController::~NetworkDiagnosticsController()
{
    disconnect(&m_ping, nullptr, this, nullptr);
    disconnect(&m_tcp, nullptr, this, nullptr);
}
void NetworkDiagnosticsController::setError(const QString &message) { m_error = message; emit errorChanged(); }
QString NetworkDiagnosticsController::targetError(const QString &target) const
{
    const QString value = target.trimmed();
    if (value.isEmpty()) return tr("请输入目标 IP 或域名");
    if (!QHostAddress(value).isNull()) return {};
    if (value.size() > 253 || QRegularExpression("^[0-9.]+$").match(value).hasMatch())
        return tr("目标 IP 地址格式无效");
    QString domain = QString::fromLatin1(QUrl::toAce(value));
    if (domain.endsWith('.')) domain.chop(1);
    static const QRegularExpression label("^[A-Za-z0-9](?:[A-Za-z0-9-]{0,61}[A-Za-z0-9])?$");
    if (domain.isEmpty() || domain.size() > 253) return tr("域名格式无效");
    for (const auto &part : domain.split('.'))
        if (!label.match(part).hasMatch()) return tr("域名格式无效");
    return {};
}
void NetworkDiagnosticsController::start(const QVariantMap &options)
{
    if (m_state != "Idle") return;
    setError({});
    const QString target = options.value("target").toString().trimmed();
    const int count = options.value("count").toInt(), timeout = options.value("timeout").toInt(), port = options.value("port").toInt();
    const bool ping = options.value("ping").toBool(), tcp = options.value("tcp").toBool();
    const bool tcpRepeat = tcp && options.value("tcpRepeat").toBool();
    const auto validation = targetError(target);
    if (!validation.isEmpty()) { setError(validation); return; }
    if ((!ping && !tcp) || timeout < 100 || timeout > 30000 || (ping && (count < 1 || count > 100))
        || (tcp && (port < 1 || port > 65535))) {
        setError(tr("请选择检测类型并检查次数、超时和端口范围")); return;
    }
    const bool ipv6 = options.value("ipv6").toBool();
    const auto protocol = ipv6 ? QAbstractSocket::IPv6Protocol : QAbstractSocket::IPv4Protocol;
    const QHostAddress literal(target);
    if (tcpRepeat && literal.isNull()) {
        setError(tr("连续 TCP 检测只接受固定目标 IP，请输入 IPv4 或 IPv6 地址"));
        return;
    }
    if (!literal.isNull() && literal.protocol() != protocol) {
        setError(tr("目标与所选 IPv4 / IPv6 地址族不匹配"));
        return;
    }
    const QString source = options.value("source").toString();
    refreshInterfaces();
    if (!source.isEmpty()) {
        QSet<int> matchingInterfaces;
        for (const auto &item : m_interfaces) {
            const auto entry = item.toMap();
            if (entry.value("address").toString() == source)
                matchingInterfaces.insert(entry.value("interfaceIndex").toInt());
        }
        const QHostAddress address(source);
        if (matchingInterfaces.isEmpty() || address.protocol() != protocol) {
            setError(tr("源地址已不可用，或与检测地址族不匹配"));
            return;
        }
        // Source-address binding cannot disambiguate two NICs with the same IP.
        if (matchingInterfaces.size() > 1) {
            setError(tr("多张网卡使用同一个源 IP，无法唯一指定网卡。请检查本机地址配置。"));
            return;
        }
    }
    m_options = options; m_options["target"] = target;
    m_tcpRepeat = tcpRepeat;
    m_evidence = {};
    m_observedTcpSource.clear();
    m_runElapsed.start();
    m_captureLog = true;
    m_remaining = count; m_pingPending = ping; m_tcpPending = tcp;
    ++m_runNumber;
    m_currentResults.setFilterRegularExpression(QStringLiteral("^%1$").arg(m_runNumber));
    m_runSummary = {{"number", QString::number(m_runNumber)}, {"target", target},
                    {"startedAtUtc", nowUtc()}, {"source", source}, {"port", port},
                    {"ping", ping}, {"tcp", tcp}, {"tcpRepeat", tcpRepeat},
                    {"tcpRepeatDelayMs", tcpRepeat ? tcpRepeatDelayMs : 0},
                    {"pingContinuous", ping && options.value("continuous").toBool()},
                    {"configuredPingCount", ping ? count : 0},
                    {"timeoutMs", timeout}, {"addressFamily", ipv6 ? "IPv6" : "IPv4"},
                    {"tcpSucceeded", 0}, {"tcpFailed", 0},
                    {"pingReplies", 0}, {"pingFailures", 0}, {"pingReason", QString()},
                    {"tcpStatus", tcp ? QStringLiteral("Running") : QString()},
                    {"tcpReason", QString()}, {"stopped", false}};
    const QVariantMap prediction = options.value("routePrediction").toMap();
    if (prediction.value("targetIp").toString() == target
        && prediction.value("sourceIp").toString() == source && !source.isEmpty()) {
        m_runSummary["predictedSource"] = source;
        m_runSummary["predictedInterface"] = prediction.value("interfaceName").toString();
        m_runSummary["routePrediction"] = prediction;
    }
    m_state = "Running"; refreshTrend(); emit stateChanged(); emit runSummaryChanged();
    log(tr("=== 开始检测 %1；源地址：%2；超时：%3 ms ===").arg(target, source.isEmpty() ? tr("自动路由") : source).arg(timeout));
    if (tcp) nextTcp();
    if (ping) nextPing();
}

void NetworkDiagnosticsController::nextTcp()
{
    if (m_state != "Running") return;
    const auto source = m_options.value("source").toString();
    const auto target = m_options.value("target").toString();
    const auto port = m_options.value("port").toInt();
    m_tcpPending = true;
    m_observedTcpSource.clear();
    m_tcpResolvedTarget.clear();
    m_tcpRow = m_results.append("TCP", target, port, m_runNumber);
    if (m_tcpRepeat && !source.isEmpty()) {
        refreshInterfaces();
        QSet<int> matchingInterfaces;
        for (const auto &item : m_interfaces) {
            const auto entry = item.toMap();
            if (entry.value("address").toString() == source)
                matchingInterfaces.insert(entry.value("interfaceIndex").toInt());
        }
        if (matchingInterfaces.size() != 1) {
            // Stop rather than silently switching the selected local source.
            m_tcpRepeat = false;
            complete(true, "Failed", -1, tr("指定源地址已不可用或无法唯一对应网卡，已停止 TCP 复测"), "sourceBinding");
            return;
        }
    }
    m_tcp.start(true, target, port, m_options.value("timeout").toInt(), source,
                m_options.value("ipv6").toBool());
}
void NetworkDiagnosticsController::nextPing()
{
    if (m_state != "Running") return;
    m_pingPending = true;
    m_pingResolvedTarget.clear();
    m_pingRow = m_results.append("Ping", m_options.value("target").toString(), 0, m_runNumber);
    --m_remaining;
    m_ping.start(false, m_options.value("target").toString(), 0, m_options.value("timeout").toInt(),
                 m_options.value("source").toString(), m_options.value("ipv6").toBool());
}
void NetworkDiagnosticsController::complete(bool tcp, const QString &status, double latency,
                                            const QString &reason, const QString &failureCategory)
{
    const auto id = tcp ? m_tcpRow : m_pingRow;
    m_results.complete(id, status, latency, reason);
    QVariantMap sample{{"id", QString::number(id)}, {"method", tcp ? "TCP" : "Ping"},
                       {"status", status}, {"reason", reason}, {"failureCategory", failureCategory},
                       {"observedAtUtc", nowUtc()}, {"elapsedMs", m_runElapsed.elapsed()},
                       {"resolvedTargetIp", tcp ? m_tcpResolvedTarget : m_pingResolvedTarget}};
    if (status == "Success" && latency >= 0)
        sample["latencyMs"] = latency;
    if (tcp && status == "Success")
        sample.insert(m_observedTcpSource);
    m_evidence.appendSample(std::move(sample));
    log(QString("[%1] %2 %3 %4").arg(tcp ? "TCP" : "Ping", status,
        latency >= 0 ? QString::number(latency) + " ms" : "", reason));
    if (tcp) {
        m_runSummary["tcpStatus"] = status;
        m_runSummary["tcpReason"] = reason;
        m_tcpPending = false;
        const QString key = status == "Success" ? "tcpSucceeded"
                         : status == "Failed" ? "tcpFailed" : QString();
        if (!key.isEmpty())
            m_runSummary[key] = m_runSummary.value(key).toInt() + 1;
        if (m_state == "Running" && m_tcpRepeat)
            m_tcpInterval.start(tcpRepeatDelayMs);
    } else {
        // Failed probes may include DNS/permission failures, so do not label
        // the failure ratio as on-wire packet loss.
        if (status == "Success") {
            m_runSummary["pingReplies"] = m_runSummary.value("pingReplies").toInt() + 1;
        } else if (status == "Failed") {
            m_runSummary["pingFailures"] = m_runSummary.value("pingFailures").toInt() + 1;
            m_runSummary["pingReason"] = reason;
        }
        m_pingPending = false;
        if (m_state == "Running" && (m_remaining > 0 || m_options.value("continuous").toBool()))
            m_interval.start(1000);
    }
    refreshTrend();
    emit runSummaryChanged();
    settle();
}

void NetworkDiagnosticsController::refreshTrend()
{
    const auto elapsed = m_runElapsed.elapsed();
    QVariantMap trends;
    for (const auto &method : {QStringLiteral("Ping"), QStringLiteral("TCP")}) {
        if (!m_runSummary.value(method == QStringLiteral("TCP") ? "tcp" : "ping").toBool())
            continue;
        trends[method] = QVariantMap{{"5", m_evidence.trend(elapsed, 5, method)},
                                      {"15", m_evidence.trend(elapsed, 15, method)},
                                      {"lastInterruption", m_evidence.lastInterruption(method)}};
    }
    m_runSummary["trends"] = trends;
    m_runSummary["trendAsOfUtc"] = nowUtc();
}

void NetworkDiagnosticsController::settle()
{
    if (m_state == "Idle" || m_pingPending || m_tcpPending
        || m_interval.isActive() || m_tcpInterval.isActive()) return;
    refreshTrend();
    m_runSummary["endedAtUtc"] = nowUtc();
    log(tr("=== 检测结束 ==="));
    m_captureLog = false;
    m_state = "Idle";
    emit stateChanged();
    emit runSummaryChanged();
}
void NetworkDiagnosticsController::stop()
{
    if (m_state != "Running") return;
    m_runSummary["stopped"] = true;
    m_state = "Stopping"; emit stateChanged(); emit runSummaryChanged();
    m_interval.stop(); m_tcpInterval.stop(); m_ping.cancel(); m_tcp.cancel(); settle();
}
void NetworkDiagnosticsController::refreshInterfaces()
{
    QVariantList interfaces = {QVariantMap{
        {"label", QString::fromUtf8(QT_TR_NOOP("自动选择（默认路由）"))},
        {"address", ""}}};
    for (const auto &iface : QNetworkInterface::allInterfaces()) {
        if (!iface.flags().testFlag(QNetworkInterface::IsUp) || !iface.flags().testFlag(QNetworkInterface::IsRunning)) continue;
        for (const auto &entry : iface.addressEntries()) {
            if (entry.ip().isNull()) continue;
            const QString address = entry.ip().toString();
            const QString name = iface.humanReadableName();
            interfaces.append(QVariantMap{
                {"label", (name.isEmpty() ? iface.name() : name) + " · " + address},
                {"address", address}, {"interfaceIndex", iface.index()}});
        }
    }
    if (interfaces != m_interfaces) { m_interfaces = interfaces; emit interfacesChanged(); }
}
void NetworkDiagnosticsController::log(const QString &message)
{
    for (const auto &line : message.left(32768).split('\n')) {
        m_logs.append(QDateTime::currentDateTime().toString("[yyyy-MM-dd HH:mm:ss] ") + line);
        if (m_captureLog)
            m_evidence.appendLog('[' + nowUtc() + "] " + line);
    }
    while (m_logs.size() > 5000) m_logs.removeFirst();
    emit logsChanged();
}
void NetworkDiagnosticsController::clearResults()
{
    if (m_state != "Idle")
        return;
    m_results.clear();
    m_runSummary.clear();
    m_evidence = {};
    emit runSummaryChanged();
}
void NetworkDiagnosticsController::clearLogs() { m_logs.clear(); emit logsChanged(); }
void NetworkDiagnosticsController::copyLogs() { QGuiApplication::clipboard()->setText(logs()); }
void NetworkDiagnosticsController::saveEvidence(const QUrl &url)
{
    if (exporting() || m_runSummary.isEmpty() || m_state != "Idle")
        return;
    if (!url.isLocalFile()) {
        setError(tr("请选择本地证据文件"));
        return;
    }
    auto evidence = m_evidence.snapshot();
    evidence["schema"] = QStringLiteral("powercommtools.network-evidence.v1");
    evidence["run"] = m_runSummary;
    evidence["exportedAtUtc"] = nowUtc();
    evidence["limits"] = QVariantMap{{"samples", NetworkRunEvidence::SampleLimit},
                                     {"rawLogUtf8Bytes", NetworkRunEvidence::RawLogByteLimit},
                                     {"recoveredIntervalsPerMethod", NetworkRunEvidence::InterruptionLimit}};
    evidence["notes"] = QStringList{
        tr("只导出最近一次检测批次。原始日志为应用检测日志，不是抓包。"),
        tr("TCP 只验证端口能否建立连接，不验证应用协议或实际物理出口。"),
        tr("路由是检测前的预测；TCP 源 IP 是成功套接字的本地地址。"),
        tr("探测失败区间从首次超时、拒绝或 Echo 不可达样本到首次成功。DNS、本机、绑定及未分类失败不计入区间；实际故障起止时间未知。"),
        tr("趋势的成功率分母只含成功和失败；平均/最高延迟只计有延时值的成功样本。")
    };
    m_exporting = true;
    m_export.setFuture(QtConcurrent::run([path = url.toLocalFile(), evidence = std::move(evidence)] {
        const auto bytes = QJsonDocument(QJsonObject::fromVariantMap(evidence)).toJson();
        QSaveFile file(path);
        if (!file.open(QIODevice::WriteOnly) || file.write(bytes) != bytes.size() || !file.commit())
            return file.errorString();
        return QString{};
    }));
    emit exportingChanged();
}

void NetworkDiagnosticsController::saveLogs(const QUrl &url)
{
    if (!url.isLocalFile()) { setError(tr("请选择本地日志文件")); return; }
    QSaveFile file(url.toLocalFile());
    const auto bytes = logs().toUtf8();
    if (!file.open(QIODevice::WriteOnly) || file.write(bytes) != bytes.size() || !file.commit())
        setError(tr("日志保存失败：%1").arg(file.errorString()));
    else setError(tr("日志已保存"));
}
void NetworkDiagnosticsController::saveConfiguration(const QVariantMap &options)
{
    if (SettingsService::writeVersionedGroup(
            QString::fromLatin1(settingsGroup), settingsSchemaVersion, options)) {
        setError(tr("配置已保存"));
    } else {
        setError(tr("配置保存失败，请检查当前用户的配置写入权限。"));
    }
}
void NetworkDiagnosticsController::addPreset(const QString &name, int port)
{
    if (name.trimmed().isEmpty() || port < 1 || port > 65535 || m_presets.size() >= 100) {
        setError(tr("预设名称或端口无效，最多支持 100 项")); return;
    }
    m_presets.append(QVariantMap{{"name", name.trimmed()}, {"port", port},
        {"description", QString::fromUtf8(QT_TR_NOOP("自定义协议"))}});
    emit presetsChanged();
}
