# Network diagnostics implementation

[简体中文](networktools.zh-CN.md)

The diagnostics page has four areas: **Test Settings**, **Test Results**, **Detailed Test Log**, and **Common Ports**. See the [network diagnostics requirements](design/network/networkdiagnosticsrequirements.md) for the design and [the visual reference](design/network/networkdiagnosticsprototype.png). The entry point, pages, and backend are in `src/modules/network/`.

## Execution and data contract

- `NetworkDiagnosticsController` owns the Idle / Running / Stopping state machine, validates inputs, and coordinates the two probe types.
- `NetworkProbeAdapter` handles asynchronous DNS, one-shot system Ping, TCP sockets, source-address binding, timeouts, and cancellation. TCP probes explicitly bypass proxies and close immediately after connecting, without an application-protocol handshake.
- Ping and TCP run independently. TCP runs once per batch by default. Explicitly enabling **Repeat TCP** in the advanced options repeats the test against the same fixed IP and port, five seconds after each completion, until the user stops or leaves the page. It does not scan, poll multiple targets, or perform a protocol handshake. The repeat option is not persistent and resets when invoked from the adapter or route page. If the explicitly bound source address becomes unavailable or ambiguous, repeat TCP stops rather than silently switching adapters. Finite Ping runs for the requested count; continuous Ping waits about one second after each probe before continuing until stopped.
- `DetectionResultModel` uses `QAbstractListModel`, retains up to 1,000 results, and uses the state values Running / Success / Failed / Cancelled. Clearing results does not cancel the current task.
- The log retains up to 5,000 lines and caps incoming message sizes. It can be copied, cleared, or saved atomically as UTF-8.
- Available source addresses come from enabled adapters with an active link and may include multiple IPv4 or IPv6 addresses. The selected address is revalidated before the test.
- Leaving the page cancels the test. Object destruction cancels pending DNS, sockets, and subprocesses.
- Applying a preset only changes the port. Six are built in, and users can add presets at runtime, up to 100.
- Explicitly saved settings use the versioned QSettings group `tools/network/diagnostics` through `SettingsService`; the legacy `networkDiagnostics` group can be migrated. A missing saved source address falls back to automatic selection. Logs and results are not stored in settings.

## Trends and diagnostic evidence

- Continuous Ping and repeated TCP each show success counts, totals, success rates, and mean and maximum latency of successful samples over the last 5 and 15 minutes. Windows use the batch's monotonic sample times and report only the observed portion of a short run. Cancelled probes are excluded from the denominator; absent latencies are not counted as zero.
- Observed failure intervals start at a timeout, TCP refusal, or unreachable Echo sample. The first subsequent success marks observed recovery; the actual start and end of the outage are unknown. If no success follows, the interval is marked **No recovery observed**. DNS, permission, source-binding, and unclassified errors retain their raw reason and category but are not used to define these intervals. The trend is a probe success rate, not packet loss or a protocol outage rate.
- After stopping or completing a batch, **Export Evidence** atomically saves it as versioned JSON. It includes the target, parameters, start and end times, requested source address, related route and ARP snapshots if supplied, each sample's resolved target IP, the measured local IP and owning adapter of successful TCP connections, failure reasons, trends, and raw application logs. This neither changes system routing nor verifies the physical egress path. Saving the file does not send it to a third party.
- The evidence buffer separately retains the latest 1,800 completed or cancelled samples, 256 KiB of UTF-8 application logs, and each probe method's latest 128 recovered intervals and any unrecovered interval. It reports evictions and marks a trend based on a truncated window. Clearing on-screen logs does not affect the current batch evidence; clearing results or starting another batch replaces it. The table still keeps the latest 1,000 rows across batches and is not the source of the exported evidence. Application logs are not a packet capture or field acceptance evidence.

## Platforms and limitations

The Qt 6 PowerCommCore subset verified at the time of this design covered Common, DataModel, and IEC104. No reusable general Ping or TCP Probe API was identified, so this module uses its own adapter for platform diagnostics without reimplementing protocol stacks in the product layer.

On Windows, system Ping output is decoded with the OEM code page. Echo replies are identified by TTL and latency fields to avoid mistaking a destination-unreachable message for success. Linux Ping subprocesses use `LC_ALL=C`. Unknown platform errors preserve the raw output rather than declaring the entire target offline. IPv6 requires system Ping support. Changes in platform output formats may require adapter updates.

Ping and TCP share a page; either or both can be selected, and switching tabs does not reset the probe types. Adapter and route information has a separate page.

## Verification scope

This record covers building `networkdiagnostichelperstest` and running the `networkdiagnostichelpers` CTest case. Coverage includes combined loopback probes, source-address binding, stop and repeated start, presets that only fill the port, result limits and clearing, repeated TCP success/refusal/recovery/stop, rolling windows, retention limits, local JSON evidence, and actual QML loading. Standalone UI tests captured page regions of 1400×850 and 900×680. Smaller page sizes use scrolling to keep controls accessible. This verification did not build or run the host application or include Linux field or an eight-hour endurance test.

## Adapters / IP / Routes

Network Tools includes **Network Diagnostics**, **Adapters / IP / Routes**, and **ARP** tabs. The adapter page implements the P0 requirements and some P1/P2 features:

- `NetworkInfoProvider` reads interfaces and IPv4 routes in the background. Windows uses IP Helper API; Linux uses `QNetworkInterface`, `/proc/net/route`, and available sysfs data. Partial failures are reported without clearing data already obtained.
- Adapters, routes, and page events use independent `QAbstractListModel` models. Refresh keeps the selected adapter if it still exists. Routes can be filtered by interface and searched by destination network, gateway, or interface name.
- IPv4 lookup applies longest-prefix matching, using metric to resolve equal prefixes. Results include the matched network, next hop, egress interface, and source address. No matching route, no source address, and invalid IPv4 input are distinct errors.
- The details panel supports copying key fields and opening Network Diagnostics with the source IP and Ping or TCP preselected. Disabled or disconnected interfaces, or interfaces without IPv4, cannot be used for a source-bound test from this page.
- The network summary claims only that no obvious conflict was detected. It flags missing default routes, unavailable default egress, and multiple default routes. Network information can be exported as JSON or text; the event log retains up to 1,000 entries.
