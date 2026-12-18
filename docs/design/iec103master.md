# PowerComm103 User Guide

[简体中文](iec103master.zh-CN.md) · [日本語](iec103master.ja.md) · [한국어](iec103master.ko.md) · [Français](iec103master.fr.md) <!-- web-only -->

PowerComm103 has two independent windows. **Master Diagnostics** actively queries one IEC 60870-5-103 device over a serial port. **Station Simulator** answers those queries on an isolated test bench. The master does not perform remote control, clock synchronization, or settings writes, but it is **not a passive monitor**: connecting the serial port sends a link initialization request, and polling begins automatically once the link is ready. For a first run, follow the isolated two-endpoint procedure below. Do not use a production bus as a test loop.

## Quick Start

[Mode selector screenshot](../images/iec103/en/modes.png)

### Prepare two connected test endpoints

Use a linked virtual serial pair that your OS can enumerate, or an established, isolated serial test bench. The steps refer to the two endpoints as **A** (simulator) and **B** (master). Use different ports for the two roles, and do not choose a port connected to field equipment. If a port is absent from the dropdown, check that the OS recognizes it, then select **Refresh**.

### Start both roles and read the two point types

1. Double-click **PowerComm103** in the workbench and select **Station Simulator → Open Station Simulator**. Choose endpoint A. A virtual bench can use **9600 baud**, frame format **`8-N-1`**, **link address `1`**, and **common address `1`**. Configure the same parameters at both ends. These are bench examples, not field configuration recommendations.
2. Start the simulator. A status of *waiting for master* is expected: the serial port is open, but link initialization has not completed. The simulator does not transmit unsolicited frames.
3. Select **Select Mode** in the simulator title bar, then **Master Diagnostics → Open Master Diagnostics**. The simulator stays open. In the master window, select endpoint B, verify that all four settings match the simulator, and connect the serial port.
4. Once the master indicates that the link is ready, start a general interrogation (GI). A successful run shows that the termination ASDU was received in the GI section of communication diagnostics. In **Indications**, find `FUN 160 / INF 16` and compare it with **Breaker position** in the simulator. In **Measurements**, find the first value of `FUN 160 / INF 32` and compare it with **Current (normalized)**. **Measurements come from class 2 polling; no additional GI is needed.**
5. In the simulator, click **Set closed** or **Set open** to change the actual simulated state. The master's **SOE** view should show a new event for `160 / 16` with a device timestamp. Open the row's details to locate its frame. When finished, disconnect the master serial port, then stop the simulator.

**Select Mode** only returns to the mode selector. Reopening a mode that is already running brings back its existing window without creating another connection. Closing one endpoint does not act on the other. The documentation button in the selector and in both mode windows opens this guide.

## Station Simulator

[Simulator screenshot](../images/iec103/en/station.png)

The simulator is for isolated testing only. It does not select a port or start automatically. Choose a test port, verify its settings, and start the simulator. It answers matching master requests only. A completed handshake means link initialization took place in this simulator session; it does not prove the master is still online.

| Check | Simulator action | Evidence in the master |
| --- | --- | --- |
| Initial breaker position | Before starting, click **Set open** or **Set closed**. This does not create an SOE. | Run a GI and check the current state of `160 / 16` in **Indications**. |
| Timestamped state change | After starting, click **Set open** or **Set closed**. An actual change increases **Pending SOE**. | After class 1 polling retrieves the event, check the event and its device timestamp in **SOE**. |
| Measurement updates | Click **Edit value** beside **Current (normalized)**. Set `0.5`, then `0.25`. | After class 2 polling, the first raw value of `160 / 32` should change from `0.5` to `0.25` in **Measurements**. |

The simulator has only these two test points. The normalized range is `-1` to `0.999755859375` in increments of `1/4096`. The SOE queue holds up to 64 events. If it fills, the simulator refuses further position changes instead of overwriting unpolled events. Stopping the simulator releases the serial port and clears pending events; it does not modify a real device. The simulator does not support multiple devices, remote control, arbitrary frames, disturbance records, or fault injection.

## Troubleshooting

[Communication diagnostics screenshot (Chinese UI)](../images/iec103/diagnostics.png)

In **Master Diagnostics**, open communication diagnostics and check the stages from left to right: **serial port open → link initialization → data polling → GI**. Find the first stage that did not complete before checking its evidence. Opening diagnostics does not connect, start a GI, or change polling.

| What you see | What to check |
| --- | --- |
| The port is missing, or the serial port could not be opened | Verify the OS can see the test port and click **Refresh**. Make sure the master and simulator use separate A/B endpoints and that neither is held by another tool. Check recent local serial errors. |
| Port open, but no link initialization reply | In **Communication log**, look for a complete **FT1.2** reply. Verify both sets of serial parameters and both address settings. Startup uses FC7 to reset the frame count bit; it does not automatically fall back to FC0, which could clear pending events. If link status replies arrive but FC7 is not acknowledged, check the device manual for FC7 support. **A timeout alone does not establish unsupported behavior, a wrong address, or a line fault.** |
| A recently received address does not match | Distinguish the link address from the ASDU common address. Compare the received and configured values with the bench settings or device manual. No reply, without an observed mismatch, is not proof of an address error. |
| Data polling got a reply, but no points appear | A *no data* reply is still valid at the link layer. Check the received FT1.2 frame under the communication log's **Protocol frames** view. For unrecognized application types, inspect the raw frame; the tool does not synthesize points from frame IDs. With the built-in simulator, use GI for indications, class 2 polling for measurements, and an actual state change while running for SOE. |
| GI times out while polling still receives replies | Check the GI request and whether a termination ASDU matches both the station address and scan number. A link-layer ACK does not prove that GI completed. |
| Checksum failures increase, or raw receive data has only fragments | In **Communication log → Protocol frames**, inspect **Serial Bytes**, then check serial parameters and the isolated link. A partial frame or multiple frames in one read is not itself a checksum failure. The counter records complete candidate frames that fail validation. |

The latest valid reply time is a **local** timestamp, not the device time. Application messages that cannot be accepted or carry a mismatched common address do not refresh it. Counters describe the current or last connection attempt, survive a disconnect, and reset at the next attempt. Later timeouts do not replace a previously observed address mismatch. Disconnecting stops polling; the master does not reconnect automatically.

The master recognizes basic TI 1/2 timestamped state and TI 3/9 measurement ASDUs. It retains other application types as raw frames for inspection. It does not support broadcast, control, clock synchronization, disturbance records, or vendor-specific payload decoding. The above workflow was verified using an isolated virtual serial pair on Linux, not on native Windows with a physical adapter or a field protection relay. Follow the equipment manual and the applicable authorization and acceptance procedures before connecting physical test equipment.

## CSV Point Mapping

### Add names and units to the test points

Save the following as a local comma-separated `.csv` file in **UTF-8**, optionally with a BOM. Use the point-table import action in the master. A successful import displays the file name and point count.

```csv
fun,inf,channel,name,scale,unit
160,16,,Breaker position,,
160,32,1,Current (test scaling),100,A
```

- Indications match **FUN + INF**; leave the channel empty. Measurements match **FUN + INF + channel**; channel numbers run from **1 to 127**. FUN and INF are decimal integers **0–255**.
- **FUN, INF, and name** are mandatory. An empty scale defaults to 1. The Chinese header shown in the [Chinese edition](iec103master.zh-CN.md) is also accepted. Quote names with commas using double quotes.
- A scale of 100 is for demonstration only: a raw value of `0.25` displays as an engineering value of `25 A`. It is not a measured field current or the actual device's conversion ratio. Mappings affect display only, not raw data, addresses, or device settings. Unmatched points are still available by address.

### Import fails or point names are missing

One file may contain up to **1 MiB and 5,000 mappings**. If a row or field fails validation, check UTF-8 encoding, the delimiter, field counts, names, scales, and duplicate keys. A failed import does not replace the last valid point table. If imported mappings do not match, check FUN and INF first, then check for a measurement channel of 0 or an indication with a channel set.

Switching serial port or station address unloads the old point table. You can also unload it explicitly on the same connection. The point table is not retained across application restarts.

## Frames and SOE

[Matching a virtual-serial SOE to its receive frame (Chinese UI)](../images/iec103/evidence.png)

### Trace an event to its receive frame

1. In the master, open **SOE** and find the event by point and **receive time**. The newest of the latest **2,000** received events appears first. The device timestamp contains the time of day sent by the device, with no inferred date. Invalid or absent timestamps display as “—”. A GI snapshot updates the indication state without creating a new SOE.
2. Open the row's evidence. The tool locates the exact receive frame in **Communication log** by session and frame ID, not by a nearby timestamp. The frame details include a summary and the raw frame. If evidence is temporarily unavailable, check whether display is paused. An evicted frame cannot be recovered from the event row; do not substitute a neighboring frame.
3. To retain evidence, set the relevant communication log filters and export the frames. Export includes only the current filtered results, so confirm the needed records are still present. Check addresses, point names, and other on-site details before sharing.

### Two frame views

If the log is collapsed, expand it. Open the protocol-frame filter in **Communication log** and select **FT1.2** or **Serial Bytes** from the protocol-level filter.

- **FT1.2:** complete frames that pass link-layer length and checksum validation, with control, link address, and recognized ASDU fields. Passing link validation does not establish application-data validity or show that the device acknowledged a command or request. The single-character `E5` ACK has no address field.
- **Serial Bytes:** unmodified received chunks, which may contain partial frames, multiple frames, or invalid frames. Use this view when looking for incomplete traffic or checksum problems. A chunk is not a decoded frame.
