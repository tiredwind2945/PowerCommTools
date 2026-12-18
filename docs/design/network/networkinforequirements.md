# PowerCommTools Adapters / IP / Routes Requirements

[简体中文](networkinforequirements.zh-CN.md)

> V1.0 functional and UI design, with engineering constraints for Qt 6, QML, a C++ controller, and PowerCommCore. See [the prototype](networkinfoprototype.png) and [the implementation notes](../../networktools.md) for current coverage.

## 1. Goals

Help commissioning, automation, communications, integration, and maintenance engineers understand the computer's current network configuration. Show physical, wireless, and virtual adapters; distinguish enabled, connected, disconnected, and disabled interfaces; expose addresses, masks, gateways, DNS, MAC, and link speed; identify the default egress and route entries; and estimate the adapter, source IPv4, route, and next hop for a specific destination. Flag multiple default routes, apparent inconsistencies, and missing routes without claiming to prove network health. Pass the chosen adapter/source address to the existing Ping and TCP tools.

## 2. Page role

The original design had four high-level pages: **Ping**, **TCP Port Test**, **Adapters / IP / Routes**, and **ARP**. This page inspects network configuration and analyzes routes. Do not duplicate Ping or TCP behavior. **Test with This Adapter** hands the interface context to the chosen diagnostic page. For example, selecting Ethernet at `192.168.1.102` pre-fills:

```text
sourceInterface = Ethernet
sourceIp        = 192.168.1.102
```

## 3. Layout

Use a compact desktop layout: adapter list to the left of adapter details; route table to the left of network overview and route lookup; event log across the bottom. The left side hosts tables and lists, the right side the selected item and diagnostics. Target 1920×1080, with 1366 px recommended minimum width, and keep the adapter list, its details, and route lookup usable as the window shrinks.

## 4. Adapter list

Show all system-discovered interfaces, including Ethernet, WLAN/Wi-Fi, USB, virtual and VPN, VMware/Hyper-V, Bluetooth, and others. Columns: index, display name, enabled/link state, primary IPv4, subnet mask, default gateway (`-` if absent), MAC, primary DNS, and link speed (e.g. 10 Mbps, 100 Mbps, 1.0 Gbps). Enabled and connected remain distinct in the model: use a green connected indicator, orange for enabled without link, gray for disabled, and red for an error, with explanatory labels.

Initial selection order: adapter on the default route → connected physical Ethernet → connected WLAN → another enabled interface → first listed adapter. **Refresh** rereads adapters and routes; **Export** should support TXT and JSON first, with CSV optional.

## 5. Adapter details and testing

Show the current name, enabled and link status, primary IPv4, subnet mask, default gateway, MAC, primary/secondary DNS, link speed, interface index, DHCP state, and driver/hardware description. Optional fields include MTU, IPv6 (collapsed by default), DHCP server, lease time, and interface metric.

The **Test with This Adapter** menu offers Ping and TCP. Both pass `interfaceId`, `interfaceName`, and `sourceIp`. For a disabled or disconnected interface, or one with no IPv4 address, disable the action or show an explicit reason.

## 6. IPv4 route table

Show the OS's IPv4 routes. Columns: destination, netmask/prefix, gateway, local interface address or name, metric, and type (default, on-link, static, system). Store destination notation as CIDR internally, e.g. `192.168.1.0/24`; showing a separate mask is acceptable. The toolbar offers interface filtering, search, Refresh, and Export. Include **All Adapters** and individual physical, WLAN, virtual, and VPN interfaces. Selecting an interface limits the displayed rows. In V1, substring queries such as `192.168.1.0`, `192.168`, and `0.0.0.0` are sufficient.

## 7. Network overview

Summarize instead of repeating the adapter table. Example: default Ethernet egress, current source `192.168.1.102`, gateway `192.168.1.1`, default route `0.0.0.0/0 → 192.168.1.1`, three active adapters, and the diagnostic status. Warn when there are multiple default routes (an unexpected adapter may be chosen), the default interface is unavailable or gateway data is missing, or no default route exists. A clear check means only that no obvious route conflict was detected, not that the network is working.

## 8. Destination IPv4 route lookup

Validate the IPv4 address entered by the user. Apply longest-prefix matching; on equal prefixes compare metrics, then determine the egress interface and the corresponding source address. Do not replace route lookup with a subnet comparison.

Example: `192.168.1.200 → 192.168.1.0/24 → Ethernet (192.168.1.102)`. The expanded result can show target `192.168.1.200`, network `192.168.1.0/24`, on-link next hop, Ethernet, source `192.168.1.102`, and metric 281. If no more specific route exists, for example for `8.8.8.8`, a default result can be `0.0.0.0/0` through gateway `192.168.1.1`, Ethernet, source `192.168.1.102`.

Display errors distinctly: no usable route, unavailable egress interface, invalid destination address, or no usable IPv4 source. Do not fail silently. A lookup reflects the available route data, not proof of actual packet egress or reachability.

## 9. Network event log

Record significant changes while the page is open: time, severity (information/warning/error), interface, and description. Examples include IPv4 assignment, disconnections, link restoration at 1.0 Gbps, changes to the default route, and address changes from `192.168.1.100` to `192.168.1.102`. Provide Clear Log and Auto-scroll. Retain a bounded 1,000–5,000 entries, evicting oldest first. Full platform-level event monitoring is a P2 feature; the initial UI and log model can come first.

## 10. Refresh lifecycle

On entry, read adapters and routes, resolve the default route and egress, update the overview, and select the default adapter. Manual refresh also rereads the address information and recalculates diagnostics. Keep the old selection if the adapter still exists; otherwise use the normal selection order. Do not poll once a second. Prefer entry, manual, and system change-event refreshes. If events are not available yet, a temporary 5–10 second interval is acceptable if the UI stays stable.

## 11. Proposed data models

### NetworkAdapterInfo

```cpp
struct NetworkAdapterInfo
{
    QString id;
    QString name;
    QString description;

    bool enabled;
    bool connected;

    QString ipv4Address;
    QString subnetMask;
    QString gateway;

    QString macAddress;
    QStringList dnsServers;

    qint64 linkSpeed;
    int interfaceIndex;

    bool dhcpEnabled;
    int metric;
};
```

Model IPv6 with a separate address list instead of forcing multiple values into a single string.

### RouteInfo

```cpp
struct RouteInfo
{
    QString destination;
    int prefixLength;

    QString gateway;
    QString interfaceId;
    QString interfaceName;
    QString sourceAddress;

    int metric;
    RouteType type;
};
```

### RouteQueryResult

```cpp
struct RouteQueryResult
{
    bool success;
    QString errorMessage;

    QString targetIp;
    QString matchedNetwork;
    QString gateway;

    QString interfaceId;
    QString interfaceName;
    QString sourceIp;

    int metric;
};
```

### NetworkEvent

```cpp
struct NetworkEvent
{
    QDateTime time;
    NetworkEventLevel level;
    QString interfaceName;
    QString message;
};
```

## 12. Controller

QML calls `NetworkInfoController`, which delegates to a network service / platform provider. Platform-specific Windows, Linux, or Android implementations remain behind that boundary. Use `QAbstractListModel`, not a long-lived `QVariantList`, for `NetworkAdapterModel`, `RouteTableModel`, and `NetworkEventModel`.

```cpp
class NetworkInfoController : public QObject
{
    Q_OBJECT

    Q_PROPERTY(bool refreshing READ refreshing NOTIFY refreshingChanged)
    Q_PROPERTY(QString selectedAdapterId READ selectedAdapterId WRITE setSelectedAdapterId NOTIFY selectedAdapterIdChanged)

public:
    Q_INVOKABLE void refresh();
    Q_INVOKABLE void selectAdapter(const QString &adapterId);
    Q_INVOKABLE void queryRoute(const QString &targetIp);
    Q_INVOKABLE void exportNetworkInfo(const QUrl &fileUrl);

signals:
    void refreshFinished();
    void errorOccurred(const QString &message);

    void openPingRequested(const QString &interfaceId,
                           const QString &sourceIp);

    void openTcpTestRequested(const QString &interfaceId,
                              const QString &sourceIp);
};
```

## 13. PowerCommCore boundary

Reuse Core if generic networking support already exists. Suggested types: `NetworkInterfaceProvider`, `RouteProvider`, `RouteResolver`, and `NetworkTypes` in Core; `NetworkInfoController` in Tools. Core depends on neither QML nor buttons, selection, or navigation. The controller adapts data for the view; QML handles rendering and input only.

## 14. Ping/TCP handoff

Pass the following context from the network page to the Ping or TCP page. Users must remain free to change the preselected adapter.

```cpp
struct NetworkSourceContext
{
    QString interfaceId;
    QString interfaceName;
    QString sourceIp;
};
```

## 15. QML component recommendations

Split `NetworkInfoPage.qml` into an adapter card/table (`NetworkAdapterCard.qml`, `AdapterTable.qml`), adapter details (`NetworkAdapterDetailCard.qml`), `RouteTableCard.qml`, `NetworkOverviewCard.qml` with `RouteQueryPanel.qml`, and `NetworkEventLogCard.qml`. Reuse `AppCard`, `AppButton`, `AppIconButton`, `AppTextField`, `AppComboBox`, `AppTable`, `StatusBadge`, `SectionHeader`, and `EmptyState`. Do not combine all logic in one QML file.

## 16. Visual rules

Use a simple, compact desktop design. Blue denotes selection and primary actions; green, orange, red, and gray indicate normal, warning, error, and disabled. Use white cards on a very light gray or blue-gray background. Avoid large gradients and saturated backgrounds. Keep rows compact but clickable, unify radii and border treatments, and use at most one prominent main action per page.

## 17. Empty and partial-error states

- No adapters: **No network interfaces detected.**
- Adapter without IPv4: display `-` and disable source-bound tests.
- No routes: **No IPv4 routes were read.**
- Insufficient privileges: report that some data could not be read and suggest checking permissions. A single missing field or platform read failure must not make the whole page unusable.

## 18. Platform requirements

Initial priorities: Windows P0, Linux P1, Android P2. Do not tie the controller or QML to platform-command output. Never run `ipconfig`, `route print`, `ip route`, or `ifconfig` directly in QML. If needed, encapsulate platform commands in providers and normalize their results. Prefer Qt APIs wherever sufficient; let platform providers supply routing and other data Qt does not fully expose.

## 19. Priorities

| Priority | Included |
| --- | --- |
| P0 | Adapter list/details, IPv4/mask/gateway/MAC/DNS, link state, route table, default route and adapter detection, destination IPv4 lookup, adapter filtering, route search, manual refresh, field copy, Ping/TCP with source context, empty and error states. |
| P1 | Network information export, multiple/default route warnings, link speed, DHCP status, interface index, live adapter changes. |
| P2 | Full event monitoring, IPv6, route change history, configuration snapshot comparison, advanced routing diagnostics, Android support. |

## 20. Acceptance criteria

- The visible interfaces, enabled/disabled/connected state, and IPv4, mask, gateway, and MAC agree with the OS. Selecting an adapter updates details immediately. Missing fields show `-` instead of errors.
- Recognize a valid default egress and gateway. When `192.168.1.0/24 via Ethernet` exists, `192.168.1.200` must match it rather than the default. A public address with no more specific match should use the default route.
- **Test with This Adapter → Ping** passes the correct `interfaceId` and `sourceIp`.
- 100 consecutive refreshes do not crash. State can be refreshed after cable or adapter changes. A single adapter read error does not break the page.

## 21. Implementation constraints

QML accesses no system network APIs and executes no commands. Platform reads belong in a C++ service/provider; the controller owns page state; adapter, route, and event tables have separate models. Only pass parameters to existing Ping/TCP functionality. Route lookup requires longest-prefix matching, not a same-subnet heuristic. Display structured data rather than storing raw command output in the UI. Background reads must not block the GUI. Build correct functionality before animations and decoration.

## 22. Suggested file layout

```text
PowerCommTools/
├─ qml/
│  ├─ pages/
│  │  └─ network/
│  │     ├─ NetworkInfoPage.qml
│  │     ├─ PingPage.qml
│  │     ├─ TcpPortTestPage.qml
│  │     └─ ArpPage.qml
│  │
│  └─ components/
│     ├─ AppCard.qml
│     ├─ StatusBadge.qml
│     └─ ...
│
├─ src/
│  ├─ controllers/
│  │  └─ NetworkInfoController.*
│  │
│  ├─ models/
│  │  ├─ NetworkAdapterModel.*
│  │  ├─ RouteTableModel.*
│  │  └─ NetworkEventModel.*
│  │
│  └─ network/
│     ├─ INetworkProvider.h
│     ├─ WindowsNetworkProvider.*
│     └─ LinuxNetworkProvider.*
│
└─ PowerCommCore/
   └─ network/
      ├─ NetworkTypes.*
      ├─ RouteResolver.*
      └─ ...
```

## 23. Commissioning workflow

Open **Adapters / IP / Routes** → inspect adapters → verify the commissioning adapter's IP/mask/gateway → check default egress → enter the IED's IP → look up the predicted route → verify egress/source IP → choose **Test with This Adapter** → run Ping or a TCP check (e.g. 2404 or 102). The aim is to answer those questions without cycling between `ipconfig`, `route print`, Ping, PowerShell, and the adapter settings panel.
