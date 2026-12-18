#include "networkinfoprovider.h"

#include "networkdiagnostichelpers.h"

#include <QAbstractSocket>
#include <QFile>
#include <QHostAddress>
#include <QNetworkAddressEntry>
#include <QNetworkInterface>

#include <algorithm>

#ifdef Q_OS_WIN
#  ifndef WIN32_LEAN_AND_MEAN
#    define WIN32_LEAN_AND_MEAN
#  endif
#  include <winsock2.h>
// Include the socket address definitions before iphlpapi.h reads netioapi.h.
#  include <ws2tcpip.h>
#  include <windows.h>
#  include <iphlpapi.h>
#endif

namespace {

int prefixLength(const QString &maskText)
{
    bool ok = false;
    quint32 mask = QHostAddress(maskText).toIPv4Address(&ok);
    if (!ok)
        return 0;
    int prefix = 0;
    bool zeroSeen = false;
    for (int bit = 31; bit >= 0; --bit) {
        const bool one = (mask & (1U << bit)) != 0;
        if (zeroSeen && one)
            return 0;
        if (one)
            ++prefix;
        else
            zeroSeen = true;
    }
    return prefix;
}

QString routeType(const QString &destination, int prefix, const QString &gateway,
                  bool systemRoute)
{
    if (destination == QStringLiteral("0.0.0.0") && prefix == 0)
        return QObject::tr("默认路由");
    if (gateway.isEmpty())
        return QObject::tr("直连");
    return systemRoute ? QObject::tr("系统") : QObject::tr("静态");
}

QString adapterName(const QNetworkInterface &networkInterface)
{
    const QString readable = networkInterface.humanReadableName();
    return readable.isEmpty() ? networkInterface.name() : readable;
}

NetworkAdapterInfo adapterFromQt(const QNetworkInterface &networkInterface)
{
    NetworkAdapterInfo adapter;
    adapter.id = QString::number(networkInterface.index());
    adapter.systemName = networkInterface.name();
    adapter.name = adapterName(networkInterface);
    adapter.description = adapter.name;
    adapter.interfaceIndex = networkInterface.index();
    adapter.enabled = networkInterface.flags().testFlag(QNetworkInterface::IsUp);
    adapter.connected = networkInterface.flags().testFlag(QNetworkInterface::IsRunning);
    adapter.macAddress = networkInterface.hardwareAddress();
    for (const QNetworkAddressEntry &entry : networkInterface.addressEntries()) {
        if (entry.ip().protocol() != QAbstractSocket::IPv4Protocol)
            continue;
        if (adapter.ipv4Address.isEmpty()
            || (adapter.ipv4Address.startsWith(QStringLiteral("169.254."))
                && !entry.ip().toString().startsWith(QStringLiteral("169.254.")))) {
            adapter.ipv4Address = entry.ip().toString();
            adapter.subnetMask = entry.netmask().toString();
        }
    }
    return adapter;
}

NetworkAdapterInfo *findAdapter(QVector<NetworkAdapterInfo> &adapters, int interfaceIndex)
{
    for (NetworkAdapterInfo &adapter : adapters) {
        if (adapter.interfaceIndex == interfaceIndex)
            return &adapter;
    }
    return nullptr;
}

QString sourceAddressFor(const QVector<NetworkAdapterInfo> &adapters, int interfaceIndex)
{
    for (const NetworkAdapterInfo &adapter : adapters) {
        if (adapter.interfaceIndex == interfaceIndex)
            return adapter.ipv4Address;
    }
    return {};
}

QString interfaceNameFor(const QVector<NetworkAdapterInfo> &adapters, int interfaceIndex)
{
    for (const NetworkAdapterInfo &adapter : adapters) {
        if (adapter.interfaceIndex == interfaceIndex)
            return adapter.name;
    }
    return {};
}

#ifdef Q_OS_WIN
QString ipv4FromDword(DWORD value)
{
    return QHostAddress(ntohl(value)).toString();
}

QString ipv4FromSockaddr(const SOCKADDR *address)
{
    if (!address || address->sa_family != AF_INET)
        return {};
    const auto *ipv4 = reinterpret_cast<const SOCKADDR_IN *>(address);
    return QHostAddress(ntohl(ipv4->sin_addr.S_un.S_addr)).toString();
}

void enrichWindowsAdapters(QVector<NetworkAdapterInfo> &adapters, QString &errorMessage)
{
    ULONG size = 16 * 1024;
    QByteArray storage(static_cast<qsizetype>(size), Qt::Uninitialized);
    auto *addresses = reinterpret_cast<PIP_ADAPTER_ADDRESSES>(storage.data());
    ULONG result = GetAdaptersAddresses(AF_INET,
                                        GAA_FLAG_INCLUDE_PREFIX | GAA_FLAG_INCLUDE_GATEWAYS,
                                        nullptr, addresses, &size);
    if (result == ERROR_BUFFER_OVERFLOW) {
        storage.resize(static_cast<qsizetype>(size));
        addresses = reinterpret_cast<PIP_ADAPTER_ADDRESSES>(storage.data());
        result = GetAdaptersAddresses(AF_INET,
                                      GAA_FLAG_INCLUDE_PREFIX | GAA_FLAG_INCLUDE_GATEWAYS,
                                      nullptr, addresses, &size);
    }
    if (result != NO_ERROR) {
        errorMessage = QObject::tr("部分网卡详细信息读取失败（错误码 %1）。").arg(result);
        return;
    }

    for (PIP_ADAPTER_ADDRESSES current = addresses; current; current = current->Next) {
        NetworkAdapterInfo *adapter = findAdapter(adapters, static_cast<int>(current->IfIndex));
        if (!adapter)
            continue;
        if (current->FriendlyName)
            adapter->name = QString::fromWCharArray(current->FriendlyName);
        if (current->Description)
            adapter->description = QString::fromWCharArray(current->Description);
        adapter->connected = current->OperStatus == IfOperStatusUp;
        adapter->linkSpeed = static_cast<qint64>(current->TransmitLinkSpeed);
        adapter->dhcpKnown = true;
        adapter->dhcpEnabled = (current->Flags & IP_ADAPTER_DHCP_ENABLED) != 0;
        for (PIP_ADAPTER_DNS_SERVER_ADDRESS dns = current->FirstDnsServerAddress;
             dns; dns = dns->Next) {
            const QString address = ipv4FromSockaddr(dns->Address.lpSockaddr);
            if (!address.isEmpty() && !adapter->dnsServers.contains(address))
                adapter->dnsServers.append(address);
        }
    }
}

void readWindowsRoutes(NetworkSnapshot &snapshot)
{
    ULONG size = 0;
    if (GetIpForwardTable(nullptr, &size, TRUE) != ERROR_INSUFFICIENT_BUFFER || size == 0) {
        snapshot.errorMessage = QObject::tr("IPv4 路由表读取失败。");
        return;
    }
    QByteArray storage(static_cast<qsizetype>(size), Qt::Uninitialized);
    auto *table = reinterpret_cast<PMIB_IPFORWARDTABLE>(storage.data());
    if (GetIpForwardTable(table, &size, TRUE) != NO_ERROR) {
        snapshot.errorMessage = QObject::tr("IPv4 路由表读取失败。");
        return;
    }

    for (DWORD index = 0; index < table->dwNumEntries; ++index) {
        const MIB_IPFORWARDROW &entry = table->table[index];
        if (entry.dwForwardType == MIB_IPROUTE_TYPE_INVALID)
            continue;
        NetworkRouteInfo route;
        route.destination = ipv4FromDword(entry.dwForwardDest);
        route.subnetMask = ipv4FromDword(entry.dwForwardMask);
        route.prefixLength = prefixLength(route.subnetMask);
        const QString gateway = ipv4FromDword(entry.dwForwardNextHop);
        route.gateway = gateway == QStringLiteral("0.0.0.0")
                || entry.dwForwardType == MIB_IPROUTE_TYPE_DIRECT
            ? QString() : gateway;
        route.interfaceIndex = static_cast<int>(entry.dwForwardIfIndex);
        route.interfaceId = QString::number(route.interfaceIndex);
        route.interfaceName = interfaceNameFor(snapshot.adapters, route.interfaceIndex);
        route.sourceAddress = sourceAddressFor(snapshot.adapters, route.interfaceIndex);
        route.metric = entry.dwForwardMetric1 == MIB_IPROUTE_METRIC_UNUSED
            ? 0 : static_cast<int>(entry.dwForwardMetric1);
        const bool systemRoute = entry.dwForwardProto != MIB_IPPROTO_NETMGMT;
        route.type = routeType(route.destination, route.prefixLength, route.gateway, systemRoute);
        snapshot.routes.append(route);
    }
}
#endif

#ifdef Q_OS_LINUX
QStringList linuxDnsServers()
{
    QStringList servers;
    QFile file(QStringLiteral("/etc/resolv.conf"));
    if (!file.open(QIODevice::ReadOnly | QIODevice::Text))
        return servers;
    while (!file.atEnd()) {
        const QString line = QString::fromUtf8(file.readLine()).trimmed();
        if (!line.startsWith(QStringLiteral("nameserver ")))
            continue;
        const QString address = line.section(QLatin1Char(' '), 1, 1,
                                             QString::SectionSkipEmpty);
        if (QHostAddress(address).protocol() == QAbstractSocket::IPv4Protocol)
            servers.append(address);
    }
    return servers;
}

void enrichLinuxAdapters(QVector<NetworkAdapterInfo> &adapters)
{
    const QStringList dns = linuxDnsServers();
    for (NetworkAdapterInfo &adapter : adapters) {
        adapter.dnsServers = dns;
        QFile speedFile(QStringLiteral("/sys/class/net/%1/speed").arg(adapter.systemName));
        if (speedFile.open(QIODevice::ReadOnly | QIODevice::Text)) {
            bool ok = false;
            const qint64 mbps = speedFile.readAll().trimmed().toLongLong(&ok);
            if (ok && mbps > 0)
                adapter.linkSpeed = mbps * 1000 * 1000;
        }
    }
}

void readLinuxRoutes(NetworkSnapshot &snapshot)
{
    QFile file(QStringLiteral("/proc/net/route"));
    if (!file.open(QIODevice::ReadOnly | QIODevice::Text)) {
        snapshot.errorMessage = QObject::tr("IPv4 路由表读取失败。");
        return;
    }
    file.readLine();
    while (!file.atEnd()) {
        const QList<QByteArray> fields = file.readLine().simplified().split(' ');
        if (fields.size() < 8)
            continue;
        bool flagsValid = false;
        const auto flags = fields.at(3).toUInt(&flagsValid, 16);
        if (!flagsValid || !(flags & 0x1) || (flags & 0x200))
            continue; // Linux RTF_UP / RTF_REJECT: do not offer a disabled or rejected route.
        const QNetworkInterface networkInterface =
            QNetworkInterface::interfaceFromName(QString::fromLocal8Bit(fields.at(0)));
        NetworkRouteInfo route;
        route.destination = NetworkDiagnostic::ipv4FromLittleEndianHex(
            QString::fromLatin1(fields.at(1)));
        route.subnetMask = NetworkDiagnostic::ipv4FromLittleEndianHex(
            QString::fromLatin1(fields.at(7)));
        route.prefixLength = prefixLength(route.subnetMask);
        const QString gateway = NetworkDiagnostic::ipv4FromLittleEndianHex(
            QString::fromLatin1(fields.at(2)));
        route.gateway = gateway == QStringLiteral("0.0.0.0") ? QString() : gateway;
        route.interfaceIndex = networkInterface.index();
        route.interfaceId = QString::number(route.interfaceIndex);
        route.interfaceName = interfaceNameFor(snapshot.adapters, route.interfaceIndex);
        route.sourceAddress = sourceAddressFor(snapshot.adapters, route.interfaceIndex);
        route.metric = QString::fromLatin1(fields.at(6)).toInt();
        route.type = routeType(route.destination, route.prefixLength, route.gateway, false);
        snapshot.routes.append(route);
    }
}
#endif

void readArpCache(NetworkSnapshot &snapshot)
{
#ifdef Q_OS_WIN
    PMIB_IPNET_TABLE2 table = nullptr;
    if (GetIpNetTable2(AF_INET, &table) != NO_ERROR || !table)
        return;
    // Read the OS cache only. Never call ResolveIpNetEntry2 or SendARP.
    if (table->NumEntries <= 16384) {
        snapshot.arpReadable = true;
        for (ULONG i = 0; i < table->NumEntries; ++i) {
            const auto &row = table->Table[i];
            if (row.Address.si_family != AF_INET)
                continue;
            QString mac;
            const auto n = row.PhysicalAddressLength;
            if (n > 0 && n <= sizeof(row.PhysicalAddress)
                && row.State != NlnsIncomplete && row.State != NlnsUnreachable
                && std::any_of(row.PhysicalAddress, row.PhysicalAddress + n,
                               [](unsigned char value) { return value != 0; })) {
                mac = QString::fromLatin1(QByteArray(
                    reinterpret_cast<const char *>(row.PhysicalAddress), n).toHex(':')).toUpper();
            }
            snapshot.arpEntries.append({
                ipv4FromSockaddr(reinterpret_cast<const SOCKADDR *>(&row.Address.Ipv4)),
                QString::number(row.InterfaceIndex), mac});
        }
    }
    FreeMibTable(table);
#elif defined(Q_OS_LINUX)
    QFile file(QStringLiteral("/proc/net/arp"));
    constexpr qint64 limit = 512 * 1024;
    if (!file.open(QIODevice::ReadOnly | QIODevice::Text))
        return;
    const auto raw = file.read(limit + 1);
    if (file.error() != QFileDevice::NoError || raw.size() > limit)
        return;
    const auto entries = NetworkDiagnostic::parseLinuxArpCache(raw);
    QHash<QString, QString> indices;
    for (const auto &adapter : std::as_const(snapshot.adapters))
        indices.insert(adapter.systemName, adapter.id);
    for (auto entry : entries) {
        entry.interfaceId = indices.value(entry.interfaceId);
        if (!entry.interfaceId.isEmpty())
            snapshot.arpEntries.append(std::move(entry));
    }
    snapshot.arpReadable = true;
#endif
    if (snapshot.arpReadable)
        snapshot.arpReadAt = QDateTime::currentDateTime();
}

} // namespace

NetworkSnapshot NetworkInfoProvider::read() const
{
    NetworkSnapshot snapshot;
    const QList<QNetworkInterface> interfaces = QNetworkInterface::allInterfaces();
    snapshot.adapters.reserve(interfaces.size());
    for (const QNetworkInterface &networkInterface : interfaces)
        snapshot.adapters.append(adapterFromQt(networkInterface));

#ifdef Q_OS_WIN
    enrichWindowsAdapters(snapshot.adapters, snapshot.errorMessage);
    readWindowsRoutes(snapshot);
#elif defined(Q_OS_LINUX)
    enrichLinuxAdapters(snapshot.adapters);
    readLinuxRoutes(snapshot);
#else
    snapshot.errorMessage = QObject::tr("当前平台暂不支持读取 IPv4 路由表。");
#endif

    readArpCache(snapshot);
    std::sort(snapshot.routes.begin(), snapshot.routes.end(),
              [](const NetworkRouteInfo &left, const NetworkRouteInfo &right) {
                  if (left.prefixLength != right.prefixLength)
                      return left.prefixLength < right.prefixLength;
                  return left.metric < right.metric;
              });
    for (const NetworkRouteInfo &route : std::as_const(snapshot.routes)) {
        if (route.destination != QStringLiteral("0.0.0.0") || route.prefixLength != 0)
            continue;
        if (NetworkAdapterInfo *adapter = findAdapter(snapshot.adapters,
                                                      route.interfaceIndex)) {
            if (adapter->gateway.isEmpty())
                adapter->gateway = route.gateway;
            if (adapter->metric == 0 || route.metric < adapter->metric)
                adapter->metric = route.metric;
        }
    }
    return snapshot;
}
