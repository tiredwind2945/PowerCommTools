# PowerCommTools

**English** · [简体中文](README.zh-CN.md) · [日本語](README.ja.md) · [한국어](README.ko.md) · [Français](README.fr.md)

A desktop workbench for substation commissioning and troubleshooting. Run four protocol tools, an engineering file browser, and network diagnostics from one launcher. Tools open in separate processes and windows, so IEC 104 and IEC 61850 can stay open side by side.

Use the language button next to the theme button to change the launcher and all six tools it manages. Already-open tools update without restarting. [Language support and limitations](docs/internationalization.md).

[Tools](#six-tools) · [Workbench demo](#workbench-demo) · [Quick start](#quick-start) · [Wiki](https://github.com/tiredwind2945/PowerCommTools/wiki)

## Six tools

| Tool | What it does |
| --- | --- |
| [**PowerComm104**](docs/iec104.md) | **IEC 60870-5-104 client and server simulator.** Run general interrogation; compare live indications and measurements against a point list; inspect raw APDUs, session events and offline snapshots. |
| [**PowerComm61850**](docs/iec61850client.md) | **IEC 61850 MMS client and server simulator.** Load SCL, browse an IED, read MMS values and quality, and inspect report subscriptions. Start a simulator from an SCL model. |
| [**PowerCommModbus**](docs/design/modbusguide.md) | **Modbus TCP master, RTU master and local TCP simulator.** Read registers, check address offsets, decode byte/word order and scaling, and inspect TX/RX. Try known values against the built-in loopback meter. |
| [**PowerComm103**](docs/design/iec103master.md) | **IEC 60870-5-103 serial master and test relay.** Check serial link and polling, general interrogation, and timestamped SOE. Map CSV point names and trace an event back to an FT1.2 frame. |
| [**File Browser**](docs/sclcomparison.md) | **Engineering models, drawings and recordings.** Browse SCL/CCD, RCD, CIM/E and point lists, compare SCL revisions, open SVG/DWG drawings, and inspect COMTRADE waveforms in tabs. |
| [**Network Diagnostics**](docs/networktools.md) | **Connectivity and local network information.** Check Ping and TCP independently, choose a source address, inspect adapters, IPv4 routes and ARP, and export diagnostic evidence. |

## Workbench demo

Recorded on Linux: the workbench, IEC 104, IEC 61850, Modbus, IEC 103, File Browser, and Network Diagnostics. The demo uses sample files and an isolated local test environment, with no field device connected. Some raw protocol log messages retain their original language.

![PowerCommTools workbench and six tools in English interface mode](docs/images/demos/workbench-tour-en.gif)

## Quick start

1. Start **PowerCommTools** from the full suite. Double-click a tool to open it; double-click again to return to its existing window.
2. Choose a client, master, or simulator according to the job. Use the [sample files](docs/examples/) or a local simulator before connecting to a field device.
3. On Windows, run `install/bin/packagewindows.bat` for routine builds or `install/bin/packagewindowsrelease.bat` for a smaller release package. Both include all six tools. See the [build guide](docs/build.md) for prerequisites.

**Standalone IEC 104 / IEC 61850 downloads:** [Google Drive](https://drive.google.com/drive/folders/1HBaI4j30sVQY9RtrorIPzJyxIm3qhZdO?usp=sharing). These are not the full workbench package.

## Documentation

[User guide](docs/wiki/Home.md) · [Architecture](ARCHITECTURE.md) · [Build and packaging](docs/build.md) · [Communication logs](docs/logging.md) · [Documentation index](docs/README.md)

Feedback: `wangjun7665@gmail.com`
