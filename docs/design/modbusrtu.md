# Modbus RTU Master Diagnostics

[简体中文](modbusrtu.zh-CN.md)

## Scope

The RTU master page connects to the serial transport and the PowerCommCore RTU codec. It reuses the Theme, Panel, tables, status pills, and `CommunicationLogPanel` used by the IEC 104 and IEC 61850 tools.

## Workflow

1. Use the top serial toolbar to select the port, baud rate, and frame format; connect or disconnect the port from the same toolbar.
2. Select a built-in request on the left or filter requests by name or address.
3. Edit the slave address, function, starting address, register count, and write values in the center, then send a single request. Only `03`/`04` reads may be added to polling.
4. Compare raw and decoded results, with the selected type, byte/word order, and scale, in the response table. Open details to inspect the protocol address and raw bytes. A manual write requires confirmation of the serial port, slave, offset, and values.
5. Use the shared communication log at the bottom to inspect related events and raw RTU frames.

The request list supports selection, search, creation, deletion, restoration of built-in templates, and saving templates. The connection status, transmit feedback, and polling controls are live. The module's transport adapter handles serial I/O. There is no sample traffic presented as a real result: before a complete response arrives, the response table and communication log remain empty of response data. Request and response rows support keyboard selection and have accessible names.

## Boundaries

- The transport adapter enumerates and configures system serial ports and reads/writes bytes asynchronously; it does not assemble protocol frames. The connection control is unavailable when no port is found.
- Supported frame formats: `8-N-1`, `8-E-1`, `8-O-1`, and `8-N-2` (the protocol's default when parity is not used). With RS-485 direction control enabled, the adapter asserts RTS before transmitting and releases it when transmission completes. Use this for half-duplex adapters that require external direction control. Leave it disabled for full-duplex links or adapters with automatic direction control.
- If a refresh no longer finds the selected port, the adapter selects the first available port and reports the change in the status bar. It never switches silently.
- `PowerComm::Modbus` handles functions `03`/`04`/`06`/`10`, request encoding, CRC16, response validation, and reassembly of split or coalesced data. A response must match the full request.
- A single-register write (`06`) encodes one value and normalizes the quantity field to 1, so the UI summary and log agree with the actual frame.
- `ModbusRtuController` handles per-request timeouts, request/response log integration, point display, and polling. CRC errors and exception responses appear in status and the shared log.
- A response timeout clears the prior response table and latest frame so a previous result is not mistaken for the current response.
- Automatic polling defaults to off and permits only explicitly added reads. The polling timer never repeats writes (`06`/`10`).
- You can select manual numbering (based at `40001`/`30001`) or zero-based wire offsets; shared logic converts them. Response rows retain the actual protocol addresses. Changing a built-in template's device or register range does not carry over the old point names or scales.
- After the first successful connection, serial parameters (port, baud, and frame format) are saved by the shared settings service in `protocols/modbus/rtu` and restored on the next launch.
- QML handles layout, inputs, and lightweight interactions only, not protocol rules.
- Before expanding to large request or response sets, replace the current small example lists with a C++ `QAbstractItemModel`.

## Review Criteria

- Keep the request list, request editor, and response table in the main workspace. Details expand on demand, and narrow windows must leave send controls available.
- Reuse the bottom communication log. Direction and status must use meaningful text, not color alone.
