# PowerCommTools Network Diagnostics Requirements

[简体中文](networkdiagnosticsrequirements.zh-CN.md)

> Version 1.0 design proposal for Network Tools / Ping and TCP Port Test. The stack is Qt 6, QML, and C++, with PowerCommCore capabilities reused where available. See [the prototype](networkdiagnosticsprototype.png) and [the implementation notes](../../networktools.md) for current behavior.

## 1. Design goals

Give commissioning and troubleshooting staff quick answers: whether an IP address or hostname responds to Ping, what the latency or error is, whether one specified TCP port accepts a connection, and which source address was selected. Support an explicit adapter/source IP for multi-homed hosts and redundant A/B networks. Provide shortcuts for common protocol ports, a structured result table, and a detailed log that can be saved. This is a single-target diagnostic, not a port scanner or packet capture utility.

## 2. Prototype review

Keep Ping and TCP together. Arrange the page into four areas: **Test Settings** and **Test Results** above **Detailed Test Log** and **Common Ports**. The workflow is configure → start → check the table → consult the log if needed. Start/Stop are the primary actions. Retain status dots with text, useful failure reasons, automatic scrolling, and log export.

Before implementation, resolve these interaction details:

1. Finite and continuous Ping are mutually exclusive. With continuous mode off, send the requested number; when on, disable the count and continue at roughly 1,000 ms intervals until Stop. No separate interval control in V1.
2. Start TCP independently of Ping. ICMP may be blocked while TCP 2404 or 102 accepts connections; do not skip TCP or declare the target offline on a Ping failure.
3. Show source addresses in the adapter picker: for example, **Automatic (system route)**, **Ethernet · 192.168.1.25**, **USB Ethernet · 172.18.87.10**, and **USB Ethernet 2 · 172.18.81.10**. Bind the selected address for both probe types where supported.
4. Call port 102 **IEC 61850 MMS**, not the whole IEC 61850 protocol.
5. **Use** in the presets fills the Target Port field only; it must not start a test.
6. Prefer **Clear Results** to Refresh since results update live. If retaining Refresh, it may refresh the display, not trigger network activity.

## 3. Layout and visual design

Suggested desktop ratios: upper row about 58% of height (settings/results 46:54); lower row 42% (detailed log/ports 63:37). Recommended minimum is 1100 × 680. At smaller sizes, prioritize access to controls and prevent severe text/table overlap.

Use a light background, white cards, light-blue borders, 8–12 px radii, blue main action, green success dots, red failure dots, light-gray disabled controls, and a dark log panel with monospace text. Colors, sizes, and radii must come from the shared Theme.

## 4. Input and actions

| Control | Contract |
| --- | --- |
| Target IP / Hostname | Text field; trim whitespace; reject empty or malformed entries adjacent to the control; report DNS failures. Accept IPv4, hostnames, and IPv6 where supported. Examples: `192.168.1.102`, `172.18.87.101`, `ied01.station.local`. |
| Local adapter | ComboBox; first option **Automatic (system route)**. List only enabled adapters with usable IP addresses. Suggested fields: `interfaceName`, `friendlyName`, `localAddress`, `addressFamily`, `isUp`, `isLoopback`, `isDefaultRoute`. Bind an explicitly chosen source address for this run. |
| Ping count | SpinBox; default 4, range 1–100, disabled in continuous mode. |
| Timeout | SpinBox in ms; default 1000, range 100–30000. One value covers each Ping and each TCP connection in V1; separate controls can be considered later. |
| Continuous Ping | Checkbox, off by default. Ignores and disables the count, probes about once per second until stopped, and does not make TCP repeat in the V1 design. |
| Test TCP port | Checkbox, on by default. If off, disable the TCP section and run Ping only. |
| Target port | SpinBox or numeric-only field; default 2404, range 1–65535. |
| Quick ports | Buttons 2404, 102, and an optional **+ Custom**. Shortcuts only fill the port. V1 can use a simple entry dialog; saved custom presets can follow in V1.1. |

**Start** validates, in order: target, selected source, Ping parameters, and the TCP port if enabled. Disable the settings that affect the batch while running, disable Start, enable Stop, append results/logs live, and never block the UI thread.

**Stop** is initially disabled. Clicking it moves to Stopping, cancels ongoing Ping and pending TCP, retains completed rows, then returns to Idle. Repeated Stop must be safe.

## 5. Probe execution and interpretation

- **Finite Ping plus TCP:** for a count of four and TCP 2404, issue four Ping probes and one TCP connection attempt, asynchronously. The TCP attempt does not wait for all Pings; the batch ends after both branches complete.
- **Continuous Ping plus TCP:** issue a one-shot TCP probe and keep Ping running until stopped. Repeat TCP is not part of this V1 proposal; see implementation notes for current opt-in behavior.
- **Independent outcomes:** a Ping timeout and a successful TCP result of 12 ms can coexist. Report the two outcomes separately.
- **TCP success:** the connection opened after the TCP handshake. Close the socket immediately. A successful connection to `192.168.1.10:2404` only shows a TCP service responded; it does not identify the service or prove IEC 104, MMS, or Modbus works.

## 6. Results

| Column | Meaning |
| --- | --- |
| Type | Ping or TCP |
| Target | Original input; show the resolved IP in a tooltip where available. |
| Port | `-` for Ping; actual port for TCP. |
| State | Running, Success, Failed, Cancelled; show text as well as a status indicator. |
| Latency | e.g. 2 ms or 12 ms on success; `-` on failure. |
| Failure reason | Distinguish request timeout, connection timeout, refusal, unreachable target, DNS failure, no route, source binding failure, network error, and cancellation; `-` on success. |
| Time | `yyyy-MM-dd HH:mm:ss`. |

Append rows live and scroll to the latest by default. Retain up to 1,000 rows, evicting the oldest first. Clearing the table does not cancel the probe; new rows still appear. The table is for quick outcomes and latency; the log supplies start context, source, DNS, steps, and detailed failures.

## 7. Detailed log

Example:

```text
[2026-09-06 12:00:01] [INFO] Testing 192.168.1.102
[2026-09-06 12:00:01] [INFO] Local adapter: Automatic (system route)
[2026-09-06 12:00:01] [Ping] Reply 192.168.1.102: bytes=32 time=2ms TTL=64
[2026-09-06 12:00:02] [TCP] Connecting 192.168.1.102:2404
[2026-09-06 12:00:02] [TCP] Connected, time=12ms
[2026-09-06 12:01:03] [Ping] FAILED: request timeout
[2026-09-06 12:01:05] [TCP] FAILED: connection timeout
```

Proposed colors are light/default for informational text, green for success, yellow or orange for warnings, red for failures, and gray for timestamps. Never convey status solely through color. Provide Clear, Save, and Auto-scroll. Save UTF-8 `.log` or `.txt`, e.g. `network-diagnostics_20260906_120001.log`. Cap the in-memory log at about 5,000 lines, evicting the oldest first.

## 8. Common protocol ports

| Preset | Port | Purpose |
| --- | ---: | --- |
| IEC 104 | 2404 | Telecontrol over TCP |
| IEC 61850 MMS | 102 | MMS over TCP |
| Modbus TCP | 502 | Industrial automation communication |
| HTTP | 80 | Web service |
| HTTPS | 443 | TLS web service |
| SSH | 22 | Secure remote login |

Applying a preset, e.g. IEC 104 → Use, sets the port to 2404 without launching a test. Reserve `name`, `port`, `description`, and `userDefined` for user presets. Runtime-only presets are acceptable for V1; QSettings or configuration-file persistence can follow in V1.1.

## 9. State machine

| State | Inputs | Start | Stop | Notes |
| --- | --- | --- | --- | --- |
| Idle | Editable | Enabled | Disabled | Ready to validate. |
| Running | Locked | Disabled | Enabled | Append results and logs. |
| Stopping | Locked | Disabled | Disabled or shows Stopping | Return to Idle only after worker tasks exit. |

## 10. Layering and suggested structure

QML renders views and handles input. The controller owns business state and calls PowerCommCore or a network-service adapter. QML must not create sockets, execute Ping, parse network output in JavaScript, or maintain business-state arrays.

Suggested design (actual paths are under `src/modules/network/`): controller plus result and interface models in the application layer; platform-specific `PingAdapter.*` and `TcpProbeAdapter.*` in infrastructure only when no reusable Core capability exists. In QML, a `NetworkDiagnosticsPage.qml` contains `DetectionSettingsCard.qml`, `DetectionResultCard.qml`, `DetectionLogCard.qml`, and `ProtocolPortPresetCard.qml`. Keep shared controls reusable.

## 11. Proposed controller interface

Names are illustrative; the responsibilities are validation, state, Core coordination, adapting asynchronous results to UI models, cancellation, logging, preventing duplicate starts, and safe lifetime management. It does not draw the UI.

```cpp
class NetworkDiagnosticsController : public QObject
{
    Q_OBJECT

    Q_PROPERTY(QString target READ target WRITE setTarget NOTIFY targetChanged)
    Q_PROPERTY(QString selectedLocalAddress READ selectedLocalAddress
               WRITE setSelectedLocalAddress NOTIFY selectedLocalAddressChanged)

    Q_PROPERTY(int pingCount READ pingCount WRITE setPingCount NOTIFY pingCountChanged)
    Q_PROPERTY(int timeoutMs READ timeoutMs WRITE setTimeoutMs NOTIFY timeoutMsChanged)
    Q_PROPERTY(bool continuousPing READ continuousPing
               WRITE setContinuousPing NOTIFY continuousPingChanged)

    Q_PROPERTY(bool tcpEnabled READ tcpEnabled WRITE setTcpEnabled NOTIFY tcpEnabledChanged)
    Q_PROPERTY(int tcpPort READ tcpPort WRITE setTcpPort NOTIFY tcpPortChanged)

    Q_PROPERTY(bool running READ running NOTIFY runningChanged)

    Q_PROPERTY(QAbstractItemModel* resultModel READ resultModel CONSTANT)
    Q_PROPERTY(QAbstractItemModel* networkInterfaceModel READ networkInterfaceModel CONSTANT)
    Q_PROPERTY(QAbstractItemModel* protocolPresetModel READ protocolPresetModel CONSTANT)

public:
    Q_INVOKABLE void start();
    Q_INVOKABLE void stop();

    Q_INVOKABLE void refreshNetworkInterfaces();
    Q_INVOKABLE void clearResults();
    Q_INVOKABLE void clearLogs();
    Q_INVOKABLE void saveLogs(const QUrl& fileUrl);

    Q_INVOKABLE void useProtocolPort(int port);
};
```

## 12. Proposed result model

Use `QAbstractListModel`. Keep business values separate from display copy so QML can show, for example, Success with a green indicator and Failed with a red indicator.

```cpp
enum Roles {
    TypeRole = Qt::UserRole + 1,
    TargetRole,
    PortRole,
    StatusRole,
    LatencyRole,
    FailureReasonRole,
    TimestampRole,
    SessionIdRole
};
```

```cpp
enum class ProbeStatus {
    Running,
    Success,
    Failed,
    Cancelled
};
```

## 13. Probe implementation constraints

First check PowerCommCore for Ping, TCP connection probes, interface enumeration, routing/source selection, and asynchronous cancellation. Reuse available capabilities rather than duplicating Core. If Core lacks Ping, isolate platform behavior in an adapter, e.g. `IPingService` with `WindowsPingAdapter` and `LinuxPingAdapter`. Do not put `QProcess`, Ping arguments, or output parsing in QML or the controller. Account for Windows/Linux flags and localization when using the system executable. If Core lacks TCP probes, use asynchronous Qt sockets in the service/adapter: nonblocking, cancellable, source-bindable, time-limited, and closed immediately after success.

## 14. Multi-adapter handling

An empty `selectedLocalAddress` leaves routing to the OS. In explicit mode, bind the local IP (e.g. `172.18.87.10`) before TCP, and use the Ping provider's source-address or source-interface support. Report binding failures in both the table and the log. Examples include a disappeared source address, disconnected adapter, and IPv4/IPv6 family mismatch.

## 15. Error mapping

Never show only a generic failure when a more specific reason is available.

| Ping error | Display meaning |
| --- | --- |
| `RequestTimeout` | Request timed out |
| `HostUnreachable` | Target unreachable |
| `NetworkUnreachable` | Network unreachable |
| `DnsFailed` | DNS lookup failed |
| `BindFailed` | Source address binding failed |
| `Cancelled` | Cancelled |
| `Unknown` | Network error |

| TCP error | Display meaning |
| --- | --- |
| `ConnectionRefused` | Connection refused; the port may not be listening |
| `ConnectionTimeout` | Connection timed out |
| `HostNotFound` | DNS lookup failed |
| `NetworkUnreachable` | Network unreachable |
| `BindFailed` | Source address binding failed |
| `Cancelled` | Cancelled |
| `Unknown` | Network error |

## 16. QML interaction

Enter in the target/port entry starts only when Idle. Tooltips cover the local adapter, IEC 61850 MMS, truncated targets, and long error reasons. Use fixed headers, consistent row heights, a fixed status column, the time at the right, and an ellipsis with tooltip for long errors. A single long value must not expand the table.

## 17. Settings

Use QSettings for non-sensitive preferences: `lastTarget`, `lastTcpPort`, `pingCount`, `timeoutMs`, `continuousPing`, `tcpEnabled`, `autoScroll`, and `lastSelectedLocalAddress` (restore only if it still exists; otherwise use Automatic). Do not automatically persist logs. Custom ports can be persisted in V1.1.

## 18. Performance and lifetime

Window dragging, scrolling, and animations must stay responsive during probes. No blocking socket waits or `QThread::sleep()` on the UI thread. Bound memory during an eight-hour continuous Ping test. No callbacks to destroyed QML objects after Stop; cancel safely on page switch or exit.

## 19. Out of scope for V1

No IP-range or multi-port scanning, traceroute, ARP scanning, packet capture, application-protocol handshake checks (including IEC 104 STARTDT/interrogation and IEC 61850 association), persistent TCP monitoring, or throughput testing.

## 20. Acceptance criteria

- **Probes:** IPv4 Ping works; finite counts and continuous start/stop are correct; the count is disabled in continuous mode. TCP can be deselected, tests selected ports such as 2404/102/502, does not depend on Ping, and distinguishes refusal from timeout. Explicit source IP and OS-selected automatic routing both work.
- **Results and logs:** applying a preset only fills the port; both table and log update live; users can clear the table, clear/save logs, and toggle Auto-scroll.
- **Stability:** repeated Start does not create duplicate jobs. Stop, navigation, and application exit are safe. No network, failed DNS, and TCP timeout do not block the UI. Long-running Ping has bounded memory.
- **Layout:** the intended four-area layout and shared Theme remain consistent; disabled states are clear; success/failure do not rely on color alone. Verify at 1100×680 and above and at high DPI.

## 21. Implementation rules

Use Qt 6 and QML, keep UI logic separate from probes, reuse Core where available, and add only missing platform services in adapters. Keep every network action asynchronous and cancellable, including page destruction. Expose the result model through `QAbstractListModel`, use shared Theme values, and prioritize a working functional skeleton before visual polish.

## 22. Suggested order

1. Controller, result model, interface model.
2. Core Ping/TCP integration.
3. Start, stop, timeout, and cancellation state machine.
4. Four-area QML skeleton.
5. Result and log bindings.
6. Common protocol ports.
7. QSettings, log export, and errors.
8. Visual polish, high DPI, and endurance testing.

## 23. Success in the field

Within 10–20 seconds, users should know whether the target replies to Ping, whether the chosen TCP port accepts a connection, and which adapter/local address was selected.
