# IEC 61850 Server Implementation

**English** · [简体中文](iec61850server.zh-CN.md) · [日本語](iec61850server.ja.md) · [한국어](iec61850server.ko.md) · [Français](iec61850server.fr.md)

The server simulates IEDs from SCD, ICD, or CID files on the local machine. Core's libiec61850 backend provides the MMS service; a privileged helper in this module configures the hosting adapter and secondary IPs. Simulated values and client writes are matched through Core's exact APIs. The product module does not duplicate a protocol stack.

In standalone PowerComm61850, the title-bar Documentation Center covers server operation, client operation, and file viewing. On first entering Server mode, select a model file. Subsequent entries load the last successfully opened file asynchronously. The common settings service stores the path. Loading errors show the reason and allow choosing another file; cancelling still leaves the page's Load Model action available. Restoring a model never configures networking or starts service, and does not affect Client or File Viewer mode.

## Directory and responsibilities

- `src/modules/iec61850/server/`: `Iec61850ServerController`, adapter and service-address models, the page, the pre-start network dialog, and the `iec61850networkhelper` privileged helper.
- CMake target: `powercommtools_iec61850server`. The helper and application share a library; `isIec61850NetworkHelperInvocation()` dispatches the helper in `main()` before creating the GUI.

## Point table and classifications

Rows are identified by AccessPoint, domain, and reference. Multiple AccessPoints of an IED can publish identical references; the server uses the tuple to disambiguate and update simulated values. Domain naming follows the client: `LDevice@ldName`, falling back to IED name + inst. Signal, measurement, control, and setpoint classifications and attribute filtering live in `common/iec61850modelmapping`. AnalogueValue setpoints list actual writable children (`setVal.f` / `setVal.i`) rather than dropping the category.

On start, displayed-IED changes, and network recovery, reread model values asynchronously with Core's `requestDataRead()`. Batches contain at most 48 points. The GUI applies copies without waiting for the protocol thread. Request IDs discard results for a previous IED or from before a stop. Updates use the reference index and then validate AccessPoint and domain.

## Pre-start network configuration

1. `prepareNetworkConfiguration()` validates the model and lists physical adapters (excluding virtual ones) and the MMS service addresses Core parsed for networks A and B. Valid addresses on the selected side are checked by default.
2. Before any network change, `applyNetworkAndStart()` performs read-only checks. It rejects either case without elevating or altering the network:
   - The address duplicates an existing local IPv4 address, including the adapter's primary address. A leftover secondary `/32` on the same adapter is reusable, not a conflict.
   - The address is not on the hosting adapter's subnet, using the adapter's own netmask. A `/32` does not establish a subnet. Installing a secondary address does not make cross-subnet simulation reachable on the link; this includes selecting network B addresses with only a network A subnet on the adapter.
   The dialog `Iec61850NetworkConfigDialog` groups rejection reasons by type, with one subnet summary rather than per-IED repetition. Changing adapter or addresses clears the message and allows retry.
3. On Windows, a pre-elevation `SendARP` check identifies responding addresses on the local link and rejects them with the observed MAC address. At most eight probes run concurrently with a 700 ms budget. An address that does not answer is passed to DAD after addition; no answer is not proof of freedom. Normal startup therefore adds about 0.7 seconds without blocking the UI.
4. After the checks, a background task starts the helper, adding only selected secondary `/32` addresses. Existing addresses, DHCP, gateway, and DNS stay unchanged. After successful readback the model and IED filters are sent to Core.

The unified log (`IEC61850 startup`) records secondary IP setup, protocol stack startup, and total time separately. The UI shows how many IED services are starting during protocol startup rather than retaining the previous network message.

Loading creates a temporary immutable model snapshot used by the display and by Core. Removing or overwriting the original does not change the loaded model. The libiec61850 backend parses the DOM once per start and shares it across IEDs and AccessPoints. A missing or invalid explicitly supplied SCD is rejected rather than replaced with a minimal model.

The network dialog sets the MMS connection limit per IED and AccessPoint to 1–64, default 5. Settings Service saves the limit; it cannot change after starting.

## Privileged helper and recovery records

- Windows uses a restricted named pipe with both process identities verified. Linux uses standard pipes with `pkexec`. The helper does not install a process log manager; errors return over restricted IPC.
- Before modifications, an admin-only writable volatile recovery record is stored in an HKLM volatile key on Windows or a state file under `/run` on Linux. It contains addresses to remove and the owner identity. Both platforms use the same byte format (`encodeIec61850RecoveryRecord` / `decodeIec61850RecoveryRecord`).
- The owner is the GUI process path and PID. The helper validates request ownership; helper exit does not release it.
- The next network operation recovers leftover addresses first. `iec61850MayTakeOverRecovery` refuses any record owned by another live instance.
- Interfaces are located by index. If the index changed and the system name still exists, `iec61850ResolveRecoveryInterface` uses that name. A record for a missing adapter is cleared before continuing.
- `iec61850KeepsRecoveryRecord()` retains records when networking changed and cleanup is required at stop, or the operation failed. Successful intentional retention clears the record. Failure rolls back in reverse order. Only addresses confirmed removed leave the recovery set; unsuccessful deletions and errors remain for cleanup or retry.
- All helper-reported changed addresses must belong to the current request (`iec61850ChangedAddressesWithinRequest`).

## Startup, stop, and close

- UI startup always calls `prepareNetworkConfiguration()` followed by `applyNetworkAndStart()`. The simple `start(address, port)` listener skips network setup and is only for automated tests, not exposed to QML.
- Stop removes added IPs according to settings. Close chains stop, cleanup and `closeReady()` through `requestClose()`; QML does not execute system commands.
- Cleanup failure must not trap the app open. `networkCleanupFailedOnClose` offers retaining addresses and exiting, or retrying cleanup. Retaining addresses leaves the secondary IPs and privileged recovery record for the next start or stop. `closeKeepingNetworkAddresses()` applies only to this exit; new operations obtain fresh cleanup authorization.
- While serving, adapter and addresses are read back regularly; interruption requires two consecutive failures. The point table marks data stale until recovery triggers fresh asynchronous reads. Successful cleanup does not clear earlier startup errors.
- The toolbar shows the effective adapter and service addresses (`activeServiceAdapter` / `activeServiceAddresses`) and clears them after cleanup. Models without a `Communication` service address cannot start; manual addresses are not supported.

## Simulated values and client writes

- Single click inspects object details; double-clicking an editable signal or measurement opens simulation editing. Read-only rows remain inspectable. Filtering, switching categories, and switching IEDs clear prior selection and editing. Collapse or expand details using the header icon; when collapsed, the restore arrow appears to the right of the point-type tabs. Presets made while stopped are visible separately from current values.
- Report Events selects the bottom communication events and filters to report records across all IEDs, clearing old event and source filters. Core supplies the IED, client address, and session identity when observing enable/disable or submission for sending. Submission is not acknowledgement by the receiver.
- Report Status shows active sessions for the current IED and Core-observed RCB enable/disable states. No observed event means unknown, with no inferred control blocks. Disconnect or stop clears those states. Batched monitoring provides totals per session, not inferred per-RCB counts or client outcomes.
- `requestDataUpdateAtAccessPoint()` updates signals and measurements asynchronously, with request IDs and separate updated, cancelled, timed out, and rejected outcomes.
- IEC 61850 types are validated on input. INT8/16/32 and UINT forms INT8U/INT16U/INT24U/INT32U reject out-of-range values with the valid range, without depending on Core truncation. BOOLEAN, FLOAT32, and enums have their own prompts.
- Dbpos (DPC state) choices are intermediate, open, closed, and invalid. Other enums use the SCL `EnumType` ordinal-to-label definitions sorted by ordinal, or ordinal input when not defined.
- While stopped, edits are stored as pending presets, not read values. Presets can still be viewed after switching IEDs. On startup, `applyPresets()` submits them once; asynchronous completion determines the result. Failed submissions or applications remain visible with an error. Success clears the preset and reads the actual value. Presets for IEDs not started are discarded with an event. A new model clears all presets.
- Client write events include IED and AccessPoint identities. Table updates use AccessPoint, domain, and reference.

## Settings persistence

`protocols/iec61850/server` (`schemaVersion` 1, automatically migrated from `iec61850server`) stores the listen port, per-IED connection limit, A/B selection, adapter, and whether stop cleans up secondary IPs. See [settings persistence](settings.md).

## Tests and limitations

`iec61850servercontrollertest` (CTest `iec61850servercontroller`) covers classification, column filtering, disambiguation of AccessPoints, dual network selection, Core start/stop, recovery format and ownership, interface resolution, recovery sets, partial rollback failures, source removal/overwrite, local address and subnet conflicts, and saving connection limits. Conflict detection uses process doubles for success, conflict, errors, and incompatible tools; real interfaces, DAD, and UAC still require Windows/Linux field verification. `iec61850serverreportintegrationtest` (CTest `iec61850serverreportintegration`) uses real clients and servers on loopback to check report enable/disable, session isolation, and disconnect cleanup.

On Linux, adding addresses requires iproute2 `ip` and iputils `arping`. Missing or unsuitable arping or probe failure blocks addition. Batches probe at most eight addresses concurrently; all checks pass before addition. Helper deadlines grow with address count instead of using a fixed three-minute cutoff. The probe is `arping -D -q -I <interface> -c 2 <address>`, using the [iputils DAD contract](https://github.com/iputils/iputils/blob/master/doc/arping.xml). System readback verifies additions and deletions. The probe covers only the current L2 link and cannot rule out conflicts elsewhere. Windows `SendARP` also covers only the local link and may use the system ARP cache; no answer in 700 ms is passed to DAD after addition.

Raw frame callbacks lack an association identity, so session stays unknown, not guessed from client counts or the latest connection. Connection, report status, and report-sending summaries use Core's stable associationId. Batch previews contain at most eight frames and the first 512 bytes of each. Full diagnosis needs [MMS logging](logging.md#iec-61850-field-diagnostics) or an external capture. Log truncation and omission counts do not indicate protocol data loss.
