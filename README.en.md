# PowerCommTools

[简体中文](README.md) · **English**

Two desktop tools for testing IEC 104 and IEC 61850 communications.

Download: [Google Drive](https://drive.google.com/drive/folders/1HBaI4j30sVQY9RtrorIPzJyxIm3qhZdO?usp=sharing)

## PowerComm104

Compare IEC 104 values and frames against a point list.

- Client: import a point list and inspect interrogation results and changes of state by information object address (IOA).
- Simulated server: configure point values and inspect client sessions and spontaneous updates.
- Offline logs: open a saved communication log to compare events with raw frames.

**Client**

![PowerComm104 Client](docs/images/screenshots/en/104-client.png)

**Simulated server**

![PowerComm104 Simulated server](docs/images/screenshots/en/104-server.png)

<details>
<summary>More screenshots</summary>

- [Mode selector](docs/images/screenshots/en/104-mode-selector.png)
- [Server simulation settings](docs/images/screenshots/en/104-server-simulation.png)
- [Troubleshooting](docs/images/screenshots/en/104-troubleshooting.png)
- [Offline log](docs/images/screenshots/en/104-offline-log.png)

</details>

## PowerComm61850

Compare an IED’s data objects and reports with its engineering model.

- MMS client: browse objects, read values and subscribe to reports.
- Simulated server: select an IED from the model and simulate value changes and reports.
- SCL viewer: browse and validate SCD, ICD, CID and SSD files offline.

**Client**

![PowerComm61850 Client](docs/images/screenshots/en/61850-client.png)

**Simulated server**

![PowerComm61850 Simulated server](docs/images/screenshots/en/61850-server.png)

<details>
<summary>More screenshots</summary>

- [Report subscriptions](docs/images/screenshots/en/61850-client-reports.png)
- [Mode selector](docs/images/screenshots/en/61850-mode-picker.png)
- [SCL file viewer](docs/images/screenshots/en/61850-file-viewer.png)

</details>

Feedback: `wangjun7665@gmail.com`
