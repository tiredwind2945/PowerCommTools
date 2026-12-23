# Settings Persistence

[简体中文](settings.zh-CN.md)

PowerCommTools uses `SettingsService` to persist lightweight, per-user settings through `QSettings`. Windows uses the current user's registry. Other platforms use Qt's native per-user location. Store application preferences, default connection parameters, and recent selections here. Do not store point-table data, engineering models, large structured data, passwords, certificates, or tokens as ordinary settings. The IEC 104 client and server retain the point-table source path. The server also stores a content digest for feedback mappings. The IEC 61850 server retains only the path of the last successfully loaded model.

## Groups and Schema Versions

| Feature | Current group | Legacy group |
| --- | --- | --- |
| Interface settings | `interface` | None |
| Communication log (retention and export directory) | `communicationlog` | None |
| IEC 104 client | `protocols/iec104/client` | `iec104Client` |
| IEC 104 client connections | `protocols/iec104/clientConnections` | Read the original single-connection configuration on first use |
| IEC 104 server | `protocols/iec104/server` | `iec104server` |
| IEC 104 server instances | `protocols/iec104/serverInstances` | The first server uses the existing single-server groups |
| IEC 104 server data simulation | `protocols/iec104/server/simulation` | None |
| IEC 61850 client | `protocols/iec61850/client` | None |
| IEC 61850 server | `protocols/iec61850/server` | `iec61850server` |
| Modbus RTU | `protocols/modbus/rtu` | None |
| Modbus TCP | `protocols/modbus/tcp` | None |
| Network diagnostics | `tools/network/diagnostics` | `networkDiagnostics` |

Pure interface preferences such as `interface`, `communicationlog`, and the most recent point-table directory use unversioned groups. Protocol and tool configurations use a positive integer `schemaVersion`, currently `1` unless noted. When reading a new group for the first time, if it does not exist but a legacy group does, the settings service copies the legacy values, adds the version, and resumes restoring the configuration. The legacy group remains available for rollback to an older application. When field semantics change, the owning module must convert the old data before increasing the version. Do not just increment the version without migrating the data.

## Write Contract

- Group and key names must not be empty.
- Writes update only the supplied keys; other keys in the group stay intact.
- Group writes call `sync()` and check the `QSettings` status. Callers may display a success message only after a successful return.
- When switching IEC 104 servers, `writeSelection` updates only `activeId`. On Windows it checks the native registry write by reading it back without fallback and lets Windows schedule disk writes. File settings still use `sync()`.
- After removing a group, the service checks the parent for a remaining subgroup or value. A residual entry counts as a cleanup failure even when Qt reports no error.
- After reading configuration, the owning module still validates ranges and business rules. Do not trust input simply because it came from a registry or configuration file.

On first use, the IEC 104 workspace checks both roles for existing configuration, including legacy groups and all keys under `protocols/iec104`, even saved column layouts or an explicitly empty point-table path. Only an unconfigured workspace loads the [built-in example](iec104.md#first-use-and-the-built-in-example) for the first client and default server and sets the client address to `127.0.0.1`.

Each IEC 104 `pointTablePath` identifies the source independently. The resource path `:/iec104/iec104example.csv` selects the built-in example. Imported and generated files use local paths. Clearing a list saves an empty path. Neither an empty path nor a failed file restore triggers automatic example loading. Saving a copy of the example leaves the selected source and recent import directory unchanged.

Adding a client connection or server with **+** selects the built-in example for that instance, even in a configured workspace. New client connections retain the address entered by the user. The client requests confirmation before using the example with a non-loopback address.

The IEC 104 client connection list uses version 1. `connections` stores parameters and point-table paths for up to 64 connections, each with stable `id` and `name` fields. `activeId` stores the last selection. If the list is absent, the old single-connection configuration becomes the first entry and the legacy group remains. Per-connection data, logs, and online status are not persisted. This is a user debugging configuration, not an engineering project file. Controllers save through the connection manager rather than overwriting the old single-connection group.

The IEC 104 server list uses version 1. `instances` holds up to eight pairs of stable `id` and `name`, and `activeId` records the last selection. The `default` entry uses the original server, simulation and `protocols/iec104/serverfeedback` groups. Removing it leaves those groups available to standalone controllers. Each new server uses `protocols/iec104/serverInstances/<id>` for its port, client limit, response options, point file path and digest. The `simulation` and `feedback` subgroups keep simulation parameters and feedback mappings independent even for identical files. Removing an added server deletes its settings subtree and leaves its point file intact.

Copying a server preserves the source instance’s point-table path, including an empty path, and saves its settings subtree in one group write before adding it to the list. Automatic restore checks point files in the background and saves the digest only if it changes. A missing file leaves the table empty without a startup error. Manual imports still report missing files.

The application has no persistent project root. If future functionality imports or exports connection profiles or shares protocol configuration with a project, design an explicit project file. `QSettings` stores only per-user application preferences, the connection list, and the most recent default parameters.

The IEC 104 server data simulation group uses version 3 and stores only these seven defaults: `minimum`, `maximum`, `measurementIntervalMs`, `measurementChangePercent`, `measurementAmplitudePercent`, `statusChangeIntervalMs`, and `statusChangePercent`. On reading version 1 or 2, retain existing values; use 20% for a missing indication change ratio and 100% and 1% for missing measurement participation and amplitude, respectively. Write version 3 on the next save.

The parameter window can save before importing a point table or starting a listener; saving does not start simulation. On save failure, the previous settings remain and an error is shown. Bounds must be finite single-precision floats in valid order. The measurement interval is 1000–60000 ms and the indication interval is 1000–3600000 ms. Both change ratios are integer percentages from 1 to 100. Measurement amplitude is a finite percentage from 0 to 100 of the configured range; fractional values are allowed.

Invalid legacy parameters fall back as one group to measurements 0–100, interval 2000 ms, participation 100%, amplitude 1%; indications interval 1000 ms, toggle ratio 20%. Point values, random state, counters, and running flags are not persisted. Simulation does not resume automatically after restart. A settings write failure at simulation startup affects only the next restore; it does not block the current simulation.

The dedicated target is `settingsservicetest`, with CTest case `settingsservice`. File tests use a temporary directory. The native backend test uses a unique test application name, exercises the current user's registry on Windows and clears its test settings on exit.
