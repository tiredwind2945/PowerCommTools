#include "networkinfocontroller.h"

#include <utility>

#include "networkdiagnostichelpers.h"

#include <QClipboard>
#include <QCoreApplication>
#include <QEvent>
#include <QGuiApplication>
#include <QHostAddress>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QSaveFile>
#include <QtConcurrentRun>

#include <algorithm>
#include <utility>

namespace {

QString present(const QString &value)
{
    return value.isEmpty() ? QStringLiteral("-") : value;
}

QString stateText(const NetworkAdapterInfo &adapter)
{
    if (!adapter.enabled)
        return QObject::tr("已禁用");
    if (!adapter.connected)
        return QObject::tr("已启用，未连接");
    return QObject::tr("已连接");
}

QString speedText(qint64 bitsPerSecond)
{
    if (bitsPerSecond <= 0)
        return QStringLiteral("-");
    if (bitsPerSecond >= 1000000000LL)
        return QStringLiteral("%1 Gbps").arg(bitsPerSecond / 1000000000.0, 0, 'f', 1);
    return QStringLiteral("%1 Mbps").arg(bitsPerSecond / 1000000.0, 0, 'f', 0);
}

QJsonObject adapterJson(const NetworkAdapterInfo &adapter)
{
    return {{QStringLiteral("id"), adapter.id},
            {QStringLiteral("name"), adapter.name},
            {QStringLiteral("description"), adapter.description},
            {QStringLiteral("enabled"), adapter.enabled},
            {QStringLiteral("connected"), adapter.connected},
            {QStringLiteral("ipv4Address"), adapter.ipv4Address},
            {QStringLiteral("subnetMask"), adapter.subnetMask},
            {QStringLiteral("gateway"), adapter.gateway},
            {QStringLiteral("macAddress"), adapter.macAddress},
            {QStringLiteral("dnsServers"), QJsonArray::fromStringList(adapter.dnsServers)},
            {QStringLiteral("linkSpeed"), static_cast<double>(adapter.linkSpeed)},
            {QStringLiteral("interfaceIndex"), adapter.interfaceIndex},
            {QStringLiteral("dhcpEnabled"), adapter.dhcpKnown
                 ? QJsonValue(adapter.dhcpEnabled) : QJsonValue(QJsonValue::Null)}};
}

QJsonObject routeJson(const NetworkRouteInfo &route)
{
    return {{QStringLiteral("destination"), route.destination},
            {QStringLiteral("prefixLength"), route.prefixLength},
            {QStringLiteral("subnetMask"), route.subnetMask},
            {QStringLiteral("gateway"), route.gateway},
            {QStringLiteral("interfaceId"), route.interfaceId},
            {QStringLiteral("interfaceName"), route.interfaceName},
            {QStringLiteral("sourceAddress"), route.sourceAddress},
            {QStringLiteral("metric"), route.metric},
            {QStringLiteral("type"), route.type}};
}

} // namespace

NetworkInfoController::NetworkInfoController(QObject *parent)
    : QObject(parent)
    , m_refreshWatcher(this)
    , m_adapters(this)
    , m_routes(this)
    , m_events(this)
{
    QCoreApplication::instance()->installEventFilter(this);
    connect(&m_refreshWatcher, &QFutureWatcher<NetworkSnapshot>::finished,
            this, [this] {
                const QString requeryTarget = std::exchange(m_pendingRouteTarget, {});
                applySnapshot(m_refreshWatcher.result());
                m_refreshing = false;
                if (!requeryTarget.isEmpty())
                    queryRoute(requeryTarget);
                emit refreshingChanged();
            });
    QMetaObject::invokeMethod(this, &NetworkInfoController::refresh, Qt::QueuedConnection);
}

bool NetworkInfoController::eventFilter(QObject *watched, QEvent *event)
{
    if (watched == QCoreApplication::instance() && event->type() == QEvent::LanguageChange) {
        m_adapters.refreshTranslations();
        m_routes.refreshTranslations();
        updateSummary();
        emit selectedAdapterChanged();
    }
    return QObject::eventFilter(watched, event);
}

bool NetworkInfoController::refreshing() const
{
    return m_refreshing;
}

QString NetworkInfoController::selectedAdapterId() const
{
    return m_selectedAdapterId;
}

void NetworkInfoController::setSelectedAdapterId(const QString &adapterId)
{
    if (m_selectedAdapterId == adapterId || !m_adapters.find(adapterId))
        return;
    m_selectedAdapterId = adapterId;
    emit selectedAdapterChanged();
}

QVariantMap NetworkInfoController::selectedAdapter() const
{
    return adapterMap(m_adapters.find(m_selectedAdapterId));
}

QVariantMap NetworkInfoController::summary() const
{
    return m_summary;
}

QVariantMap NetworkInfoController::routeQueryResult() const
{
    return m_routeQueryResult;
}

QVariantList NetworkInfoController::adapterChoices() const
{
    return m_adapterChoices;
}

QString NetworkInfoController::statusMessage() const
{
    return m_statusMessage;
}

QAbstractItemModel *NetworkInfoController::adapters()
{
    return &m_adapters;
}

QAbstractItemModel *NetworkInfoController::routes()
{
    return &m_routes;
}

QAbstractItemModel *NetworkInfoController::events()
{
    return &m_events;
}

void NetworkInfoController::refresh()
{
    if (m_refreshing)
        return;
    m_refreshing = true;
    m_statusMessage.clear();
    emit statusMessageChanged();
    m_refreshWatcher.setFuture(QtConcurrent::run([] {
        return NetworkInfoProvider().read();
    }));
    emit refreshingChanged();
}

void NetworkInfoController::setRouteFilter(const QString &interfaceId,
                                           const QString &searchText)
{
    m_routes.setFilter(interfaceId, searchText);
}

void NetworkInfoController::refreshRoute(const QString &targetIp)
{
    if (m_refreshing || QHostAddress(targetIp.trimmed()).protocol() != QAbstractSocket::IPv4Protocol)
        return;
    m_pendingRouteTarget = targetIp.trimmed();
    refresh();
}

void NetworkInfoController::queryRoute(const QString &targetIp)
{
    if (m_refreshing)
        return;
    const QString normalizedTarget = targetIp.trimmed();
    QList<NetworkDiagnostic::Ipv4RouteCandidate> candidates;
    candidates.reserve(m_routes.allRows().size());
    for (const NetworkRouteInfo &route : m_routes.allRows())
        candidates.append({route.destination, route.prefixLength, route.metric});
    const int bestIndex = NetworkDiagnostic::bestIpv4RouteIndex(normalizedTarget,
                                                                 candidates);
    const QHostAddress address(normalizedTarget);
    if (address.protocol() != QAbstractSocket::IPv4Protocol) {
        m_routeQueryResult = {{QStringLiteral("success"), false}, {QStringLiteral("targetIp"), normalizedTarget},
                              {QStringLiteral("error"), tr("请输入有效的 IPv4 地址。")}};
        emit routeQueryResultChanged();
        return;
    }
    if (bestIndex < 0) {
        m_routeQueryResult = {{QStringLiteral("success"), false}, {QStringLiteral("targetIp"), normalizedTarget},
                              {QStringLiteral("error"), tr("未找到可用路由。")}};
    } else if (m_routes.allRows().at(bestIndex).sourceAddress.isEmpty()) {
        m_routeQueryResult = {{QStringLiteral("success"), false}, {QStringLiteral("targetIp"), normalizedTarget},
                              {QStringLiteral("error"), tr("匹配到路由，但出口接口没有可用 IPv4 地址。")}};
    } else {
        const NetworkRouteInfo &best = m_routes.allRows().at(bestIndex);
        m_routeQueryResult = {
            {QStringLiteral("success"), true},
            {QStringLiteral("targetIp"), normalizedTarget},
            {QStringLiteral("matchedNetwork"),
             QStringLiteral("%1/%2").arg(best.destination).arg(best.prefixLength)},
            {QStringLiteral("gateway"), best.gateway.isEmpty() ? tr("直连") : best.gateway},
            {QStringLiteral("interfaceId"), best.interfaceId},
            {QStringLiteral("interfaceName"), present(best.interfaceName)},
            {QStringLiteral("sourceIp"), best.sourceAddress},
            {QStringLiteral("metric"), best.metric}};
        appendArpResult(best, normalizedTarget);
    }
    emit routeQueryResultChanged();
}

void NetworkInfoController::appendArpResult(const NetworkRouteInfo &route, const QString &target)
{
    const QString ip = NetworkDiagnostic::arpNeighborIp(target, route.gateway);
    m_routeQueryResult["arpIp"] = ip;
    m_routeQueryResult["routeQueriedAtUtc"] = QDateTime::currentDateTimeUtc().toString(Qt::ISODateWithMs);
    m_routeQueryResult["arpReadAtUtc"] = m_arpReadAt.toUTC().toString(Qt::ISODateWithMs);
    m_routeQueryResult["arpReadAt"] = m_arpReadAt.toString(QStringLiteral("HH:mm:ss"));
    if (ip == route.sourceAddress || QHostAddress(ip).isLoopback()) {
        m_routeQueryResult["arpState"] = tr("本机地址，无需 ARP");
        return;
    }
    if (!m_arpReadable || route.interfaceIndex <= 0) {
        m_routeQueryResult["arpState"] = tr("未能读取该出口的 ARP 缓存");
        return;
    }
    const auto *entry = NetworkDiagnostic::findArpNeighbor(m_arpEntries, route.interfaceId, ip);
    if (!entry) {
        m_routeQueryResult["arpState"] = tr("暂无缓存记录，不代表设备离线");
        return;
    }
    if (entry->mac.isEmpty()) {
        m_routeQueryResult["arpState"] = tr("有缓存记录，尚无可用 MAC");
        return;
    }
    const QString key = route.interfaceId + QLatin1Char('|') + ip;
    const QString oldMac = m_previousArpMac.value(key);
    if (!oldMac.isEmpty() && oldMac != entry->mac)
        m_routeQueryResult["arpPreviousMac"] = oldMac;
    if (!m_previousArpMac.contains(key) && m_previousArpMac.size() >= 256)
        m_previousArpMac.clear();
    m_previousArpMac.insert(key, entry->mac);
    m_routeQueryResult["arpState"] = tr("已找到缓存记录");
    m_routeQueryResult["arpMac"] = entry->mac;
}

bool NetworkInfoController::exportNetworkInfo(const QUrl &fileUrl)
{
    if (!fileUrl.isLocalFile()) {
        m_statusMessage = tr("请选择本地导出文件。");
        emit statusMessageChanged();
        return false;
    }
    QJsonArray adaptersJson;
    for (const NetworkAdapterInfo &adapter : m_adapters.rows())
        adaptersJson.append(adapterJson(adapter));
    QJsonArray routesJson;
    for (const NetworkRouteInfo &route : m_routes.allRows())
        routesJson.append(routeJson(route));
    const QJsonObject root{{QStringLiteral("generatedAt"),
                            QDateTime::currentDateTime().toString(Qt::ISODate)},
                           {QStringLiteral("summary"), QJsonObject::fromVariantMap(m_summary)},
                           {QStringLiteral("adapters"), adaptersJson},
                           {QStringLiteral("routes"), routesJson}};

    QByteArray contents;
    if (fileUrl.toLocalFile().endsWith(QStringLiteral(".txt"), Qt::CaseInsensitive)) {
        contents.append(tr("网络概览\n").toUtf8());
        for (auto iterator = m_summary.constBegin(); iterator != m_summary.constEnd(); ++iterator)
            contents.append(QStringLiteral("%1: %2\n").arg(iterator.key(), iterator.value().toString()).toUtf8());
        contents.append(tr("\n网卡\n").toUtf8());
        for (const NetworkAdapterInfo &adapter : m_adapters.rows())
            contents.append(QStringLiteral("%1 | %2 | %3 | %4 | %5\n")
                                .arg(adapter.name, stateText(adapter),
                                     present(adapter.ipv4Address), present(adapter.subnetMask),
                                     present(adapter.gateway)).toUtf8());
        contents.append(tr("\n路由\n").toUtf8());
        for (const NetworkRouteInfo &route : m_routes.allRows())
            contents.append(QStringLiteral("%1/%2 | %3 | %4 | %5 | %6\n")
                                .arg(route.destination).arg(route.prefixLength)
                                .arg(route.gateway.isEmpty() ? tr("在链路上") : route.gateway,
                                     route.interfaceName, route.sourceAddress)
                                .arg(route.metric).toUtf8());
    } else {
        contents = QJsonDocument(root).toJson(QJsonDocument::Indented);
    }

    QSaveFile file(fileUrl.toLocalFile());
    if (!file.open(QIODevice::WriteOnly) || file.write(contents) != contents.size()
        || !file.commit()) {
        m_statusMessage = tr("导出失败：%1").arg(file.errorString());
        emit statusMessageChanged();
        return false;
    }
    m_statusMessage = tr("网络信息已导出。");
    emit statusMessageChanged();
    return true;
}

void NetworkInfoController::copyText(const QString &text)
{
    if (QGuiApplication::clipboard())
        QGuiApplication::clipboard()->setText(text);
}

void NetworkInfoController::requestProbe(const QString &probeType)
{
    const NetworkAdapterInfo *adapter = m_adapters.find(m_selectedAdapterId);
    if (!adapter || !adapter->enabled || !adapter->connected
        || adapter->ipv4Address.isEmpty()) {
        m_statusMessage = tr("当前网卡不可用于测试，请选择已连接且具有 IPv4 地址的网卡。");
        emit statusMessageChanged();
        return;
    }
    emit probeRequested(probeType, adapter->id, adapter->ipv4Address);
}

void NetworkInfoController::applySnapshot(NetworkSnapshot snapshot)
{
    if (!m_routeQueryResult.isEmpty()) {
        m_routeQueryResult.clear();
        emit routeQueryResultChanged();
    }
    const QVector<NetworkAdapterInfo> previousAdapters = m_adapters.rows();
    const QVariantMap previousSummary = m_summary;
    const QString previousSelection = m_selectedAdapterId;
    m_adapters.setRows(std::move(snapshot.adapters));
    m_routes.setRows(std::move(snapshot.routes));
    m_arpReadable = snapshot.arpReadable;
    m_arpReadAt = snapshot.arpReadAt;
    m_arpEntries = std::move(snapshot.arpEntries);
    m_statusMessage = snapshot.errorMessage;

    m_adapterChoices.clear();
    m_adapterChoices.append(QVariantMap{{QStringLiteral("label"),
                                         QString::fromUtf8(QT_TR_NOOP("全部网卡"))},
                                        {QStringLiteral("value"), QString()}});
    for (const NetworkAdapterInfo &adapter : m_adapters.rows()) {
        m_adapterChoices.append(QVariantMap{{QStringLiteral("label"), adapter.name},
                                            {QStringLiteral("value"), adapter.id}});
    }

    const NetworkRouteInfo *preferredRoute = defaultRoute();
    if (m_adapters.find(previousSelection)) {
        m_selectedAdapterId = previousSelection;
    } else if (preferredRoute && m_adapters.find(preferredRoute->interfaceId)) {
        m_selectedAdapterId = preferredRoute->interfaceId;
    } else {
        auto choose = [this](auto predicate) -> QString {
            for (const NetworkAdapterInfo &adapter : m_adapters.rows()) {
                if (predicate(adapter))
                    return adapter.id;
            }
            return {};
        };
        m_selectedAdapterId = choose([](const NetworkAdapterInfo &adapter) {
            return adapter.enabled && adapter.connected && !adapter.ipv4Address.isEmpty()
                && !adapter.name.contains(QStringLiteral("WLAN"), Qt::CaseInsensitive)
                && !adapter.name.contains(QStringLiteral("Wi-Fi"), Qt::CaseInsensitive);
        });
        if (m_selectedAdapterId.isEmpty())
            m_selectedAdapterId = choose([](const NetworkAdapterInfo &adapter) {
                return adapter.enabled && adapter.connected && !adapter.ipv4Address.isEmpty();
            });
        if (m_selectedAdapterId.isEmpty() && !m_adapters.rows().isEmpty())
            m_selectedAdapterId = m_adapters.rows().constFirst().id;
    }

    updateSummary();
    appendRefreshEvents(previousAdapters, previousSummary);
    emit selectedAdapterChanged();
    emit adapterChoicesChanged();
    emit statusMessageChanged();
}

void NetworkInfoController::updateSummary()
{
    int activeCount = 0;
    for (const NetworkAdapterInfo &adapter : m_adapters.rows()) {
        if (adapter.enabled && adapter.connected && !adapter.ipv4Address.isEmpty()
            && !adapter.ipv4Address.startsWith(QStringLiteral("127.")))
            ++activeCount;
    }
    int defaultCount = 0;
    for (const NetworkRouteInfo &route : m_routes.allRows()) {
        if (route.destination == QStringLiteral("0.0.0.0") && route.prefixLength == 0)
            ++defaultCount;
    }
    const NetworkRouteInfo *route = defaultRoute();
    QString health;
    bool warning = true;
    if (!route) {
        warning = false;
        health = tr("当前系统未配置默认路由。");
    } else if (!m_adapters.find(route->interfaceId)
               || route->sourceAddress.isEmpty()) {
        health = tr("默认路由对应接口当前不可用。");
    } else if (defaultCount > 1) {
        health = tr("检测到多个默认路由，访问目标设备时可能走错网卡。");
    } else {
        warning = false;
        health = tr("未检测到明显路由冲突，基础配置正常。");
    }
    m_summary = {
        {QStringLiteral("defaultInterface"), route ? present(route->interfaceName) : QStringLiteral("-")},
        {QStringLiteral("sourceIp"), route ? present(route->sourceAddress) : QStringLiteral("-")},
        {QStringLiteral("gateway"), route ? present(route->gateway) : QStringLiteral("-")},
        {QStringLiteral("defaultRoute"), route
             ? QStringLiteral("0.0.0.0/0 → %1").arg(route->gateway.isEmpty() ? tr("在链路上") : route->gateway)
             : QStringLiteral("-")},
        {QStringLiteral("activeCount"), activeCount},
        {QStringLiteral("adapterCount"), m_adapters.rows().size()},
        {QStringLiteral("health"), health},
        {QStringLiteral("warning"), warning}};
    emit summaryChanged();
}

void NetworkInfoController::appendRefreshEvents(
    const QVector<NetworkAdapterInfo> &previousAdapters,
    const QVariantMap &previousSummary)
{
    if (previousAdapters.isEmpty()) {
        m_events.append({QDateTime::currentDateTime(), QStringLiteral("信息"), {},
                         tr("已读取 %1 张网卡和 %2 条 IPv4 路由。")
                             .arg(m_adapters.rows().size()).arg(m_routes.allRows().size())});
        return;
    }
    for (const NetworkAdapterInfo &adapter : m_adapters.rows()) {
        const auto previous = std::find_if(previousAdapters.cbegin(), previousAdapters.cend(),
                                           [&adapter](const NetworkAdapterInfo &value) {
                                               return value.id == adapter.id;
                                           });
        if (previous == previousAdapters.cend()) {
            m_events.append({QDateTime::currentDateTime(), QStringLiteral("信息"), adapter.name,
                             tr("检测到新网卡，IPv4 地址 %1。").arg(present(adapter.ipv4Address))});
        } else if (previous->connected != adapter.connected
                   || previous->ipv4Address != adapter.ipv4Address) {
            m_events.append({QDateTime::currentDateTime(),
                             adapter.connected ? QStringLiteral("信息") : QStringLiteral("警告"),
                             adapter.name,
                             tr("网络状态更新：%1，IPv4 地址 %2。")
                                 .arg(stateText(adapter), present(adapter.ipv4Address))});
        }
    }
    if (!previousSummary.isEmpty()
        && previousSummary.value(QStringLiteral("defaultRoute"))
            != m_summary.value(QStringLiteral("defaultRoute"))) {
        m_events.append({QDateTime::currentDateTime(), QStringLiteral("警告"), {},
                         tr("默认路由发生变化：%1。")
                             .arg(m_summary.value(QStringLiteral("defaultRoute")).toString())});
    }
}

const NetworkRouteInfo *NetworkInfoController::defaultRoute() const
{
    const NetworkRouteInfo *best = nullptr;
    for (const NetworkRouteInfo &route : m_routes.allRows()) {
        if (route.destination != QStringLiteral("0.0.0.0") || route.prefixLength != 0)
            continue;
        if (!best || route.metric < best->metric)
            best = &route;
    }
    return best;
}

QVariantMap NetworkInfoController::adapterMap(const NetworkAdapterInfo *adapter) const
{
    if (!adapter)
        return {};
    return {{QStringLiteral("id"), adapter->id},
            {QStringLiteral("name"), adapter->name},
            {QStringLiteral("description"), present(adapter->description)},
            {QStringLiteral("enabled"), adapter->enabled},
            {QStringLiteral("connected"), adapter->connected},
            {QStringLiteral("stateText"), stateText(*adapter)},
            {QStringLiteral("ipv4Address"), present(adapter->ipv4Address)},
            {QStringLiteral("subnetMask"), present(adapter->subnetMask)},
            {QStringLiteral("gateway"), present(adapter->gateway)},
            {QStringLiteral("macAddress"), present(adapter->macAddress)},
            {QStringLiteral("primaryDns"), adapter->dnsServers.isEmpty()
                 ? QStringLiteral("-") : adapter->dnsServers.constFirst()},
            {QStringLiteral("secondaryDns"), adapter->dnsServers.size() < 2
                 ? QStringLiteral("-") : adapter->dnsServers.at(1)},
            {QStringLiteral("linkSpeed"), speedText(adapter->linkSpeed)},
            {QStringLiteral("interfaceIndex"), adapter->interfaceIndex},
            {QStringLiteral("dhcpText"), !adapter->dhcpKnown ? tr("未知")
                 : adapter->dhcpEnabled ? tr("已启用") : tr("已关闭")},
            {QStringLiteral("testable"), adapter->enabled && adapter->connected
                 && !adapter->ipv4Address.isEmpty()}};
}
