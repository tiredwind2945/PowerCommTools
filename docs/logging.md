# Logging

[简体中文](logging.zh-CN.md)

PowerCommTools maintains separate process logs and structured communication logs.

## Process Logs

The GUI process installs `PowerComm::Logging::LogManager` before creating the QML engine. It takes over the Qt categories from Qt, PowerCommCore, and PowerCommTools and writes to disk through a bounded background queue. On normal exit, the QML engine and protocol controllers are destroyed first, and then the log manager drains accepted records.

The default log root is `QStandardPaths::AppLocalDataLocation/logs`:

- Windows: `%LOCALAPPDATA%/PowerComm/PowerCommTools/logs`
- Linux: typically `~/.local/share/PowerComm/PowerCommTools/logs`

There is no persistent project in PowerCommTools. All process logs use the global directory; the application sets no platform log context and creates no `logs` directory alongside SCD, point-table, COMTRADE, or other opened files. Protocol connections and file sessions are runtime identities. Represent them in log content or structured fields where appropriate, not as persistent directory boundaries.

Ordinary logs go to `system/YYYYMMDD.log`. The platform limits each file to 20 MiB by default and retains two rotations, `.1` and `.2`. The application also purges historical logs at startup:

| Directory | Maximum retention | Directory size limit |
| --- | ---: | ---: |
| `system` | 30 days | 200 MiB |
| `communication` | 7 days | 500 MiB |
| `performance` | 7 days | 200 MiB |

Cleanup recognizes only date-named `.log` files and their numbered rotations. It leaves other files and symbolic links alone. It deletes expired logs first, then removes the oldest files if the directory is still over its size limit. Cleanup runs before the log manager starts to avoid racing with background writes from the current process. An abnormal exit or power loss can lose records that have not reached disk.

The IEC 61850 privileged helper does not install its own log manager. It reports errors over IPC to the GUI, avoiding a separate log directory under the administrator account.

## Categories and Default Filtering

Routing recognizes `powercomm.import`, `powercomm.validate`, `powercomm.comm`, `powercomm.sim`, and `powercomm.file` from PowerCommCore, plus `powercommtools.*` from the product. The packet categories are `powercomm.comm.packet.104`, `powercomm.comm.packet.103`, and `powercomm.comm.packet.mms`. Performance categories are `powercomm.performance.*` and `powercommtools.performance.*`.

All builds disable high-frequency packet and performance categories by default to limit sustained disk use; Release builds also disable debug logging. For troubleshooting, override these defaults with Qt's `QT_LOGGING_RULES`. This PowerShell example enables IEC 104 packet logs only:

```powershell
$env:QT_LOGGING_RULES="*.debug=false;powercomm.comm.packet.*=false;powercomm.comm.packet.104=true"
```

Restart the application after setting the variable. Packets are recorded in `communication/YYYYMMDD_104.log`. These are Core text logs: they lack the product communication log model's session, endpoint, correlation, and structured fields. They do not replace a communication log export.

## Structured Communication Logs

`src/services/communicationlog` retains events and raw frames supplied by the current protocol controller. It provides:

- Filtering by channel, session, direction, severity, and protocol fields.
- Correlation between events and frames.
- Full hexadecimal, ASCII, and decoded detail views.
- Bounded in-page buffers, display pause, copy, clear, filtered export, and communication snapshots.
- Match count versus total buffer count, previous/next warning-or-error navigation, frame truncation warnings, and monotonic intervals between neighboring frames.
- A top-right control that collapses the entire card to its title row without affecting collection, buffering, filters, or selection. Full-page log analysis and offline log windows do not offer this control.

The event panel puts **Exceptions only** and **Latest exception** up front. Severity and categories are under **Filter…**, and active filters appear over the list. **Exceptions only** shows both warnings and errors and replaces a specific severity filter. Setting a severity or resetting filters exits this mode.

**Latest exception** finds the newest warning or error in the displayed cache for the current channel and session. A match clears event-side search, severity, category, and correlation filters and opens the details. It preserves the source scope, frame-side search and direction filters, and pause status. With no match, the existing filters and selection remain, and the UI explains the range of the displayed cache and any pending records. It does not force a display refresh while paused.

An empty frame list distinguishes missing correlation scope, pending display refresh, and no filter matches. Only when no frames are retained and none of these restrictions apply does it show the protocol page's current status message. An empty buffer does not establish that a device transmitted nothing or that the protocol captured nothing.

Integrations can group connection attempts through `sessionGroupId`, `sessionGroupLabel`, and `sessionLabel`. A selector appears when retained records have group data. The group, channel, and session constrain both event and frame views. Changing the group clears the individual session selection. Exception navigation respects the current group; resetting filters clears it. Group choices are derived from the displayed cache: pending and evicted records are not indexed separately. The selected group is retained with the export's filter context. Clearing event filters also clears shared group, channel, and session filters, while keeping independent frame filters such as search and direction.

New event and frame counts are acknowledged independently. Scrolling back, expanding an older event, or switching away from one of the lists preserves that list's indicator. Following or jumping to the newest records acknowledges the indicator, but pending batches are not acknowledged early. An adjacent-frame interval uses the preceding visible frame in the current filter and updates as filters or cache trimming change. The interval is computed only when the records share the same timestamp source and monotonic clock. The detail view shows the timestamp source; an adjacent-frame interval is not a request-response duration. If the integration supplies no monotonic timestamp, GUI receive time is used and identified as an observation subject to UI scheduling.

Global search replaces both event and frame queries. Each view shows its own effective query, which can be cleared separately. If correlation navigation makes the two queries differ, the search box explains this. On narrow layouts, exception navigation switches to the event tab automatically. Reaching the beginning or end and finding no exceptions use different messages. An event's full record can be copied with endpoint, correlation, raw detail, time source, and request metadata.

Event search matches metadata names and values, including nested objects, lists, numbers, and booleans. Case-insensitive plain keywords combine with the channel, session, and severity filters. Frame searches still use the original frame fields. Structured request arguments and error context are shown as JSON in event details, preserving zero, false, and empty objects. Error domain and code are shown only when supplied by the source. Full-record copy and JSON export retain metadata and value types.

### Continuous Recording

The continuous recording command under **Export…** writes every event and frame accepted by the controller to disk for extended observation and investigation of intermittent failures.

- Recordings use the default export directory, or `communicationlog/recordings` in the application data directory if none is set. Each recording creates a `rec-YYYYMMDD-HHmmss` subdirectory with rolling parts such as `part-0001.jsonl` and a `session.json` summary. The summary records protocol, start and end times, part and line counts, dropped records, and size in bytes.
- Each line contains one JSON object, `{"kind":"event|frame","record":{…}}`. Record fields match JSON export v2, including UTC and monotonic time sources, correlation IDs, and full frame hex.
- Display retention limits, pause, auto-follow, and filters do not limit recording. It records all accepted records, not just the visible ones.
- A dedicated thread writes the files. The caller only encodes JSON and enqueues up to 100000 lines. A full queue or an unwritable disk drops and counts new lines instead of blocking protocol callbacks or the UI. The status shows the number written while recording and any drops. After stopping, it shows part count, record count, and any write error.
- The default part size is 16 MiB. Use the shared Settings Service key `communicationlog/recordingPartBytes` to adjust it within 64 KiB–1 GiB. These files are protocol-layer JSON Lines, not PCAP/PCAPNG or replacements for link-layer captures.
- A write or flush error stops writing immediately and removes the active-recording status. The error remains visible even if communication continues. The current failed line, remaining queued lines, and lines delivered before shutdown completes count as dropped. Preserve the count and failure reason until another recording starts successfully. The atomic summary includes `finished` and `error` to identify incomplete or failed sessions. On write failure the recorder attempts to truncate the current part to its last complete line. If truncation fails, it warns about an incomplete tail; the reader still validates the file strictly.

### Offline Review

Use the communication log's **More actions → Open offline log…** to open the independent viewer. It accepts the product's v2 JSON exports, individual JSONL parts, or a recording directory's `session.json`. Opening the summary loads adjacent parts in sequence. You can transfer the entire directory to another machine because it never uses old absolute paths from the summary to locate parts. Extract a ZIP diagnostic bundle before opening its communication snapshot or recording summary.

Files load in the background. A successful load replaces the offline document as one operation, and repeat opens are disabled while loading. A damaged file, invalid version, duplicate part number, missing part, or incomplete trailing JSONL line produces an error and preserves the already-open document. The offline viewer reuses filters, exception navigation, correlations, byte and field details, and exports. It neither replaces the live buffer nor changes connections or recording. It retains all imported records without applying the live cache limit again.

**Source and scope** preserves the original export context or recording summary, including omission, clear, and drop counts, failure state, and incomplete markers. A re-export stores that context in `sourceContext`; a zero omission count in the viewer does not mean the original capture was complete. The viewer summarizes known completion state, drops, errors, source cache omissions and clears, and filter scope. Missing information never implies a complete capture. The original context remains in **Source and scope**.

The default input limits are 128 MiB, 200,000 records, and 4096 parts, with a maximum of 16 MiB per JSONL line. Oversized sets are rejected as a whole, not partially imported. To inspect an oversized individual JSONL part, open it in segments of at most 500 records and 16 MiB, bounded by complete lines. You can move to the previous or next segment. Each loads separately, and filter, correlation, and export cover only the current segment. A part lacks the whole recording's summary and does not demonstrate completeness. Prefer opening a file after recording ends to avoid concurrent changes or an unfinished final line. Individual records over 16 MiB are still unsupported. Re-export retains the segment source and byte range. This implementation does not read PCAP/PCAPNG or re-decode protocol bytes.

If the file's size or modification time changes during a load or segment transition, the viewer reports an error and preserves the current content. Stop the recording before reopening in segments. This check cannot detect a replacement deliberately made with the same size and modification time.

### Communication Snapshots and Export Scope

Ordinary event/frame export freezes **the currently displayed records under the active filters** before showing a save dialog. Later traffic, clearing, filter edits, and time spent selecting a destination do not change frozen data. Pending paused records are not included. A write failure keeps the frozen data so the last export can be retried at a new destination. New traffic does not clear a save error.

A **communication snapshot** freezes **all retained and pending records currently accepted by the controller**, including both events and frames. It ignores search and session filters and does not alter communication, pause, or the list state. Confirmation shows the capture time, record count, session scope, and omitted and cleared counts. It also flags records with an unknown session. Canceling the save dialog or a save error preserves the original snapshot. Use the footer's resume-save action or the export menu to retry, or explicitly discard or recapture it.

An offline log with an unsaved snapshot must be saved or discarded before opening another file. The snapshot is only held in memory for the current session. After saving, open it in the offline viewer from the footer or save/open it again from the export menu. The capture boundary is the set already accepted by the log controller, not events still queued in the protocol thread or Qt callbacks. Before writing snapshot JSON, the exporter checks the actual encoded size and count against the offline viewer's default limits. If exceeded, it does not overwrite the target, keeps the frozen data, and asks you to reduce the cache scope and recapture. Encoding and writing occur in the background.

The default bounded cache holds up to 1000 events, trimming to 900 on overflow, and up to 500 frames, trimming to 450. Each also has a 500-record pending queue. The log settings under **More actions** allow retention between 200 and 20000. Lowering the limit trims the existing cache immediately and stores the limit in the shared Settings Service's `communicationlog` group. Pausing display or stopping auto-follow does not prevent eviction. Snapshots cannot restore records that were already omitted or cleared and are not a substitute for continuous disk recording.

JSON exports are objects with `schema: powercomm.communication-log`, `version: 2`, `kind` (`events`, `frames`, or `snapshot`), `context`, `events`, and `frames`. Unlike the older top-level record array, consumers must read the appropriate `events` or `frames` array. The `context` records freeze time and scope, pause state, filters, retained and pending counts, queue omissions, capacity trims, clears, and the first and last record numbers. Correlation filters additionally save the actual protocol, channel, session, and matched record set so the scope is interpretable without another export. Records retain UTC `timestampSource` and monotonic `monotonicSource` and `monotonicClock` separately. When one is missing, the GUI fills it in rather than claiming the other as its source. Store 64-bit sequence numbers and counts as decimal strings to avoid consumer precision loss. TXT includes the same scope information, a readable summary, and complete structured records. Both formats identify their finite-cache source; an absent frame is not proof that it never occurred.

Navigating from a frame to a correlated event clears event-side search, severity, and category and limits results to the frame's protocol, channel, session, and correlation ID. If either identity or correlation is missing, the current filters remain and the UI gives a reason. IEC 104 client interrogation failures preserve request session and endpoint. The server records connection-limit rejections and I-frame T1 acknowledgment timeouts. A timeout includes session, timeout parameters, and whether the connection was retained. A rejection before session establishment has no session ID.

Process logs do not feed `CommunicationLogPanel` directly, and high-frequency frames do not update the UI from the platform's ordinary log notifications. If a separate runtime log page is introduced, consume `LogManager::messageLogged` independently. Never turn plain text notifications into fabricated protocol records.

## User Diagnostics

Settings in the full suite and the title-bar settings dialog in standalone protocol tools offer **Open log directory** and **Export diagnostic bundle**. The default export directory is also the initial location for both ordinary exports and snapshots. If unset, use the system default.

A bundle is a standard ZIP containing `diagnostics.txt` and date-named logs under `logs/system`, `logs/communication`, and `logs/performance`, preserving the hierarchy. `diagnostics.txt` includes app and Qt versions, OS, and export time. Standalone PowerComm104 supplies client and server communication logs explicitly: the bundle adds v2 JSON snapshots of retained and pending data for each side, plus the latest continuous recording if available. No connection or recording needs to stop. The manifest identifies snapshot scope, recording state, frozen file boundaries, and bytes left out. An active JSONL part contributes only complete lines within the frozen boundary.

The recording summary is a snapshot of the recorder's in-memory values; the manifest identifies that source. This avoids reading an active summary and interfering with the recorder's atomic update at stop. If the summary write failed, the bundle can still hold the final error and existing parts. File copies and ZIP generation run in the background; closing the source controller does not alter a frozen job. A size or file-count violation, unsafe file, or read failure is reported explicitly rather than silently dropping an entire recording. Entry points without a communication controller still produce the base content.

Bundles allow up to 16 communication sources and 256 files, with 64 MiB per file and 256 MiB total. Each recording must also satisfy offline limits of 128 MiB, 200,000 records, 16 MiB per line, and 1 MiB for its summary. If there are more than 16 sources, the export still runs. It prioritizes connections with retained or pending data, then fills available slots with empty connections. If more than 16 are nonempty, the first 16 in caller order are included. Omitted sources are listed under `communicationSources.skipped`; the collected snapshots have corresponding `sourceIndex` entries. Evidence is not silently omitted.

A source's `protocol` uses the source display name, including connection names for clients, to distinguish multiple connections for one protocol. A managed connection's `sessionGroupId` embeds a stable connection ID to avoid collisions when logs are combined. The bundle does not include QSettings, point tables, opened documents, or file analysis results. Because platform writes are asynchronous, recent queued process records may not appear in the bundle.

If a persistable diagnostic workspace is introduced with a manifest, root directory, and explicit open/close lifecycle, the product may pass its root to `setContextDirectory()`. Ordinary document tabs and temporary protocol connections are not project contexts.

## IEC 61850 Field Diagnostics

Both IEC 61850 roles write communication events to `powercomm.comm`. Errors carry Core codes and context; client records include session, channel, remote peer, and operation ID. The GUI persists auxiliary-IP errors received via IPC.

To retain full MMS frames, set the following before launch:

```bash
QT_LOGGING_RULES='*.debug=false;powercomm.comm.packet.*=false;powercomm.comm.packet.mms=true' ./powercomm61850
```

PowerShell uses the same rules in `$env:QT_LOGGING_RULES`. Packet logs go to `communication/YYYYMMDD_mms.log` and contain full TPKT hexadecimal and direction. Client records include the remote peer, while libiec61850 server records include IED/AccessPoint. The server's observation point does not include an association ID, so it does not identify a client for every raw frame. The display preview remains bounded: truncation or omission is not protocol loss. Export complete evidence promptly.

| Symptom | What to check |
| --- | --- |
| Cannot associate | Review error events and Core errorCode/context, then verify the local interface, endpoint, COTP/ACSE responses, and timeouts. |
| TCP is connected but the device does not answer | Inspect HEALTH/READ timeouts. The client retains its last snapshot after a timeout disconnect; reconnect manually. |
| Write or control rejected | Confirm remote browsing completed and engineering verification passed, then check the control object, encoding, and SBO mode. |
| Reports differ from readback values | Inspect REPORT and READ identifiers independently. Reports arrive asynchronously; arrival order does not replace device time. |
| Multi-client events appear mixed | Use associationId for connection and report events. When raw-frame identity is unknown, correlate IED/AP and external captures. |
| Auxiliary-IP setup or cleanup fails | Inspect exit code, DAD, readback or rollback errors, and addresses still pending restoration. Do not repeatedly overwrite the recovery record. |
| Large model does not refresh all at once | Automatic refresh covers visible points in batches. A manual batch is limited to 512; filter the list to narrow it. |

Point reading state and local receive time do not represent device q/t. Adjacent-frame intervals do not represent request-response duration.
