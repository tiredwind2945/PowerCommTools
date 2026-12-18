# PowerCommModbus User Guide

[简体中文](modbusguide.zh-CN.md) · [日本語](modbusguide.ja.md) · [한국어](modbusguide.ko.md) · [Français](modbusguide.fr.md) <!-- web-only -->

PowerCommModbus provides **TCP Master**, **RTU Master**, and **TCP Simulator**. The master sends real requests; it is not a passive packet capture tool. Start with a read-only trial on the local simulator, without connecting any field device. The documentation button in the title bar opens this guide.

## Quick Start

### Read 230.5 V without connecting a device

1. Double-click **PowerCommModbus** in the workbench and choose **TCP Simulator → Open Simulator**. Verify it is bound to loopback only, **127.0.0.1**. A new template uses port `1502` and unit ID `1`. If previously saved settings differ, change them before listening.
2. Check phase voltage in the meter point table. If any values were edited, use **Reset Template** while the simulator is stopped. Leave **Vary voltage every second** and **Allow the master to write simulated values** off. Start the listener and verify that the simulator tab indicates it is listening.
3. Click **Test Read**. The tool switches to **TCP Master** and fills in the loopback address, port, unit ID, and voltage request: function `03`, **wire offset** `0`, **quantity** `2`, `Float32 ABCD`, scale `1`. **This does not connect or send anything.**
4. Click **Connect**, then **Send Request**. In the response table, verify two raw registers decoding to `230.5`, the built-in phase voltage of **230.5 V**. Test Read does not take over an active master connection. Verify it can be disconnected first, or end an earlier test read before opening another one.
5. Return to **TCP Simulator**, click **Edit value** on the phase-voltage row, enter `250.25`, and apply the change. In **TCP Master**, send again; the decoded value should read **250.25 V**. Select **End Test Read** to restore the original master form, then stop the simulator listener.

Changing tabs does not actively disconnect a master connection or stop the simulator listener. **Connected** and **Listening** are independent statuses, neither of which proves polling is active. Leaving a master tab stops its automatic polling. Returning shows a notice and does not resume polling automatically.

## TCP Master

[Local meter trial screenshot](../images/modbus/en/tcp.png)

### Read registers once

1. Exit any temporary test read. Enter the authorized test slave's server IP, port, and unit ID. **Connect** validates these fields together. **Save Configuration** saves the connection settings without sending a request.
2. Select an existing request or create a new one. Function `03` reads holding registers; `04` reads input registers. Set the start address and quantity from the device's point list.
3. Choose the correct address format using the table below. Do not assume a manual's register number is the wire offset. When a manual uses a different numbering convention, confirm the offset from the equipment documentation before entering it.

| Known address | Address format | Value entered | Actual wire offset |
| --- | --- | --- | --- |
| Holding-register number `40001` (function `03`) | Device manual number | `40001` | `0` |
| Input-register number `30002` (function `04`) | Device manual number | `30002` | `1` |
| Device uses wire offset `20` | Wire offset | `20` | `20` |

4. Select the data type, byte/word order, and scale in the decode settings. Click **Send Request** and inspect the response table. **Save** only stores the request template. **Send Request** uses the form on screen; saving first is not required.

### Convert registers to engineering values

- `UInt16` and `Int16` each take **one register**. `UInt32`, `Int32`, and `Float32` each take **two consecutive registers**. The quantity field counts registers, not engineering values. An incomplete 32-bit pair is left blank.
- For four bytes received as `A B C D`, `ABCD` preserves order, `CDAB` swaps the two words, `BADC` swaps bytes within each word, and `DCBA` does both. Use the device manual and verify with a known result; a plausible-looking number is not proof the order is correct. Scale applies to the decoded value without changing the raw bytes.
- Open transaction details and polling to inspect the wire offset, transaction, and TX/RX. An unsent preview is not a transmitted request. In a regular connection, automatic polling is limited to verified `03`/`04` reads and stops when you switch tabs. Temporary Test Read allows only manual reads, not writes or polling.
- The UI also provides single requests to write registers with `06`/`0x10`. These are not used in the trial. For an authorized manual write, confirm the actual target, unit ID, wire offset, and value. Writes cannot be added to polling.

## RTU Master

[RTU master screenshot (disconnected; some controls are not yet localized)](../images/modbus/en/rtu.png)

### Open the port, then read once

1. In **RTU Master**, select a system serial port, baud rate, and frame format from the top toolbar. Verify the selected port and connect. If the port is absent, refresh the list. If the previous port disappeared, a refresh may select the first available port; check again before connecting. A connected serial port only means the local port opened, not that the slave replied.
2. Confirm any RS-485 direction-control requirement with the authorized bench device documentation. Keep it disabled for full-duplex links or adapters with automatic direction control. Enable it only when the adapter explicitly requires RTS for half-duplex direction control.
3. Select or create a request. Set the slave address (`1–247`), function `03` or `04`, address format, starting address, and quantity. Manual numbers and wire offsets convert in the same way as TCP. The slave address is the device address, not a serial port number.
4. Select the data type, byte order, and scale, then send. For 16-bit values use `AB` or `BA`; for 32-bit values use the device's documented order, such as `ABCD`. Inspect the response table and details to verify raw values, decoded results, and actual protocol addresses. In a narrow window, open the combined details and polling pane. When changing the device or address range in a built-in request, do not assume the original labels or scales still apply.
5. Saving a template does not send it. For periodic reads, explicitly add the `03`/`04` request to polling, then enable polling and set its interval. Polling defaults to off and stops when you leave the tab. Writes (`06`/`10`) require manual confirmation and are never repeated automatically.

The local TCP simulator does not act as an RTU slave. An authorized device or an isolated serial-bench slave must generate the RTU reply. The response table never fills with sample values in the absence of an actual response.

## TCP Simulator

[Local meter simulator screenshot](../images/modbus/en/simulator.png)

The simulator provides one local meter with a fixed point map. It listens only on `127.0.0.1` and accepts connections only after you start listening. **Save Template** records the current point values, port, and unit ID; it does not enable listening, writes, or periodic variation on the next launch. **Reset Template** restores the built-in values while the listener is stopped. Stopping the listener also stops periodic voltage variation.

| Data area | Wire offset | Contents |
| --- | --- | --- |
| Holding registers | `0–1` / `2–3` / `4` | Phase voltage and frequency (both `Float32 ABCD`), power (`UInt16`) |
| Input registers | `0–1` | Cumulative energy and ambient temperature, one `UInt16` each |
| Coils / discrete inputs | `0–1` in each area | Simulated relays / alarm and running status |

To verify a reading, edit the appropriate simulated value, apply it, and repeat the read from the master. The voltage can vary once per second; changing voltage manually stops the variation. The simulator supports reads `01/02/03/04` and rejects writes by default. Enabling **Allow the master to write simulated values** before listening permits writes to configured simulated coils and holding registers only. Changes affect the simulator, not hardware. The built-in master's `03`/`04` reads suffice for the workflow in this guide.

External-interface listening, RTU slave mode, point-table import, multiple units, and fault injection are not supported. A loopback test is not an acceptance test on native Windows serial hardware, a real slave, or a field installation.

## Troubleshooting

Verify the active mode, intended target, and request first. Open **Protocol frames** in the communication log, then compare actual TX and RX. Use the request details to verify the wire offset and quantity. An unsent preview does not confirm transmission.

| What you see | What to check |
| --- | --- |
| The simulator cannot start, or the TCP connection times out | These are different stages. Verify the simulator is listening; if the port is occupied, choose a free local port. Test Read fills in that port automatically. On the master, verify the target address and port. A loopback-only simulator cannot accept clients on other computers. The unit ID is sent in a Modbus request after TCP connects and does not govern establishment of the TCP connection. |
| **Test Read** does not switch tabs | Check the simulator notice. Test Read does not change the target of an existing session. Disconnect only when it is safe to end that session; for an existing trial, choose **End Test Read**. The prefilled form still requires a manual connect and send. |
| TCP connected or serial port open, but no reply | Verify that a request was actually sent, not just saved or previewed. For RTU, verify the port, baud, frame format, slave address, and direction control. **A timeout alone cannot identify a cable, device, or configuration fault.** |
| Simulator returns `0x02` or `0x0B` | For this fixed template, `0x02` warrants checking the address format, data area, and quantity against the configured range. For `0x0B`, compare the TCP Master unit ID with the simulator's. For other devices, use their reported exception and manuals. |
| RTU shows a CRC error or times out waiting for a slave response | A CRC error means a candidate frame failed validation. Timeout means no valid response matching the current request arrived. Inspect the raw TX/RX and do not use the prior result as evidence for this request. |
| Raw registers update, but decoded values are wrong, blank, or have unexpected units | Use the slave's point list to verify function, wire offset, type, consecutive register count, byte/word order, and scale. Run the repeatable voltage example first to validate the same reading process. |
| Values no longer update automatically after returning to a master tab | Look for the notice that switching tabs stopped polling, and check that the connection is still up. Enable polling again if needed, or send manually for a single check. |
