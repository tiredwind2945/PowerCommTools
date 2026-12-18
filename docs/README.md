# Documentation

**English** · [简体中文](README.zh-CN.md) · [日本語](README.ja.md) · [한국어](README.ko.md) · [Français](README.fr.md)

Start with the [six-tool user guide and workbench recording](wiki/Home.md), or use the guides below for a specific job.

## Build and setup

- [Build and package PowerCommTools](build.md)
- [Settings and persistence](settings.md) · [UI language and localization](internationalization.md)
- [Project architecture (Chinese)](../ARCHITECTURE.md) · [Development rules (Chinese)](../AGENTS.md)

## Protocol tools

| Tool | Guides |
| --- | --- |
| PowerComm104 | [IEC 104 client and simulator](iec104.md) · [Field acceptance checklist](iec104-field-checklist.md) |
| PowerComm61850 | [MMS client](iec61850client.md) · [Server simulator](iec61850server.md) · [Field acceptance checklist](iec61850-field-checklist.md) |
| PowerCommModbus | [User guide](design/modbusguide.md) · [TCP master](design/modbustcp.md) · [RTU master](design/modbusrtu.md) · [Loopback TCP simulator](design/modbustcpsimulator.md) |
| PowerComm103 | [Serial master and relay simulator](design/iec103master.md) |

## Engineering and troubleshooting

- [Network diagnostics](networktools.md) · [SCL revision comparison](sclcomparison.md)
- [Application logs, protocol captures, and diagnostic bundles](logging.md)

## Design and verification

These pages distinguish implemented behavior from requirements, prototypes, and earlier validation records.

- [Communication-log requirements](design/communicationlogrequirements.md) · [IEC 104 diagnostic requirements](design/iec104diagnosticrequirements.md)
- [File analysis requirements and review](design/fileanalysisrequirements.md)
- [Network diagnostics requirements](design/network/networkdiagnosticsrequirements.md) · [Network adapter, IP, and route requirements](design/network/networkinforequirements.md)
- [UI design verification](designqa.md)
- Interactive prototypes: [IEC 104 quick troubleshooting](design/iec104-quick-triage-prototype.html) · [IEC 104 offline diagnosis](design/iec104-offline-diagnosis-prototype.html) · [IEC 104 point table](design/iec104-pointtable-field-prototype.html) · [Theme button](design/theme-button-prototype.html)
