# PowerCommTools

**简体中文** · [English](README.en.md)

两款用于 IEC 104 和 IEC 61850 通信调试的桌面工具。

下载：[夸克网盘](https://pan.quark.cn/s/8d6b90b0339f?pwd=m7XY)（提取码：`m7XY`）

## PowerComm104

用点表核对 IEC 104 点值和报文。

- 客户端：导入点表，按信息体地址（IOA）查看总召结果和变位。
- 模拟服务端：配置模拟点值，查看客户端会话和主动上送记录。
- 离线日志：打开已保存的通信日志，对照事件和原始帧。

**客户端**

![PowerComm104 客户端](docs/images/screenshots/104-client.png)

**模拟服务端**

![PowerComm104 模拟服务端](docs/images/screenshots/104-server.png)

<details>
<summary>更多界面</summary>

- [工作模式](docs/images/screenshots/104-mode-selector.png)
- [服务端模拟参数](docs/images/screenshots/104-server-simulation.png)
- [故障排查](docs/images/screenshots/104-troubleshooting.png)
- [离线日志](docs/images/screenshots/104-offline-log.png)

</details>

## PowerComm61850

用工程模型核对 IED 的数据对象和报告。

- MMS 客户端：浏览对象、读取点值、订阅报告。
- 模拟服务端：从模型选择 IED，模拟点值变化和报告上送。
- SCL 文件查看：离线浏览和校验 SCD、ICD、CID 或 SSD 文件。

**客户端**

![PowerComm61850 客户端](docs/images/screenshots/61850-client.png)

**模拟服务端**

![PowerComm61850 模拟服务端](docs/images/screenshots/61850-server.png)

<details>
<summary>更多界面</summary>

- [报告订阅](docs/images/screenshots/61850-client-reports.png)
- [工作模式](docs/images/screenshots/61850-mode-picker.png)
- [SCL 文件查看](docs/images/screenshots/61850-file-viewer.png)

</details>

问题反馈：`wangjun7665@gmail.com`
