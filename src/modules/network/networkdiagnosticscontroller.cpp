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

namespace {
constexpr auto settingsGroup = "tools/network/diagnostics";
constexpr auto legacySettingsGroup = "networkDiagnostics";
constexpr int settingsSchemaVersion = 1;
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
    connect(&m_interval, &QTimer::timeout, this, &NetworkDiagnosticsController::nextPing);
    connect(&m_ping, &NetworkProbeAdapter::finished, this, [this](const QString &s, double l, const QString &r) { complete(false, s, l, r); });
    connect(&m_tcp, &NetworkProbeAdapter::finished, this, [this](const QString &s, double l, const QString &r) { complete(true, s, l, r); });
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
        m_runSummary["tcpObservedSource"] = ip;
        // Owning an observed address is not proof of the physical egress path.
        if (interfaces.size() == 1)
            m_runSummary["tcpSourceOwner"] = interfaces.constFirst();
        log(tr("[TCP] 已观测本地端点：%1").arg(ip));
        emit runSummaryChanged();
    });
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
    const auto validation = targetError(target);
    if (!validation.isEmpty()) { setError(validation); return; }
    if ((!ping && !tcp) || timeout < 100 || timeout > 30000 || (ping && (count < 1 || count > 100))
        || (tcp && (port < 1 || port > 65535))) {
        setError(tr("请选择检测类型并检查次数、超时和端口范围")); return;
    }
    const bool ipv6 = options.value("ipv6").toBool();
    const auto protocol = ipv6 ? QAbstractSocket::IPv6Protocol : QAbstractSocket::IPv4Protocol;
    const QHostAddress literal(target);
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
    m_remaining = count; m_pingPending = ping; m_tcpPending = tcp;
    ++m_runNumber;
    m_currentResults.setFilterRegularExpression(QStringLiteral("^%1$").arg(m_runNumber));
    m_runSummary = {{"number", QString::number(m_runNumber)}, {"target", target},
                    {"source", source}, {"port", port}, {"ping", ping}, {"tcp", tcp},
                    {"pingReplies", 0}, {"pingFailures", 0}, {"pingReason", QString()},
                    {"tcpStatus", tcp ? QStringLiteral("Running") : QString()},
                    {"tcpReason", QString()}, {"stopped", false}};
    const QVariantMap prediction = options.value("routePrediction").toMap();
    if (prediction.value("targetIp").toString() == target
        && prediction.value("sourceIp").toString() == source && !source.isEmpty()) {
        m_runSummary["predictedSource"] = source;
        m_runSummary["predictedInterface"] = prediction.value("interfaceName").toString();
    }
    m_state = "Running"; emit stateChanged(); emit runSummaryChanged();
    log(tr("=== 开始检测 %1；源地址：%2；超时：%3 ms ===").arg(target, source.isEmpty() ? tr("自动路由") : source).arg(timeout));
    if (tcp) {
        m_tcpRow = m_results.append("TCP", target, port, m_runNumber);
        m_tcp.start(true, target, port, timeout, source, options.value("ipv6").toBool());
    }
    if (ping) nextPing();
}
void NetworkDiagnosticsController::nextPing()
{
    if (m_state != "Running") return;
    m_pingPending = true;
    m_pingRow = m_results.append("Ping", m_options.value("target").toString(), 0, m_runNumber);
    --m_remaining;
    m_ping.start(false, m_options.value("target").toString(), 0, m_options.value("timeout").toInt(),
                 m_options.value("source").toString(), m_options.value("ipv6").toBool());
}
void NetworkDiagnosticsController::complete(bool tcp, const QString &status, double latency, const QString &reason)
{
    m_results.complete(tcp ? m_tcpRow : m_pingRow, status, latency, reason);
    log(QString("[%1] %2 %3 %4").arg(tcp ? "TCP" : "Ping", status,
        latency >= 0 ? QString::number(latency) + " ms" : "", reason));
    if (tcp) {
        m_runSummary["tcpStatus"] = status;
        m_runSummary["tcpReason"] = reason;
        m_tcpPending = false;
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
    emit runSummaryChanged();
    settle();
}
void NetworkDiagnosticsController::settle()
{
    if (m_state == "Idle" || m_pingPending || m_tcpPending || m_interval.isActive()) return;
    m_state = "Idle"; emit stateChanged(); log(tr("=== 检测结束 ==="));
}
void NetworkDiagnosticsController::stop()
{
    if (m_state != "Running") return;
    m_runSummary["stopped"] = true;
    m_state = "Stopping"; emit stateChanged(); emit runSummaryChanged();
    m_interval.stop(); m_ping.cancel(); m_tcp.cancel(); settle();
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
    emit runSummaryChanged();
}
void NetworkDiagnosticsController::clearLogs() { m_logs.clear(); emit logsChanged(); }
void NetworkDiagnosticsController::copyLogs() { QGuiApplication::clipboard()->setText(logs()); }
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
