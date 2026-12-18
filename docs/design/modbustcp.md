# Modbus TCP Master Diagnostics

[简体中文](modbustcp.zh-CN.md)

From the workbench, open **PowerCommModbus → TCP Master**. The master uses PowerCommCore over a real TCP connection and supports read functions `03` and `04` and write functions `06` and `0x10`. For an isolated test, connect it to the local device simulator.

1. Fill in the server address, port, and unit ID. Both **Connect** and **Save Configuration** validate all three fields together. A failed validation does not reuse the previously valid parameters.
2. Select or create a request. Choose explicitly between **device manual numbering** and **wire offset**. For example, holding-register number `40001` in the manual corresponds to wire offset `0`; entering `40001` in wire-offset mode sends that value unchanged.
3. Select a data type (`UInt16`, `Int16`, `UInt32`, `Int32`, `Float32`), byte/word order (`ABCD`, `CDAB`, `BADC`, `DCBA`), and scale. Two consecutive registers decode to one 32-bit value. Any incomplete pair is left blank. Raw register values always display separately.
4. **Send Request** uses the form as currently displayed. For a manual write, first verify the actual target, unit ID, offset, count, and values. **Save** retains the template across restarts and does not send a request.
5. Open the details pane to inspect the transaction, request preview, actual TX/RX, or exceptions, or enable periodic reads of the current `03`/`04` request. Writes are never polled. The communication log retains TX, RX, and exception records.

On narrow windows, the request and response tables take priority, and details open on demand. With no actual response, the UI does not populate the table with sample data. Preview and transmitted traffic are shown separately. PowerCommCore manages request timeouts, encoding, transaction IDs, response matching, and reconnection; the UI does not implement another protocol stack.
