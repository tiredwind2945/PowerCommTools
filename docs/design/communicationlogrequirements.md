# Shared Communication Log Requirements

[简体中文](communicationlogrequirements.zh-CN.md)

> V0.4 · 2026-09-08. Approved decisions and the linked layout are implemented. The shared panel supports IEC 104 client/server and IEC 61850 client/server. Later protocol examples specify extension points, not delivery promises. The sections below retain both the original design and later implementation notes; §0.1 supersedes the historical tabbed layout.

## 0. Approved decisions

Keep events and frames independent. Use linked columns at wide sizes and a view switch at narrow sizes. Allow channel and session filtering without mixing clients. Provide raw bytes and parsed details, bidirectional navigation through explicit correlation identities, and a display pause that keeps collection running with added/omitted counts. Include PCAP and PCAPNG export where the records actually contain complete frames and valid link information. The protocol caller supplies a preview limit; there is no implicit 256 B or 512 B default. Bookmarks, annotations, and comparison are outside this round.

### 0.1. Linked layout selected on 2026-09-08

- Show events on the left and frames on the right. Shared search updates both but uses their own matching rules; events do not parse hex. Event controls include Exceptions Only, Latest Exception, severity and category; frame controls include direction, layer, and function. Filters apply immediately, remain visible, and dismiss via their trigger, outside click, or Esc.
- Event selection can enter linked mode by adapter-provided `correlationId` first or explicit `relatedFrameIds`, restricted by protocol, channel, and supplied session. Do not guess from time or text. Default browsing shows all frames. Linked mode with no usable event explains why it is empty. **View All Frames** leaves linked mode; **Reset Filters** also clears the association. Switching events updates frames; a new event must not invalidate a still-visible frame selection. Clearing events clears stale association results. Later evidence navigation behavior is detailed in §16.3.
- Selectors adapt as sources appear or disappear. Hide single-channel filtering; the host page already identifies role and protocol. Only show active channel, group, or session scope in the title. When viewing mixed sources, each row identifies peer, session, and any necessary channel. Use stable filter keys and adapter display labels, falling back to the key when unspecified.
- IEC 104 client/server keep the existing Troubleshooting and Fullscreen/Restore controls. The movable troubleshooting window leaves the point table, parameters, and logs usable. Fullscreen is visual-only and mutually exclusive with troubleshooting. Both preserve browsing state. The host may supply a connection-stage summary; the panel does not derive connection status from raw bytes or strings. See [IEC 104](../iec104.md#communication-logs-and-lifecycle).
- When height reaches 520 px, the approved design supports local details below each column; use a dialog for restricted height. Below 980 px width, use the event/frame switch without replacing the model or selection. At 1440 × 720, the expanded design uses a 60 px title bar, 58 px scope/search/export bar, 56 px column header, 36 px table header, and 37 px rows. Suggested detail starts are about 504 px for events and 382 px for frames; titles and body are 24 px and 15 px. Compact mode has separate sizing.
- Frame details use Summary / Raw Frame / Context. Keep structured fields in context; distinguish unparsed data from a parsing error. Do not invent fields. Copy remains in details; export and clear go in the toolbar. Show a clearable association label. The saved export type is captured when the dialog opens, not when the focus later changes. Export the current filtered results; Clear removes all retained and pending entries of its record type.
- **More Actions → Current Connection Status** shows the host summary on demand. **Log Settings** adjusts visible retention and the starting directory of export/snapshot dialogs without changing export scope or format. Decreasing retention clips the existing UI buffer immediately.
- Follow latest by default. Browsing history pauses the relevant list; Restore Follow enables both sides and a hidden narrow-mode list catches up when displayed. Pause Display is a separate state and does not stop collection. The footer distinguishes pending and unread counts, queue drops and buffer evictions, and retains errors until dismissed or a subsequent operation succeeds. Display state never means a protocol is connected or capturing.
- Keep the panel protocol-neutral: the adapter supplies records and labels. This layout change adds no parser, protocol integration, or correlation producer.

## 1. Background and goals

PointMatchGuide separated connection, association, command, data, and warning summaries from high-rate RX/TX frames. Reuse that pattern in one responsive QML component for accurate multi-protocol, channel, and session attribution, quick movement between an event and its original frame, and bounded memory during sustained input. PowerCommCore remains the protocol and decoding authority.

## 2. Scope

The first shared component covers separate event/frame browsing, scoped filters, text and hex searches, follow and pause controls, one or multiple selection, copy/clear/export, raw/parsed details, explicit correlation, and bounded C++ models with batching and omission counts. The original foundation did not modify existing IEC 104 Client components; subsequent integration is recorded in §16. It does not implement protocol codecs, promiscuous-mode drivers, OS capture permissions, long-term logging, automatic diagnosis, team collaboration, or new protocol handlers. Unsupported adapters in examples test extensibility only.

## 3. Prototypes

Current implementation, with sample data: [linked columns](../images/communicationlog/linked.png) and [compact lower panel](../images/communicationlog/compact.png). Verification is documented in [UI design QA](../designqa.md).

- [Events prototype](../images/communicationlog/prototype-events.png): separate summaries; time, severity, category, source, and summary; search, filter, copy, clear, and follow.
- [Frames prototype](../images/communicationlog/prototype-frames.png): textual and color RX/TX, monospace hex, IEC 104 I/S/U example, summary, size, filters, copy, export, and clear.
- [PointMatchGuide comparison](../images/communicationlog/prototype-comparison.png): the older tab arrangement demonstrates separation and compact rows, adding scope/filters/diagnostic layers; different data makes this a structural reference, not a pixel comparison.

## 4. Information architecture

Provide scope, pause/follow, search, and filters at the top; event and frame views with time, direction/severity, type, summary, source, and association state; expandable structured/raw details; and a footer with observed/displayed/added/omitted counts, throughput, and buffer use. When space is limited, let users open details via a row action or double-click without losing main-list operations.

## 5. Shared record contracts

### 5.1. Communication events

| Field | Requirement and meaning |
| --- | --- |
| `sequence`, `observedAtUtc` | Required: per-source monotonic sequence and observation UTC, rendered in local time. |
| `monotonicOffset` | Recommended: compute adjacent intervals independent of clock correction. |
| `protocol`, `channelId`, `sessionId` | Stable protocol and channel/instance IDs; session required where applicable (TCP, MMS association, or subscription instance). |
| `localEndpoint`, `remoteEndpoint` | Recommended: local IP:port/interface/protocol address; remote IP:port, MAC, IED, or protocol address. |
| `severity`, `categoryKey`, `categoryLabel`, `summary` | Required: Trace/Debug/Info/Warning/Error, stable category key, localized label, one-line summary. |
| `detail`, `correlationId`, `relatedFrameIds`, `metadata` | Optional details, recommended exchange identity, optional frame sequences, and adapter-owned structured fields. |

### 5.2. Protocol frames

| Field | Requirement and meaning |
| --- | --- |
| `sequence`, `observedAtUtc`, `monotonicOffset` | Required per-source sequence and capture UTC displayed with at least millisecond precision; optional monotonic delta input. |
| `protocol`, `channelId`, `sessionId` | Required protocol/channel; session is required for multi-connection or multi-association data. |
| `direction`, `layerKey`, `functionKey`, `functionLabel`, `summary` | Required RX/TX/Unknown, layer, stable function key, readable title, and brief summary. |
| `originalByteCount`, `previewBytes`, `fullDataAvailable` | Required actual size, bounded previews, and complete-bytes availability flag. |
| `correlationId`, `parseState`, `parseError` | Recommended exchange identifier; required unparsed/parsing/parsed/failed/unsupported state; structured reason when failed. |

The detail model supplies field trees and byte spans on demand; never duplicate them across QML delegates.

## 6. Protocol adapter examples

| Protocol | Scope / layers | Filters and detail examples |
| --- | --- | --- |
| IEC 104 | Client connection or server peer; TCP, APCI, ASDU | I/S/U, Type ID, COT; send/receive sequence, CA, IOA, quality, timestamp. |
| IEC 61850 MMS | IED, AccessPoint, association; TPKT, COTP, Session, ACSE, MMS | Associate, Read, Write, Report, Control; Invoke ID, Object Reference, service errors, report fields. |
| GOOSE | Interface, publisher, APPID; Ethernet, VLAN, GOOSE | State changes, retransmission, timeout, parsing failure; MAC, VLAN, APPID, GoCBRef, StNum, SqNum, TTL. |
| IEC 103 | Link, common and device addresses; FT1.2, ASDU | Link control, interrogation, indications/measurements; control field, function type, information number, COT. |
| Other | Adapter-supplied | Retain raw bytes and metadata. |

## 7. Functional requirements

| ID | Priority | Requirement |
| --- | --- | --- |
| CLG-001 | P0 | Show host protocol/role and active channel, connection group, and session scope. |
| CLG-002 | P0 | Servers support an all-session view and individual peers. |
| CLG-003 | P0 | Each row remains correctly attributed after filtering. |
| CLG-004 | P1 | Preserve independent filters/scroll position by scope (see current limitation in §16.2). |
| CLG-010 | P0 | Events show time, severity, category, summary, and source. |
| CLG-011 | P0 | Warning/Error use text or icons, not color alone. |
| CLG-012 | P0 | Log start, milestones, and finish/failure for interrogation, control, association, etc. |
| CLG-013 | P1 | Support Exceptions Only and Latest Exception. |
| CLG-014 | P1 | Event details include associated-frame entry points where known. |
| CLG-020 | P0 | Frames show time, direction, layer, function summary, and original length. |
| CLG-021 | P0 | Explicitly flag preview truncation alongside original length. |
| CLG-022 | P0 | Show all bytes available for the selected frame. |
| CLG-023 | P0 | Filter by direction, layer, and message type. |
| CLG-024 | P1 | Show adjacent-frame timing deltas. |
| CLG-025 | P1 | Wrap or horizontally scroll long raw dumps. |
| CLG-030 | P0 | Search event times, summaries, endpoints, sessions, and protocol fields. |
| CLG-031 | P0 | Search frame summary, type, and hex bytes. |
| CLG-032 | P0 | Hex search ignores case and whitespace: `68 04` equals `6804`. |
| CLG-033 | P0 | Apply search and all active filters using AND. |
| CLG-034 | P1 | Reset filters in one action; show match and total counts. |
| CLG-035 | P2 | Saved filter presets can follow the first release. |
| CLG-040 | P0 | Follow automatically only at the bottom. |
| CLG-041 | P0 | Scrolling up pauses follow and shows N new rows. |
| CLG-042 | P0 | Pause Display does not stop communication. |
| CLG-043 | P0 | Paused buffers stay bounded and count omissions. |
| CLG-044 | P1 | Resume in batches without blocking the GUI. |
| CLG-050 | P0 | Use stable explicit `correlationId` for a procedure. |
| CLG-051 | P0 | From an event, find its first or all related frames. |
| CLG-052 | P0 | From a frame, return to its event or summary. |
| CLG-053 | P0 | Show field name, value, meaning, and validity. |
| CLG-054 | P1 | Highlight a selected field's corresponding bytes. |
| CLG-055 | P1 | Retain original bytes and show failure reason/location where available. |
| CLG-060 | P0 | Copy selected rows; if none, disable or explicitly offer current filtered records. |
| CLG-061 | P0 | Multi-row copy follows display order. |
| CLG-062 | P0 | Clearing the view does not stop communication. |
| CLG-063 | P0 | Late batches cannot reinsert cleared rows. |
| CLG-064 | P0 | Atomic text/JSON writes, with explicit errors on failure. |
| CLG-065 | P1 | PCAP/PCAPNG require complete link-layer frames. |
| CLG-066 | P1 | State whether an export covers a filtered view, the buffer, or the persistent log. |

Automatically select the only active session; with several, display all with source labels. Keep disconnected sessions selectable until their retained history clears and label them disconnected. Aggregate routine high-frequency data into procedure start/count/end summaries. Debounce search by 150–250 ms; do not copy or scan large byte sets on each keystroke. If actual capture can be stopped, name and scope that action separately from display pause. Never invent missing associations. Exports may contain addresses, point values, operator actions, and project identifiers; show scope and never automatically share/upload. Show filtered/retained/pending/omitted counts, optional RX/TX byte throughput, and pause/follow state persistently; omission counts stay visible until acknowledged or cleared.

## 8. Structured details

Present fields, hex (offsets/full available bytes/ASCII/highlights), and context (channel, session, endpoints, time, identity and linked records). An unselected view names its purpose. Request full bytes/parse only on selection; keep list scrolling responsive while loading. Cancel or discard stale parse results when selection changes. Workers do not directly manipulate QML/GUI objects.

## 9. Cache and performance

| Setting | Initial design value |
| --- | --- |
| Event retention | 1,000; clip to 900 when exceeding. |
| Frame display retention | 500 most recent. |
| Pending frame queue | 500; evict oldest previews and count omissions. |
| Inserts per batch | At most 64; one layout/scroll update. |
| Refresh cadence | About 100 ms, subject to platform tests. |
| Preview bytes | Explicit caller choice; no list preview if unset, full details remain available. |

These values are test baselines, not protocol semantics. Future shared settings must avoid per-page incompatibility. Use C++ `QAbstractListModel` subclasses and bounded input queues; do raw conversion and expensive parsing off the GUI thread. Models consume structured adapter data rather than accessing protocol stacks. Cancel staged batches on clear, close, and channel destruction. Use wide unsigned cumulative counters.

## 10. QML and C++ boundaries

`PowerCommCore → Adapter / Controller → EventModel / FrameModel / DetailModel → CommunicationLogPanel.qml`. Core handles wire I/O, state machines, codecs, field definitions, parser output, and reusable error classification. The C++ application manages lifecycle, cache, batches, proxies, correlation, on-demand loading, exports, errors, and settings. QML renders responsive layouts, lightweight selection/filter/follow state, actions/errors, and forwards commands. Never reimplement ASDU, MMS, or GOOSE parsing in QML delegates, controllers, or view models.

## 11. Visual design and accessibility

Use shared Theme colors, borders, and corners. Proposed minimum body font is 11 px and key summaries 12 px, subject to global typography. Use monospace with platform fallback for hex and offsets. Convey severity, direction, and protocol with labels as well as color. Aim for ≥30 px filter targets with hover, pressed, and focus states. Keyboard access covers tabs, filters, select, copy, clear, and details. Suggested shortcuts: Ctrl+F, Ctrl+C, Esc, F3. Provide reduced-motion behavior; motion is never the only cue. Keep primary actions reachable with zoom/narrow windows; secondary filters can move under More Filters.

## 12. Empty and failure states

Cover not started, started with no input, no filter matches, multiple sources, disconnected retained history, paused new data, queue overflow/evictions, truncation, unavailable raw data, parsing progress/failure/unsupported, export success/cancellation/permission or write failures, and repeated open/close or page navigation.

## 13. Acceptance criteria

- **Core interaction:** no runtime QML warnings on open/close/reopen; independent filtering, selecting, copying and clearing; view switching preserves selection/filter state; no cross-session mix; reading history is not pulled to the bottom; accurate pause/add/drop counts, smooth catch-up, explicit truncation/drop/eviction, no stale rows after Clear, and text/JSON scope matches selection.
- **IEC 104:** connection, STARTDT, TESTFR, interrogation, data, and disconnect events; correct I/S/U filtering; I-frame Type ID, COT, CA and IOA from Core; start/ack/data/finish use the same correlation when known; shared UI for client and server.
- **Performance:** bounded models, accurate omissions and responsive UI during 10,000-preview bursts; no cloning frame buffers or GUI-thread protocol parsing; no per-frame layout while hidden; batch catch-up on show; no callbacks to destroyed pages/channels.
- **Accessibility:** keyboard-only navigation and controls, visible focus and textual labels, no persistent clipping, and full access at 1600×1000, 1280×720, and the agreed minimum.

## 14. Delivery phases

1. Shared wide/narrow views, record contracts, bounded C++ models, scope and protocol filters, follow/pause/counts, full raw details, copy/clear/text/JSON, conditional PCAP/PCAPNG.
2. Field trees and byte spans, event/frame navigation, issue navigation, server multi-client validation, and IEC 104 Client integration as a distinct later change.
3. Additional adapters (MMS, GOOSE, IEC 103), filter presets, bookmarks/notes/comparison, and tuning with actual representative traffic.

## 15. Product decisions

| ID | Decision |
| --- | --- |
| D-01 | Per-view details below the list in the design, a dialog when short; §16.3 documents event inline details later implemented. |
| D-02 | No default 256 B or 512 B cap; caller specifies preview limit. |
| D-03 | Proposed display limit 500; persistent logging is separate; decision pending in the original plan. |
| D-04 | Confirmed: pause only display; retain bounded collection and count omitted rows. |
| D-05 | Confirmed: TXT/JSON and conditional PCAP/PCAPNG. |
| D-06 | Confirmed detail entry first; protocol fields come from adapters, not the foundation. |
| D-07 | Suggest default-static, brief changes only; pending. |
| D-08 | Revisit bookmarks and notes in phase three. |

## 16. Implementation status

The reusable `CommunicationLogPanel.qml` uses bounded C++ lists for records and fields. Adapter-driven filters support channel/session scope, separate event/frame conditions, hex, multi-select, and correlation. Batch insertion is incremental until filtering or capacity cropping requires a reset, protecting position, focus and selection. Follow/pause/omissions, latest exception, hit/retained counts, and adjacent monotonic intervals are implemented. The controller supplies an enqueue monotonic offset when the adapter lacks `monotonicOffsetUs`; compare times only when their sources/time bases are comparable. Raw details support wrap/scroll and show retained versus original byte counts.

TXT, JSON, PCAP and PCAPNG exports require the appropriate context. PCAP/PCAPNG options appear only when every selected visible frame is complete and has a valid link type; PCAP requires a single link type. The exporter validates again. `CommunicationLogExporter` holds translatable messages; the controller snapshots/validates/reports, `CommunicationLogExportCoordinator` encodes and writes off-thread, and `communicationlogcopytext.h` shares clipboard and hex/ASCII formatting.

IEC 104 client buffers events/errors and RX/TX observations separately. MMS uses association-attempt sessions and correlation for association, browse, read, write, commands, report control and GI. The server correlates GI start/finish; when exactly one association is active, observations can be assigned to it. MMS bulk reads aggregate start/summary but preserve individual failures; client reports aggregate by reportId in one-second windows with item count, latest SqNum and overflow indicators. Server capture preview omissions produce periodic warnings.

### 16.1. Core evidence limits

Core `FrameObservation` supplies IEC 104 frame classes and the available Type ID, COT, CA, IOA and parsed fields. Preserve validated headers and unknown information elements without saying fully parsed. MMS server provides `TrafficFrameFunction` / `TrafficFramePreview`; the client has only `mms` / `raw` in this scope. Because preview lacks association identity, leave the server session blank when several are active. `parseError` currently lacks failed-byte offsets; byte spans and failure position cannot be supplied by inventing them.

### 16.2. Shared state (CLG-004)

The IEC 104 page and the analysis view share one `CommunicationLogController` session, so filters, selections, pause and follow state are synchronized, not separately retained by scope. Preserve adapter-provided `sourceText`, `fields`, `observedAtUtc`, and `monotonicOffsetUs` where supplied; otherwise do not infer the source or fields. Enqueue UTC is a fallback, not adapter capture time. Searchable Core fields include names, values and descriptions. No single-frame list hex is generated while `previewByteLimit` is unset.

### 16.3. Evidence navigation

Event details expand directly below the selected row, use a continuous marker, and expose Related Frames and Same-session Context only where identities support them. No unsupported waiting-window evidence is manufactured. Navigation from event to frames preserves public scope and event filters but resets frame-specific search/direction/layer/function; narrow view switches to frames and wide view keeps details visible. Follow pauses on that frame list. From frame to event, clear event and public filters, then constrain by the frame's protocol/channel/session/correlation if known; otherwise retain the prior filters. Association is explicit; nearby UTC only chooses the scroll target among retained rows within a known session (tie: earlier row). Missing identity or evicted evidence must not widen to global search. Show mode and empty reason, and let users return to all frames or jump back to newest. Track unread counts independently for both lists; hidden or paused rows are not pre-acknowledged.

IEC 104 uses Core exchange identity, explicit client request IDs for actual TX and confidently matched RX, and `operationId` to group multi-step operations. Server commands/interrogations carry exchange IDs. Do not give every frame during commandBusy a shared ID or assume the next transmit is a confirmation. Repeated requests, late echoes, and Core observation limits may keep raw frames/context without association. Legacy structured input without an exchange ID may backfill only corresponding request RX by protocol/channel/session/exact bytes, including pending rows. Invalid frames/causes cannot inherit a command identity. `frameAssociationNote` explains these limits; zero associated TX/RX is not proof no traffic occurred. The IEC 104 manual connection and its auto-retries share a connection group, each attempt has a separate session/sequence. New manual connects create another group. Group switching clears an attempt filter. Modbus TCP connect and RTU open start new log sessions; a failed attempt has no established identity.

### 16.4. Reviewable snapshots and exports

A snapshot freezes all retained and pending records, while ordinary export freezes currently displayed filtered results, before the save dialog. Explain mixed-session scope and bounded history. Failed writes preserve the frozen result for retry; cancelling a snapshot save leaves it available and new capture requires confirmation before discarding it. Successful saves can open offline, after checking record count and JSON size limits. Later traffic does not alter the snapshot or hide a failed-save warning. JSON v2 preserves exact scope, filters, pending/omitted/cleared counts and first/last sequences; TXT retains scope and complete records. See [Logging](../logging.md). A bounded snapshot cannot recover evictions or prove continuous recording; an observed TX does not prove delivery.

Details distinguish context and evidence, placing session/correlation below the title. Context includes both endpoints, request parameters/states and error source; evidence includes TX, RX, parsing, connection state and evidence scope. Stack rather than drop fields at narrow sizes; show Not Recorded per missing value; preserve error code 0. Metadata keys such as `failureStage`, `requestParameters`, `requestState`, `errorSource`, `connectionState`, and `errorCode` are producer facts. A connection state is a historical snapshot and cannot be backfilled with the current status. Suppress raw detail only if it exactly repeats the summary. Count parsed/error/unknown associated RX separately and exclude TX. Associated RX does not prove a valid protocol response. The preview lists the first three associated TX layers/IDs. Full evidence stays under Related Frames. Counts use retained records independent of search; pending and clipped history are flagged when present.

IEC 104 server GI events use Core `interrogationEvent`: received, accepted, submission progress/completion, rejected, timed out, interrupted. The `GI-session-requestID` identity retains peer, CA/QOI/COT/TEST/PN, snapshot count and monotonic timing. `submissionProgress` is submitted/planned ASDU count, including ack/end, not transmitted frames; show it only once the plan exists. `pointCount` and `elapsedMs` describe the snapshot size and elapsed time. Backfill the request only by session/bytes and never associate responses by time alone. Avoid duplicate legacy completion text for structured GI; nonstructured operations such as counter interrogation continue on their existing path. Rebuild Core and its application consumers. Ordinary service events retain listening endpoint/state without inventing a peer. Expansion pauses event follow, uses internal scrolling for long content, and hides navigation where identity is missing. None of this proves network delivery.

## 17. Verification record

The shared resource is registered in PowerCommTools. The isolated QML component rendered offscreen without runtime warnings. Tests covered bounded storage, scope/text/hex filters, multi-select, paused queues, omission counts, invalid rows, association and details, and TXT/JSON/PCAP/mixed-link PCAPNG with incomplete-frame rejection and format headers. The `communicationlog` verification passed 1/1; this record did not build or launch the host application.
