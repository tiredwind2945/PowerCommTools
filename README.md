# PowerCommTools

**English** · [简体中文](README.zh-CN.md)

Desktop tools for substation commissioning and troubleshooting. Test **IEC 60870-5-104** and **IEC 61850 MMS** side by side, inspect engineering files, run Modbus diagnostics and simulations, and check network connectivity without leaving the workbench.

[Quick start](#quick-start) · [Four tool demos](#four-tool-demos) · [Documentation](#documentation)

![PowerCommTools workbench in an earlier demo recording](docs/images/demos/workbench.png)

| Tool | What you can do |
| --- | --- |
| **PowerComm104** | Connect as an IEC 104 client, compare live values against a point list, or run a simulated server. Inspect raw frames alongside session events. |
| **PowerComm61850** | Load an SCL model, browse IED data objects, read MMS values, and inspect report subscriptions. Use the server simulator to test against a local model. |
| **PowerCommModbus** | Use Modbus TCP or RTU master diagnostics, or run a loopback-only TCP device simulator with a built-in meter template. |
| **PowerComm103** (optional build) | Diagnose an IEC 103 outstation, or simulate a test relay with editable values, general interrogation responses, and timestamped events. |
| **File Browser** | Browse an SCL model, inspect SVG and DWG drawings, or examine COMTRADE waveforms. Keep multiple files open in separate tabs. |
| **Network Diagnostics** | Run Ping and TCP checks from a selected local source address. Inspect adapters, IPv4 routes, and the local ARP cache. |

## Quick start

1. Start **PowerCommTools** from the suite installation. Double-click an available tool to open it. Double-click it again to return to the same window.
2. Keep IEC 104 and IEC 61850 open at the same time. Each tool runs in its own process and window.
3. Choose the protocol mode at startup. For Modbus, choose TCP master, RTU master, or TCP device simulation. Use the sample files and simulator to explore without a field device.

- **Standalone protocol downloads:** [Google Drive](https://drive.google.com/drive/folders/1HBaI4j30sVQY9RtrorIPzJyxIm3qhZdO?usp=sharing). Standalone downloads are separate from the full workbench.
- **Build the full suite:** [Windows and Linux build guide](docs/build.md). The project uses Qt 6.10, Qt Quick/QML, C++17 and CMake, with shared protocol and parsing components from PowerCommFramework.

The four recordings below predate the Modbus workbench entry. See the [IEC 103 serial diagnostics guide](docs/design/iec103master.md) for the optional build. For Modbus, start with the [user guide](docs/design/modbusguide.md) or open it offline from the title bar. For implementation details, see [TCP master](docs/design/modbustcp.md), [RTU master](docs/design/modbusrtu.md), and [local TCP simulator](docs/design/modbustcpsimulator.md).

## Four tool demos

These are recordings of the running Linux applications, not mockups. They use synthetic project files, local simulators and an isolated test network. No field device was connected or controlled. The GIFs play inline.

### PowerComm104

Connect to a local simulated station, receive a general interrogation response, then switch from indications to measurements and inspect the communication log.

![IEC 104 client connects to a simulator, receives an interrogation response, and shows measurements and logged frames](docs/images/demos/iec104.gif)

[Sample point list](docs/examples/iec104points.csv) · [IEC 104 guide](docs/iec104.md) · [Field checklist](docs/iec104-field-checklist.md)

### PowerComm61850

Load a synthetic SCL model, connect to the simulated IED, read the breaker indication and bus frequency via MMS, and inspect their object details.

![IEC 61850 client connects to a simulated IED, reads object values, and shows the object details](docs/images/demos/iec61850.gif)

[Sample SCL model](docs/examples/demostation.scd) · [MMS client guide](docs/iec61850client.md) · [Server simulator guide](docs/iec61850server.md) · [Field checklist](docs/iec61850-field-checklist.md)

### File Browser

Inspect a logical node and its dataset/report links in the SCL model. Switch to an open SVG drawing and zoom without closing either file.

![File Browser switches between an SCL model and an SVG single-line drawing](docs/images/demos/files.gif)

[Sample SCL model](docs/examples/demostation.scd) · [Sample drawing](docs/examples/demobay.svg)

### Network Diagnostics

Check Ping and TCP separately against a local endpoint, then look up the predicted interface and next hop for a test address. TCP success means the port accepted a connection; it does not verify an IEC protocol handshake.

![Network Diagnostics runs local Ping and TCP checks, then shows the IPv4 route lookup](docs/images/demos/network.gif)

## Documentation

- [Architecture](ARCHITECTURE.md) · [Build and package](docs/build.md) · [Documentation index](docs/README.md)
- [IEC 104 screenshots](docs/images/screenshots/en/104-server.png) · [IEC 61850 screenshots](docs/images/screenshots/en/61850-server.png) · [Saving communication logs](docs/logging.md)
- Feedback: `wangjun7665@gmail.com`
