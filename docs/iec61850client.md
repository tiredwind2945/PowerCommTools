# IEC 61850 Client Implementation

**English** · [简体中文](iec61850client.zh-CN.md) · [日本語](iec61850client.ja.md) · [한국어](iec61850client.ko.md) · [Français](iec61850client.fr.md)

The diagnostics client loads SCD/ICD/CID or connects directly to a remote IED. It browses the live model, reads and tracks points, operates controls and setpoints, subscribes to reports, and displays communication logs. Core's Qt 6 `IEC61850Client` supplies the stack (MMS permits one in-flight request in this implementation). The product module orchestrates workflows, presentation models, and logging.

Standalone PowerComm61850's title-bar Documentation Center covers client, server, file viewing, and quick references for models, FC, CDC, reports, controls, and communication methods. It is available from the startup selector and all modes. Protocol details follow applicable standards and device documentation. See IEC [SCL configuration description (61850-6)](https://webstore.iec.ch/en/publication/103863), [abstract communication services (61850-7-2)](https://webstore.iec.ch/en/publication/66525), and [common data classes (61850-7-3)](https://webstore.iec.ch/en/publication/66526).

## Directory and responsibilities

- `src/modules/iec61850/common/`: shared IED/point models, mapping from SCL to four point categories (`iec61850modelmapping`), and reusable QML.
- `src/modules/iec61850/client/`: `Iec61850ClientController`, report models, and client page.
- CMake: `powercommtools_iec61850common` and `powercommtools_iec61850client`.

## Model, domains, and access points

- Collapse or expand signal and measurement details using the header icon. The four point tabs get a restore arrow only when the details are collapsed. Double-clicking a table row selects it and shows details without changing read behavior.
- Up to ten IEDs can be connected or connecting at once. With a model loaded, switch IEDs in the list and connect the selected one with the toolbar button. Sessions retain independent values, reports, control state, and logs. Direct connection works without a project. Reads and discovery run separately for each session; pending control or select operations block switching. Disconnect all sessions to replace the model; closing the page disconnects them. Parsed data is reused across IEDs. Sessions are not persisted, but last address, port, and local adapter settings are.
- Point and RCB MMS domains use `LDevice@ldName` first, falling back to IED name + inst. Report definitions use their parsed AccessPoint; the lookup never borrows same-named definitions from another AccessPoint.
- Point rows are identified by AccessPoint, domain, and reference. Online discovery sees the domain, not the access point, so a blank `accessPoint` is allowed when applying online data and does not distinguish between access points.
- The table expands only the selected SCL AccessPoint. Addresses come from the SCL `Communication` section, with separate A/B choices and the first address as default. If the project lacks address information, all access points are expanded and de-duplicated by reference.

## Online discovery and model consistency

After association, discover VMD, then domains, then variables within those domains. Comparing the project to the remote model only considers domains seen in this discovery. An AccessPoint subset is not a mismatch by itself. A mismatch blocks writes, controls and report operations. `modelMismatchDetail` shows both domain lists, domains missing online, and the matching point count; it distinguishes a wrong SCD from a wrong target without changing the gate. Failed discovery, an empty domain list, or any incomplete check also blocks modifying operations. Reconnect always compares against the original model rather than the trimmed display table. Connecting is blocked while loading a project.

In direct online mode without an SCL model, the point and RCB lists are derived from discovery. Points have references but not descriptions, CDCs or basic types. RCBs come from `$RptEna` variables; `BR` and `RP` distinguish BRCB and URCB, but names do not define the dataset, trigger options, or RptID, which remain blank. Missing basic types block MMS writes and prompt for SCD/CID. Controls still require a manually selected value type.

With a model, engineering units use the SCL LN instance's `DOI/SDI units` (`SIUnit` and `multiplier`), shown in values and details, e.g. kV. Enum choices use ordinal-to-label definitions from `DataTypeTemplates/EnumType`, also used by the server simulator editor. Missing definitions leave units blank or allow ordinal input. Dbpos retains built-in intermediate, open, closed, and invalid options.

## Reads and batch limits

- Single-point reads use `readVariable`; batch reads enqueue visible points in the current category and run sequentially.
- The batch limit is 512: only one request can be in flight, and a very long queue makes the page busy. Automatic and manual batch reads share a cursor; requesting another batch reads the next segment. The status gives the starting point and number read. Category or filter changes reset the cursor.
- A failed single read gives its reason; a batch gives success and failure counts, not a generic success message.
- Transition count, latest transition time, and previous value update only if an existing valid value changes. First read and an unchanged value after reconnect do not count. Change roles notify only on actual transitions.
- Auto-refresh attempts at one-second intervals only after model verification, skipping busy intervals. It resumes where the last batch ended until visible points are covered; filter or category changes restart it.
- Report, control, and setpoint views temporarily pause auto-refresh without changing the saved preference. Unsubmitted automatic reads are dropped and success, failure and unread counts displayed. Manual reads continue.
- Outside batch reading (auto-refresh off or paused), ten seconds without an incoming frame triggers a health read of one signal or measurement. Control and setpoint objects need not support Read, so are excluded. A timeout disconnects, preserves the snapshot and marks failure; without readable points, only TCP and association timeouts apply. Reconnection is manual. Report subscriptions may be restored if opted in.
- Device quality and time come from the device's `q` and `t`; local read status and receive time describe only what the tool read and when the GUI received it. An undeclared attribute displays a dash, not good quality or a current timestamp.
- Quality follows IEC 61850-7-3: good, invalid, questionable, reserved, plus test, blocked, substituted, old, inconsistent, inaccurate, failure, overflow, out of range, bad reference, oscillatory. Color uses numeric levels (1 good, 2 questionable/invalid, 3 test/blocked), independent of translated labels. Device times include the date in the local time zone and a warning for clock failure or unsynchronized time.
- Model-declared `q`/`t` for the same data object and FC are read in order using their complete references; only declared attributes are read. Online display names cannot distinguish nested data objects from structured attributes reliably, so direct online mode does not guess those references. Extra reads can lengthen the actual refresh cycle.
- The reference index locates value updates and AccessPoint/domain are checked; category totals are cached at load.

## Point-table interactions

- Receiving a value in the current category and filter selects and scrolls to that row. Other values do not change the view. Signal 0/1 displays as `false`/`true`; other values and measurements retain their original representation across details, filters, and export.
- Context actions copy the object reference or full row; details also provide copy. The current category and filter order export as UTF-8 BOM CSV with the full reference, value, device quality/time and clock state, local read result/time, transition count/time, and previous value.
- Quality and source time have their own column filters, independent of local read status.
- Column filters debounce input by 200 ms independently. IED switching applies workspace filters and report search immediately, including pending changes. Filter or row changes clear selection to prevent reuse of a stale row.
- Control/setpoint pickers show search above 30 options or with a nonempty query. Search affects only that picker; data-tab column filters stay suspended on operation tabs and resume on return. Selection maps back to the original visible row.
- The controller owns address, port, and local adapter. Connection Settings can change the latter two; default port is 102. Switching IED or AccessPoint restores its SCL address. Refreshing adapters falls back to automatic selection if the previous address disappeared. All three are saved with connection settings.

## Controls and setpoints

- Online SBOw/SBO variables select direct, normal-security or enhanced-security control. Select and Operate share one `ControlCommand`; the selection remains valid for ten seconds.
- `controlPreview()` returns wire value encoding, control mode, and origin (orCat=3; identifier `PowerCommTools`). Confirmation and submission share the source; invalid previews cannot be confirmed. Targets and model changes refresh the preview. Opening confirmation freezes parameters and context revision; `operateConfirmedPoint()` rechecks both and forces a new confirmation if changed.
- After Operate is accepted, read the same object's `ST$...$stVal` if it exists in the table and report status update. If absent, do not guess a reference. Use report or manual verification. Request acceptance alone is not proof the switch moved.
- Select Only shows Cancel Selection (`hasSelectedControl`). Cancel writes `$Cancel` with the same ctlVal and SelectMode as Select. Success clears local selection; failure preserves it for retry within ten seconds only. Only one selection is allowed, and changing object or value requires cancellation or expiry.
- Setpoints accept scientific notation and more than six decimal places, validate the SCL basic type, and use Core's current signed/unsigned 32-bit integer limit or FLOAT32 encoding. Accepted MMS writes are read back, distinguishing match, mismatch (both values shown), and failed readback. Mapping supports `setVal`/`ctlVal` declared directly under a DO, structured members such as `Oper.ctlVal`, and writable AnalogueValue leaves `setVal.f`/`setVal.i`; simple prefix or suffix checks would omit valid points.

## Reports and communication logs

- When the selected IED establishes or reestablishes an MMS association, the log panel collapses to its header and continues recording. Once you expand it, reading points, receiving reports and switching IEDs leave it open. Locating an event or frame opens the panel automatically.
- The Documentation Center's client connection and report sections distinguish TCP reachability, MMS association, object reads, local subscription state, and report receipt. Opening help does not start a test.
- Empty Report Entries distinguishes association in progress, no association, online verification pending or model mismatch, and no retained entries despite enabled operations. In the last case, check subscription results, triggers, and cleared history; absence is not evidence the device never sent anything.
- Report Control Blocks and Report Entries tabs show total RCBs and entries for the active connection respectively. Tab switching preserves search and selection; entry scope is not filtered by the selected block.
- With SCL, unverified and online-missing definitions are retained; extra live blocks are marked separately. Within the same AccessPoint's MMS domain, LN and `BR`/`RP` group, prefer a full original name; otherwise accept only canonical indexed instances under `RptEnabled.max` such as `Events01`. Do not index-match explicit `indexed="false"`, invalid declarations, conflicting ownership, or out-of-range instances. Enable subscriptions only for clearly matched instances with visible `$RptEna`. Direct online mode can subscribe to actually discovered RCBs.
- Subscription and restoration use the full live instance reference, not the SCL base name. With shared `RptID`, show the latest time only when the block is identifiable; keep entries even when attribution is ambiguous.
- Retain the latest 2,000 entries in arrival order, with device EntryTime (dash if absent), local receive time, member reference and value, ReasonForInclusion (data change, quality change, update, integrity, interrogation, application), SqNum and overflow. Clear/export CSV are available. Table and entries share applied values. A new association clears entries to prevent mixing sessions.
- Absent/invalid references or decode failures remain visible with an unapplied reason. Decoded values are included even if the reference is omitted; never guess the target from order. Warn once per anonymous dataset or invalid reference. Core lacks inclusion member indices, and datasets or revision metadata may be omitted, so there is no positional fallback.
- SCL defines point mapping (`common/iec61850reportmapping`):
  - DA member: match the attribute by reference.
  - `q` or `t`: update corresponding device quality/time for points belonging to the object without requiring a same-named row.
  - DO structured member: align by SCL `DOType/DA` declaration order. A count/type mismatch, array, or unknown member prevents the entire structure being applied, with a reason and one event per member. Direct online browsing lacks structure definitions and likewise does not apply structures.
  - Core's `ReportItem::elements` provides DFS-ordered leaf metadata (tags and decoded `Quality`/`UtcTime`), without expanding arrays. The product aligns via SCL without decoding quality bits again.
- Filter report rows by reference/type/dataset/triggers. The source table stays unchanged and subscription and GI map from visible to source rows. Reselect if filter results change to avoid acting on stale rows.
- Select one or all controllable filtered RCBs and serially enable or disable them in batches; selections hidden by filtering still participate. Each row shows pending, success or failure, including unfinished entries interrupted by disconnect. Hover a failure and retry it individually. Subscribed is the local operation outcome, not device-side `RptEna` readback.
- Successful enabling or automatic restoration disables and saves auto-refresh for the current session; failure and cancellation leave it unchanged. The user can re-enable it. Manual reads and the first post-connection read remain available.
- Restore subscriptions after reconnect is opt-in per address, port and project IED name (address and port only in direct mode, which cannot detect replacement hardware at the same address). Successful subscriptions are remembered, removed when cancelled, and restored in order after reconnect and model verification. Missing items are logged. Restoration does not run GI or guarantee recovery of missed reports; GI remains manual.
- High-rate reports are aggregated per refresh window. Raw events use correlationId, released on completion/failure. Core fills RX invokeId and report mappings after parsing. Interleaved reports have independent IDs; COTP fragments retain complete frame linkage. Old report summaries are flushed before disconnect finishes.
- Error events retain Core codes and context in the unified runtime log. Enable full MMS text logging explicitly; see [logging](logging.md#iec-61850-field-diagnostics).

## Settings persistence

`protocols/iec61850/client` (`schemaVersion` 1) stores last address, port, egress adapter, and auto-refresh preference; saved values are validated again on read. See [settings persistence](settings.md).

## Tests

- Target `iec61850clientcontrollertest`, CTest `iec61850clientcontroller`: in-memory MMS drives the real controller through connection, discovery, read/write, control timing, reports, model verification, AccessPoint selection, batch limits, settings, discovery failure gates, reconnect baseline, stale confirmation, tail coverage, idle loss, and report/read log attribution. It also covers structured setpoint classification, transition count, CSV export (BOM, header, rows, no-point reject), entry limits and reasons, and the value/q/t sequence, decoded quality bits, device time and alarms, and no requests for absent q/t.
- `iec61850reportmappingtest` / CTest `iec61850reportmapping`: DA value, q/t assignment, nested DO/SDO structure, count/type mismatch, arrays, and unknown members.
- Multiple 512-point sequential Debug batches take 40–62 seconds depending on machine load; the CTest timeout is 180 seconds. Tail coverage now asserts the 513th point by tracking accumulated reads, not quiet intervals on the wire.
- `iec61850clientpagetest` / CTest `iec61850clientpage`: real QML category changes and model replacement at the same row index, live details without invalidating control confirmation, report table and export/copy/context actions, and disabled export when empty.

Linux / Qt 6.10 / GCC `-O2` microbenchmark, 2026-10-03: same data and filter, one update per reference, median of three runs, with notification counts and final values checked. SCL parsing, transport, and QML rendering were excluded; this is not device throughput.

| Points | Before fix | With reference index |
| --- | ---: | ---: |
| 1,000 | 4.63 ms | 0.19 ms |
| 5,000 | 107.15 ms | 1.37 ms |
| 10,000 | 464.99 ms | 2.65 ms |

Each client session maintains one MMS association. A/B switching is explicit, and reconnect is manual. Sustained load and high-rate reporting still require real-device verification.
