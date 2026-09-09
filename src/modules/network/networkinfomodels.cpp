#include "networkinfomodels.h"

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
    if (bitsPerSecond >= 1000LL * 1000 * 1000)
        return QStringLiteral("%1 Gbps").arg(bitsPerSecond / 1000000000.0, 0, 'f', 1);
    if (bitsPerSecond >= 1000LL * 1000)
        return QStringLiteral("%1 Mbps").arg(bitsPerSecond / 1000000.0, 0, 'f', 0);
    return QStringLiteral("%1 Kbps").arg(bitsPerSecond / 1000.0, 0, 'f', 0);
}

} // namespace

NetworkAdapterModel::NetworkAdapterModel(QObject *parent)
    : QAbstractListModel(parent)
{
}

int NetworkAdapterModel::rowCount(const QModelIndex &parent) const
{
    return parent.isValid() ? 0 : m_rows.size();
}

QVariant NetworkAdapterModel::data(const QModelIndex &index, int role) const
{
    if (!index.isValid() || index.row() < 0 || index.row() >= m_rows.size())
        return {};
    const NetworkAdapterInfo &adapter = m_rows.at(index.row());
    switch (role) {
    case IdRole: return adapter.id;
    case NameRole: return adapter.name;
    case DescriptionRole: return present(adapter.description);
    case EnabledRole: return adapter.enabled;
    case ConnectedRole: return adapter.connected;
    case StateTextRole: return stateText(adapter);
    case Ipv4AddressRole: return present(adapter.ipv4Address);
    case SubnetMaskRole: return present(adapter.subnetMask);
    case GatewayRole: return present(adapter.gateway);
    case MacAddressRole: return present(adapter.macAddress);
    case PrimaryDnsRole: return adapter.dnsServers.isEmpty() ? QStringLiteral("-")
                                                             : adapter.dnsServers.constFirst();
    case SecondaryDnsRole: return adapter.dnsServers.size() < 2 ? QStringLiteral("-")
                                                                : adapter.dnsServers.at(1);
    case LinkSpeedRole: return speedText(adapter.linkSpeed);
    case InterfaceIndexRole: return adapter.interfaceIndex;
    case DhcpTextRole:
        return !adapter.dhcpKnown ? QObject::tr("未知")
                                  : adapter.dhcpEnabled ? QObject::tr("已启用")
                                                        : QObject::tr("已关闭");
    case MetricRole: return adapter.metric;
    case TestableRole:
        return adapter.enabled && adapter.connected && !adapter.ipv4Address.isEmpty();
    default: return {};
    }
}

QHash<int, QByteArray> NetworkAdapterModel::roleNames() const
{
    return {{IdRole, "adapterId"}, {NameRole, "name"}, {DescriptionRole, "description"},
            {EnabledRole, "adapterEnabled"}, {ConnectedRole, "connected"},
            {StateTextRole, "stateText"}, {Ipv4AddressRole, "ipv4Address"},
            {SubnetMaskRole, "subnetMask"}, {GatewayRole, "gateway"},
            {MacAddressRole, "macAddress"}, {PrimaryDnsRole, "primaryDns"},
            {SecondaryDnsRole, "secondaryDns"}, {LinkSpeedRole, "linkSpeed"},
            {InterfaceIndexRole, "interfaceIndex"}, {DhcpTextRole, "dhcpText"},
            {MetricRole, "metric"}, {TestableRole, "testable"}};
}

void NetworkAdapterModel::setRows(QVector<NetworkAdapterInfo> rows)
{
    beginResetModel();
    m_rows = std::move(rows);
    endResetModel();
}

const QVector<NetworkAdapterInfo> &NetworkAdapterModel::rows() const
{
    return m_rows;
}

const NetworkAdapterInfo *NetworkAdapterModel::find(const QString &id) const
{
    for (const NetworkAdapterInfo &row : m_rows) {
        if (row.id == id)
            return &row;
    }
    return nullptr;
}

void NetworkAdapterModel::refreshTranslations()
{
    if (!m_rows.isEmpty()) {
        emit dataChanged(index(0), index(m_rows.size() - 1),
                         {StateTextRole, DhcpTextRole});
    }
}

RouteTableModel::RouteTableModel(QObject *parent)
    : QAbstractListModel(parent)
{
}

int RouteTableModel::rowCount(const QModelIndex &parent) const
{
    return parent.isValid() ? 0 : m_visibleRows.size();
}

QVariant RouteTableModel::data(const QModelIndex &index, int role) const
{
    if (!index.isValid() || index.row() < 0 || index.row() >= m_visibleRows.size())
        return {};
    const NetworkRouteInfo &route = m_visibleRows.at(index.row());
    switch (role) {
    case DestinationRole: return route.destination;
    case PrefixLengthRole: return route.prefixLength;
    case SubnetMaskRole: return route.subnetMask;
    case GatewayRole: return route.gateway.isEmpty() ? QObject::tr("在链路上") : route.gateway;
    case InterfaceIdRole: return route.interfaceId;
    case InterfaceNameRole: return present(route.interfaceName);
    case SourceAddressRole: return present(route.sourceAddress);
    case MetricRole: return route.metric;
    case TypeRole: return route.type;
    case CidrRole: return QStringLiteral("%1/%2").arg(route.destination).arg(route.prefixLength);
    default: return {};
    }
}

QHash<int, QByteArray> RouteTableModel::roleNames() const
{
    return {{DestinationRole, "destination"}, {PrefixLengthRole, "prefixLength"},
            {SubnetMaskRole, "subnetMask"}, {GatewayRole, "gateway"},
            {InterfaceIdRole, "interfaceId"}, {InterfaceNameRole, "interfaceName"},
            {SourceAddressRole, "sourceAddress"}, {MetricRole, "metric"},
            {TypeRole, "routeType"}, {CidrRole, "cidr"}};
}

void RouteTableModel::setRows(QVector<NetworkRouteInfo> rows)
{
    m_allRows = std::move(rows);
    rebuildVisibleRows();
}

void RouteTableModel::setFilter(const QString &interfaceId, const QString &searchText)
{
    const QString normalizedSearch = searchText.trimmed();
    if (m_interfaceFilter == interfaceId && m_searchText == normalizedSearch)
        return;
    m_interfaceFilter = interfaceId;
    m_searchText = normalizedSearch;
    rebuildVisibleRows();
}

const QVector<NetworkRouteInfo> &RouteTableModel::allRows() const
{
    return m_allRows;
}

void RouteTableModel::refreshTranslations()
{
    if (!m_visibleRows.isEmpty()) {
        emit dataChanged(index(0), index(m_visibleRows.size() - 1),
                         {GatewayRole});
    }
}

void RouteTableModel::rebuildVisibleRows()
{
    beginResetModel();
    m_visibleRows.clear();
    for (const NetworkRouteInfo &row : std::as_const(m_allRows)) {
        if (!m_interfaceFilter.isEmpty() && row.interfaceId != m_interfaceFilter)
            continue;
        const QString cidr = QStringLiteral("%1/%2").arg(row.destination).arg(row.prefixLength);
        if (!m_searchText.isEmpty()
            && !cidr.contains(m_searchText, Qt::CaseInsensitive)
            && !row.gateway.contains(m_searchText, Qt::CaseInsensitive)
            && !row.interfaceName.contains(m_searchText, Qt::CaseInsensitive)) {
            continue;
        }
        m_visibleRows.append(row);
    }
    endResetModel();
}

NetworkEventModel::NetworkEventModel(QObject *parent)
    : QAbstractListModel(parent)
{
}

int NetworkEventModel::rowCount(const QModelIndex &parent) const
{
    return parent.isValid() ? 0 : m_rows.size();
}

QVariant NetworkEventModel::data(const QModelIndex &index, int role) const
{
    if (!index.isValid() || index.row() < 0 || index.row() >= m_rows.size())
        return {};
    const NetworkEventInfo &event = m_rows.at(index.row());
    switch (role) {
    case TimeRole: return event.time.toString(QStringLiteral("yyyy-MM-dd HH:mm:ss"));
    case LevelRole: return event.level;
    case InterfaceNameRole: return present(event.interfaceName);
    case MessageRole: return event.message;
    default: return {};
    }
}

QHash<int, QByteArray> NetworkEventModel::roleNames() const
{
    return {{TimeRole, "time"}, {LevelRole, "level"},
            {InterfaceNameRole, "interfaceName"}, {MessageRole, "message"}};
}

void NetworkEventModel::append(const NetworkEventInfo &event)
{
    constexpr int maximumRows = 1000;
    if (m_rows.size() == maximumRows) {
        beginRemoveRows({}, 0, 0);
        m_rows.removeFirst();
        endRemoveRows();
    }
    const int row = m_rows.size();
    beginInsertRows({}, row, row);
    m_rows.append(event);
    endInsertRows();
    emit countChanged();
}

void NetworkEventModel::clear()
{
    if (m_rows.isEmpty())
        return;
    beginResetModel();
    m_rows.clear();
    endResetModel();
    emit countChanged();
}
