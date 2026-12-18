# Modbus TCP Simulator (Loopback Only)

[简体中文](modbustcpsimulator.zh-CN.md)

Open **PowerCommModbus → TCP Simulator** from the workbench. Before equipment is available, use the same application's **TCP Master** to verify values, address conversion, and typical exceptions. The three modes are available from the top tabs. Changing tabs does not disconnect a master connection or stop the simulator listener. Leaving a master tab stops active polling; returning shows a notice and does not restart it.

1. Start listening on the default `127.0.0.1:1502`, with unit ID `1`. **Test Read** switches to the master and fills in the local target and voltage request. Connect and send manually; prefilling never takes over an existing connection or changes a saved template. **End Test Read** ends the temporary session and restores the original request.
2. Test Read fills in function `03`, wire offset `0`, quantity 2, and Float32 ABCD. The built-in meter starts at `230.5 V`. You can also end the trial and enter these settings manually.
3. Return to the simulator and click **Edit value** beside phase voltage. Read again to see the new value. The optional voltage variation updates once per second. Editing the voltage manually or stopping the listener stops the variation.
4. Reading an unconfigured holding-register range such as offset `20` from the ordinary TCP Master returns `0x02`. Look in the communication log for the function, unit ID, actual offset, and frame.
5. **Save Template** retains meter values, port, and unit ID for the next launch. It does not start listening, enable writes, or start periodic variation on launch.

| Table | Wire offset | Value or format |
| --- | --- | --- |
| Holding registers | 0–1 | Phase voltage, Float32 ABCD |
| Holding registers | 2–3 | Frequency, Float32 ABCD |
| Holding registers | 4 | Power, UInt16 |
| Input registers | 0–1 | Cumulative energy and ambient temperature, one UInt16 each |
| Coils | 0–1 | Two simulated relays, 0/1 |
| Discrete inputs | 0–1 | Alarm and running status, 0/1 |

Read functions: `01/02/03/04`. Master writes are rejected by default. Only selecting **Allow the master to write simulated values** before starting enables functions `05/06/0F/10` on the configured simulated coils and holding registers. Out-of-range writes leave all values unchanged. A unit ID mismatch returns `0x0B` (target unit not configured). A TX entry means the response was handed to the local TCP socket, not that the peer consumed it.

This build provides a fixed map for a single simulated meter. It does not support listening on external interfaces, acting as an RTU slave, virtual serial ports, point-table import, multiple units, or fault injection. It is not a substitute for field acceptance.
