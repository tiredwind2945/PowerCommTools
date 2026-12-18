# PowerComm104 Communication Diagnostics Roadmap

[简体中文](iec104diagnosticrequirements.zh-CN.md)

> V1.0 requirements draft · 2026-10-26
>
> Audience: commissioning engineers, product, development, and test teams.
>
> Implementation baseline: phase 1 source and related tests are complete. The later phases are not delivered.

## 1. Goals and phases

Given a capture file, a commissioning engineer should be able to determine where IEC 104 communication stalled, inspect evidence for each finding, and hand the originals to another reviewer. Offline analysis of external captures comes first, followed by optional live interface capture.

Phase numbers in this roadmap are independent of the older [shared communication log requirements](communicationlogrequirements.md). Follow [Architecture](../../ARCHITECTURE.md); this roadmap does not change module boundaries.

| Phase | Deliverables | Status |
| --- | --- | --- |
| 1 | Reliable recording failure state, standalone offline JSON/JSONL review, diagnostics bundle for communication evidence and environment metadata | Source and related tests complete |
| 2 | PCAP/PCAPNG import, flow separation, TCP reassembly, IEC 104 decoding, exchange timeline, diagnosis report | Priority scope |
| 3 | Optional live capture, interface and target filters, rotating files, evidence retention before and after failures, Wireshark integration | After phase 2 |

See [Logging](../logging.md) for phase 1 formats, recording limits, and entry points. Phase 2 continues to read these files and neither converts existing JSON/JSONL into packet captures nor replaces live protocol connections or continuous recording.

> Status on 2026-10-26: Core has `PowerComm::Capture` for link/IP/TCP decoding and TCP payload reassembly (see `powercommframework/core/ARCHITECTURE.md` §4.4), and `PowerComm::Iec104::ApduSplitter` for splitting an ordered byte stream into APDUs and calling `describeFrame`, with packet provenance and alignment discard markers (§4.5). Offline documents, flow timelines, and diagnostic reports in Tools are not implemented. Phase 2 remains in progress.

## 2. Evidence types and diagnostic limits

| Evidence | What it shows | Limits |
| --- | --- | --- |
| Application APDU log | TX/RX APDUs from the stack, IEC 104 fields, application events, and request associations | TX observation does not prove transmission through an interface. Actual TCP segmentation, ACKs and windows are not available. |
| External or local real capture | Network packets, TCP flags, sequence numbers, windows and payloads visible at the capture point | Single-sided visibility, filters, truncation and capture gaps may affect findings. |
| APDU derived from a capture | A complete IEC 104 frame and exchange context after reassembly | Must link to original packets; a derived frame does not replace them. |
| Capture generated from APDUs | A converted file for browsing application frames in other tools | Added network headers and TCP sequence numbers are synthetic and cannot establish network behavior. |

Record container format separately from acquisition provenance. A `.pcap` or `.pcapng` extension does not make a file a real capture. Wireshark’s [`text2pcap`](https://www.wireshark.org/docs/man-pages/text2pcap.html) can generate synthetic headers; distinguish converted data from interface capture.

Findings must distinguish at least **observed**, **suspected anomaly**, **insufficient evidence**, and **unsupported**. Include supporting packet IDs, APDUs, time ranges and rule references. Failure to observe a response does not prove the peer failed to send one or that the device is faulty. TCP retransmission and sequence findings from a capture do not establish physical packet loss. See [Wireshark TCP analysis](https://www.wireshark.org/docs/wsug_html_chunked/ChAdvTCPAnalysis.html).

## 3. Field scenarios

| Scenario | What the user should see |
| --- | --- |
| TCP will not connect | Captured SYN, SYN/ACK, ACK, RST evidence, distinguishing refusal from no reply observed in the capture window |
| Connection but no application data | Separate TCP, STARTDT, general interrogation (GI), latest data and TESTFR stages |
| Incomplete GI | Request, confirmation, data and termination; show missing stages, negative confirmation, or capture-boundary limits |
| Command or setpoint failure | Correlate select, execute, cancel and replies; identify CA, IOA, type, S/E, PN/TEST and elapsed time |
| Intermittent timeout or disconnect | Aligned TCP and IEC 104 timelines with RST/FIN, suspected retransmissions, zero windows and last valid APDU |
| Unexpected value, quality or timestamp | Navigate from decoded field to APDU, then to contributing packets and byte ranges |
| Heartbeats only, but apparently healthy | Separate link activity, data transmission state, GI outcome and freshness; do not declare application data healthy from aggregate counts |
| Hard-to-reproduce failure | Rotate files, retain available windows before and after a trigger, and export evidence |

Protocol acknowledgment is a protocol-stage observation, not proof of physical execution. Show ambiguity when multiple requests cannot be matched uniquely.

## 4. Phase 2: Offline capture analysis

### 4.1 Entry and document lifecycle

| ID | Required behavior |
| --- | --- |
| OFF-01 | Add a standalone PowerComm104 offline mode that opens files without starting a client, listener or device connection. Client and server modes can also open an independent offline window without changing mode. |
| OFF-02 | Support local PCAP and PCAPNG; retain the JSON, JSONL and session.json entries. Identify by content and report extension mismatches. The first release excludes compressed captures and remote URLs. |
| OFF-03 | Show path, size, SHA-256, parser version, interfaces, original and analyzable packet counts, time range and evidence limits. Hash and parse the same frozen input, not separate versions of the source. Identical input, options and rule version produce identical APDUs and findings. |
| OFF-04 | Read, parse network layers, reassemble, decode IEC 104, and generate reports in the background with progress and cancel. Failure or cancellation preserves the existing document; success replaces it atomically. |
| OFF-05 | Define lifecycle for reopen, retry, navigation, window close and shutdown. Closed or superseded tasks must not publish results. Offline actions do not modify online connections, logs or recording state. |

The first release publishes one offline document per window; merging captures and cross-file clock alignment are out of scope. Closing while loading cancels and releases background resources without waiting on a GUI callback. Snapshot files that may be appended to or replaced before hashing and parsing. If consistency cannot be guaranteed during snapshotting, fail or retry explicitly; never publish mixed versions.

### 4.2 Container and network-layer support

Reuse Core's `PowerComm::Data::CaptureParser` for interfaces, original packets and timestamps in PCAP/PCAPNG. It does not perform decoding or TCP reassembly. Reuse `PowerComm::Iec104::describeFrame()` for a complete APDU.

| Item | Phase 2 requirements |
| --- | --- |
| PCAP | Both endiannesses and microsecond/nanosecond timestamps; retain captured length and original length. |
| PCAPNG | Multiple sections and interfaces, varying link types and timestamp precision. Browse packets without timestamps, but do not calculate intervals for them. |
| Link layer | Ethernet, VLAN, Raw IP, Linux cooked v1/v2; show support status per interface. |
| Network layer | Unfragmented TCP over IPv4 or IPv6. Check IPv6 extension header boundaries; identify unsupported headers. |
| IP fragmentation | No IP fragment reassembly in the first release. Show and mark unsupported packets; do not pass them as complete TCP payloads. |
| Other links or protocols | Retain originals and explain lack of support; do not label unsupported traffic as analyzed IEC 104. |
| TLS/other encrypted data | Show recognizable connection metadata; do not promise decryption or recovery of encrypted APDUs. |

Default to TCP port 2404. Allow other ports or explicitly analyzing a selected flow as IEC 104. TCP traffic, or an occurrence of `0x68`, does not automatically identify that protocol.

### 4.3 Flow isolation and TCP reassembly

| ID | Required behavior |
| --- | --- |
| TCP-01 | Isolate reassembly by endpoints, connection generation and direction, including reconnections reusing the same 4-tuple. Keep interfaces separate unless there is evidence supporting a merge. |
| TCP-02 | Handle APDUs spanning segments, segments containing multiple APDUs, out-of-order or duplicate segments, identical retransmissions, and 32-bit sequence wrap. Do not duplicate APDUs on retransmission. |
| TCP-03 | Explicitly report gaps, truncation, conflicting overlap, memory limits and captures starting midstream. Do not zero-fill unknown bytes, skip across holes and join, or present an incomplete frame as whole. |
| TCP-04 | Preserve raw packets, not their reassembled replacements. Link each APDU to one or more packets, payload ranges and direction; retain duplicate and retransmission provenance. |
| TCP-05 | Record TCP sequence/ACK and IEC 104 N(S)/N(R) separately and label their layers. Version and explain rules for possible retransmissions, disorder and zero windows. |
| TCP-06 | Without a captured handshake, mark the start unknown; if direction roles are unknown, show endpoints A/B. Distinguish FIN, RST, truncated files and capture end without inventing a close packet. |

Only pass complete reassembled APDUs to the decoder. A TCP payload need not equal one application frame, and missing capture data can prevent reassembly. See [Wireshark reassembly](https://www.wireshark.org/docs/wsug_html_chunked/ChAdvReassemblySection.html).

### 4.4 IEC 104 decoding and exchange timeline

| ID | Required behavior |
| --- | --- |
| IEC-01 | Reuse Core for I/S/U, N(S)/N(R), Type ID, COT, CA, OA, IOA, PN/TEST, values, quality and timestamps. For an unknown ASDU, keep verified headers and original bytes and mark the unsupported payload. |
| IEC-02 | For each flow, show TCP setup, STARTDT, STOPDT, TESTFR, GI, clock synchronization, commands and disconnection. Mark missing prerequisites and capture-boundary cases incomplete. |
| IEC-03 | Match GI, commands and synchronization using protocol fields and unambiguous session order. Do not infer unique matches from timing or labels where concurrent or repeated requests or missing evidence make them ambiguous. |
| IEC-04 | Summarize negative confirmations, sequence errors, suspected missing acknowledgments, unfinished procedures, no valid application data, and parsing failures. Each item links to evidence. |
| IEC-05 | Report the threshold source for offline timeout findings. If site T1/T2/T3 or k/w are not provided, do not claim defaults match the device. Compare elapsed time only within a sufficient, clock-comparable window. |
| IEC-06 | Filter the timeline by flow, endpoint, time, I/S/U, type, COT, CA, IOA and anomaly type. Navigate between events and APDUs, and between APDUs and original packets. |

Distinguish “no confirmation observed,” “insufficient observation time,” and “user threshold exceeded.” For segmented APDUs, retain start and completion packet times. Do not invent precision when timestamps are absent or the clock source is unknown. Correlating times across interfaces or between application logs and captures is a clue, not proof of request association.

### 4.5 Troubleshooting results and handoff report

Update live troubleshooting to show TCP, STARTDT, GI, latest application data, TESTFR and latest anomaly for the current connection generation. Cumulative counts are statistics only; heartbeats and old data alone do not prove current application health. Allow a configurable freshness threshold; if unset or inapplicable, show not evaluated.

Export offline results as JSON and readable TXT: source hash, filter scope, options, rule versions, session and exchange summaries, anomaly rationale, packet and APDU references, unsupported data, and evidence gaps. Use the existing diagnostics bundle service to add the report and explicitly selected captures, not other files in the folder. Packet subset export preserves interface and time information; the manifest lists original number mappings and omissions.

Treat originals as read-only. Save reports and derived files atomically to a new path, preserving earlier target output on cancellation, write failure or non-writable destination. If a capture exceeds bundle capacity, prompt users to hand it off separately rather than truncating it silently or bypassing limits.

## 5. Phase 3: Optional live capture

### 5.1 Capture and UI

| ID | Required behavior |
| --- | --- |
| CAP-01 | List the backend, interface ID, name, addresses and link type. Require an explicit choice of interface and target; show the effective filter and destination before starting. Explain permission, backend and interface failures. |
| CAP-02 | Default to the user-selected host and TCP port, with editable advanced filtering. Ports are not restricted to 2404. Invalid filters must not silently fall back to unrestricted capture. |
| CAP-03 | Support start/stop and show actual capture state, duration, bytes written, packets, drops and failure reason. Unsupported metrics are unknown, not zero. Pausing display does not stop capture. |
| CAP-04 | Write PCAPNG in bounded rotating files with interface, timestamp source, filter, truncation length, start/end times, backend version and stop reason. |
| CAP-05 | Support manual retention and explicitly enabled error triggers. Protect available pre-trigger files and capture the post-trigger window. Rotation must not overwrite protected evidence. |
| CAP-06 | On disk full, permission loss, interface loss, process failure or stop failure, clear the active state, preserve completed files and keep the error visible. Start, stop, retry and exit must be safe to repeat. |
| CAP-07 | Capture lifecycle is independent of IEC 104 connections. Capturing, navigating, or reading closed segments does not change protocol connections or operations. On application exit, end its own capture tasks explicitly. |
| CAP-08 | Provide Open in Wireshark and evidence export. Capture and saving work without Wireshark; analyze active output using closed segments or frozen copies. |

Initial triggers are manual, abnormal disconnection of the current session, Core timeout events and recording failure events. Enable each automatic trigger separately, configure a cooldown, and record the source. Do not poll UI display text for triggers. Preserve existing evidence and mark capture aborted if it fails; do not promise a post-trigger window.

Rotation capacity limits the pre-trigger window. Show the requested and actual time coverage. Early capture or traffic overwriting older segments may shorten the pre-window, so report what is missing rather than promising a fixed span. The saved files may contain some boundary-adjacent packets; the manifest must show actual coverage.

### 5.2 Backend and deployment

Initially evaluate the user's installed [`dumpcap`](https://www.wireshark.org/docs/man-pages/dumpcap.html) as a separate interface capture process. Tools manages lifecycle, status and files. Verify compatibility for options and versions supporting capture filters, PCAPNG and file rotation.

Invoke the exact executable path with argument lists, not shell concatenation of paths or filters. Stop only processes created and verified as owned by this application. Keep permissions local to the capture backend, not the entire administrator GUI. Verify dependency, interface and privilege behavior separately on Windows and Linux; a missing backend must not affect protocol work or offline analysis.

Do not automatically install or bundle Npcap initially. Validate licensing and record origin, version and license before redistributing a driver or third-party capture application. See [Npcap redistribution](https://npcap.com/oem/redist).

## 6. Limits and responsiveness requirements

These are initial acceptance baselines, not a statement that PCAP analysis or live capture is currently available.

| Resource | Initial requirement |
| --- | --- |
| One offline file | Up to 128 MiB, 200,000 original packets and 4,096 interfaces, matching Core container limits |
| Connections and results | Up to 4,096 connection generations and 200,000 derived APDUs; anomalies must also be bounded, with omissions reported |
| Reassembly memory | Up to 4 MiB per single direction on one connection, 64 MiB total; include incomplete fragments, holes and metadata |
| Exceeding limits | Fail explicitly or publish results marked incomplete; do not report partial analysis as success for the whole file |
| GUI response | Show progress and allow cancellation; no parsing, reassembly, or large report serialization on the GUI thread |
| Cancellation | Acknowledge within 1 second and stop growing output; signal completion of thread cleanup and block stale results |
| Benchmark | On a recorded 4-core, 8 GiB, SSD reference machine, a release build must analyze a maximum-size sample in 60 seconds or less with at most 1 GiB incremental memory; record input and measured results |
| Default rotation | Rotate at 60 MiB or 100,000 packets, whichever comes first, up to 16 segments. Protected evidence has a separate 1 GiB cap and total default capture budget is 2 GiB; stopping or requesting cleanup must not delete protected evidence. |
| Default failure window | Request 5 minutes before and 60 seconds after a trigger, configurable. Traffic and rotation capacity limit actual coverage. |

Leave rotation headroom for packet boundaries and container headers, meeting both offline byte and packet limits. Default segments should also fit the diagnostics bundle 64 MiB per-file cap; dense small packets must not generate segments over 200,000 packets. Continuous TCP flow analysis across segments needs a later bounded streaming interface. Until then, connections beginning or ending within a segment are incomplete, without promising whole-directory reassembly. Existing diagnostics ZIP file count, per-file and total limits still apply; see [Logging](../logging.md).

## 7. Responsibilities and prerequisites

| Component | Responsibility |
| --- | --- |
| PowerCommCore Data | PCAP/PCAPNG read, format and bounds validation, interfaces and original packets, with no IEC 104 dependency |
| PowerCommCore shared communication | Network parsing, TCP reassembly, APDU splitting and decoding, and reusable IEC 104 exchange rules |
| Tools IEC 104 module | File and capture workflows, analysis parameters, connection list, timeline, report UI, and product state |
| Tools communication logging | Reuse event/frame/field models, filtering and export. Consume adapted records without decoding network or protocol bytes. |
| Tools diagnostics service | Accept explicitly supplied reports, original evidence references and value snapshots, within the current bundle limits |

Before phase 2, complete Core's public network decoding and TCP reassembly APIs and provide bounded, cancellable reading, reassembly and analysis with progress reporting. `CaptureParser::parse()` currently reads an entire file synchronously; ignoring a late background result is not prompt cancellation. Build and regress new Core functionality independently under Qt 6 before integrating it. Do not duplicate protocol stacks, TCP reassembly, or capture parser logic in Tools.

Specify public targets and directories in implementation design. Data containers must not depend on IEC 104. Pass only value types or clear read-only handles between threads; worker threads do not touch QML. Large data sets use C++ models, shared business rules do not pile up in controllers, and configuration uses the Settings Service. Update architecture and specialty documentation when implementation changes ownership, interfaces or lifecycle; this roadmap does not override architecture.

## 8. Acceptance tests

| ID | Input or action | Pass criteria |
| --- | --- | --- |
| A-01 | PCAP endianness and microseconds/nanoseconds; PCAPNG sections, interfaces and timestamp-free packets | Accurate interface, lengths and time sources; unsupported items explicitly marked |
| A-02 | Invalid headers/blocks, truncation, limits, non-local URLs, source changes during reads | Clear error and no crash; keep existing document. Successful SHA-256 matches parsed bytes, with no mixed-version or falsely complete results. |
| A-03 | APDU split into segments; multiple APDUs in one segment | Expected independent byte and frame counts and recovery of contributing packets |
| A-04 | Disorder, duplicates, identical retransmissions and sequence wrap | Correct reassembly, no duplicate APDUs or cross-direction joins |
| A-05 | Gaps, conflicting overlap, truncation, midstream capture and reused 4-tuples | Gaps and conflicts visible, no invented APDUs or generation mixing |
| A-06 | VLAN, IPv4/IPv6, Linux cooked, unsupported links, IP fragments | Support matrix observed and unsupported evidence excluded from completed protocol exchanges |
| A-07 | Normal and abnormal STARTDT, TESTFR, GI, clock synchronization, select/execute/cancel | Show actual stages and negative, missing or ambiguous evidence; protocol acknowledgment is not actual device operation |
| A-08 | Heartbeats only, old-session data, and no application data in a new session | A nonzero total does not pass current health; thresholds and rationale are visible |
| A-09 | Cancel, reopen, retry after failure, navigate and close during loading | Responsive GUI, no stale writes, existing document and live connection preserved |
| A-10 | Report and packet subset export, unwritable disk and ZIP limit | Original source and packet numbers traceable, old files preserved on error, never silently drop original evidence |
| A-11 | Wireshark interoperability and golden fixtures | Real captures open; APDU bytes match independent fixtures and differences are explainable |
| A-12 | Live start/stop/retry, absent backend, no privileges, interface loss and disk full | Actual state reflected, durable errors, and unchanged IEC 104 connection |
| A-13 | Rotate with large packets and dense small packets, overwrite, manual and automatic triggers, protected budget exhausted | Output segments obey byte and packet limits and open in offline reader; preserved evidence not overwritten; actual before/after coverage and omissions shown; total budget enforced |
| A-14 | Windows and Linux with and without Wireshark | Dependencies and permissions behave explainably; offline analysis does not depend on Wireshark installation |

Core tests cover repeatable container reading, network decoding, reassembly and exchange rules. Tools tests cover asynchronous lifecycle, models, filters, exports and QML entry points. Add a repeatable localhost TCP integration test for live capture; field captures and manual Wireshark checks are supplementary. Performance verification records hardware, OS, release settings, fixture size, elapsed time, peak memory and cancellation timing. A successful build is not a functional test.

## 9. Out of scope for the first release

No frame replay, automated commands to field devices, capture payload modification, network fault injection, full protocol conformance certification, general-purpose Wireshark replacement, TLS decryption, or cross-site multi-file automatic clock alignment.

Converting APDUs into PCAP/PCAPNG is a separate optional requirement, not part of phases 2 or 3. If added later, label the entry point, file metadata and report clearly as “generated from application APDUs.” Preserve original ordering and time sources; do not report synthetic TCP headers as real retransmissions, RTT, windows or network loss. Determine the output format after Wireshark interoperability tests.

Phase 2 is complete when a real capture can be imported without connecting to a device, supported IEC 104 exchanges can be correctly reassembled and interpreted, and a traceable report can be handed off. Phase 3 adds optional capture and bounded retention, with separate acceptance for each phase.
