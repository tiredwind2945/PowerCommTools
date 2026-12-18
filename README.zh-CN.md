# PowerCommTools

[English](README.md) · **简体中文**

面向变电站调试和故障排查的桌面工作台。可以同时打开 **IEC 60870-5-104** 和 **IEC 61850 MMS** 调试工具，也可进行 Modbus 主站调试、设备模拟，并在独立窗口中查看工程文件和排查网络问题。

[快速开始](#快速开始) · [四个工具实录](#四个工具实录) · [项目文档](#项目文档)

![PowerCommTools 工作台早期实录](docs/images/demos/workbench.png)

| 工具 | 能做什么 |
| --- | --- |
| **PowerComm104** | 作为 IEC 104 客户端联调，用点表核对总召和变位；也可启动模拟服务端，将原始帧和通信事件对照查看。 |
| **PowerComm61850** | 导入 SCL 模型，查看 IED 数据对象、读取 MMS 点值、查看报告订阅；也可根据模型启动模拟服务端。 |
| **PowerCommModbus** | Modbus TCP / RTU 主站调试，或通过内置电表模板在本机回环模拟 TCP 设备。 |
| **PowerComm103**（可选构建） | IEC 103 串口主站诊断，或模拟保护装置供主站总召、读取当前值及带时标 SOE。 |
| **文件浏览** | 查看 SCL 工程模型、SVG/DWG 图纸和 COMTRADE 波形；多个文件可以在独立标签页中保留。 |
| **网络调试** | 从指定本机源地址做 Ping 和 TCP 检测，查看网卡、IPv4 路由和本机 ARP 缓存。 |

## 快速开始

1. 从完整套件启动 **PowerCommTools**，双击工具图标打开；再次双击会切回原窗口。
2. 104、61850 可以同时运行。每个工具独立进程、独立窗口，不必来回切换工作台页面。
3. 启动时选择协议模式；Modbus 提供 TCP 主站、RTU 主站、TCP 设备模拟。没有现场设备时，可使用内置模拟器或下方样例。

- **独立协议工具下载：** [夸克网盘](https://pan.quark.cn/s/8d6b90b0339f?pwd=m7XY)（提取码：`m7XY`）。独立版与工作台完整套件不同。
- **构建完整套件：** [Windows / Linux 构建说明](docs/build.md)。项目使用 Qt 6.10、Qt Quick/QML、C++17 和 CMake；协议和文件解析复用 PowerCommFramework。

下方四段实录拍摄于 Modbus 接入工作台前。103 使用说明见 [串口主站诊断](docs/design/iec103master.md)。Modbus 可从标题栏离线打开 [使用说明](docs/design/modbusguide.md)。开发细节见 [TCP 主站](docs/design/modbustcp.md)、[RTU 主站](docs/design/modbusrtu.md)及[本机 TCP 设备模拟](docs/design/modbustcpsimulator.md)。

## 四个工具实录

以下是 Linux 上实际运行的程序录屏，可在 README 直接播放。演示使用合成工程文件、本机模拟服务端和隔离测试网络，未连接或操作现场设备。

### PowerComm104

连接本机模拟站，接收总召结果，再切到遥测，对照下方的通信日志和原始报文。

![IEC 104 客户端连接模拟站、接收总召并查看遥测和报文](docs/images/demos/iec104.gif)

[样例点表](docs/examples/iec104points.csv) · [IEC 104 使用说明](docs/iec104.md) · [现场检查清单](docs/iec104-field-checklist.md)

### PowerComm61850

载入合成 SCL 模型，连接模拟 IED，通过 MMS 读取断路器状态和母线频率，再查看对象详情。

![IEC 61850 客户端连接模拟 IED，读取点值并查看对象详情](docs/images/demos/iec61850.gif)

[样例 SCL 模型](docs/examples/demostation.scd) · [MMS 客户端说明](docs/iec61850client.md) · [模拟服务端说明](docs/iec61850server.md) · [现场检查清单](docs/iec61850-field-checklist.md)

### 文件浏览

在 SCL 模型里查看逻辑节点、数据集与报告关联，再切到 SVG 接线图进行缩放，两个文件都保持打开。

![文件浏览在 SCL 模型和 SVG 接线图之间切换](docs/images/demos/files.gif)

[样例 SCL 模型](docs/examples/demostation.scd) · [样例接线图](docs/examples/demobay.svg)

### 网络调试

对本机端点分别做 Ping 和 TCP 检测，再查询测试地址的预测出口和下一跳。TCP 连通只代表端口接受连接，不代表 IEC 协议握手成功。

![网络调试显示本机 Ping 与 TCP 结果，再查看 IPv4 路由](docs/images/demos/network.gif)

## 项目文档

- [系统架构](ARCHITECTURE.md) · [构建与打包](docs/build.md) · [专题文档索引](docs/README.md)
- [IEC 104 界面截图](docs/images/screenshots/104-server.png) · [IEC 61850 界面截图](docs/images/screenshots/61850-server.png) · [通信日志保存](docs/logging.md)
- 问题反馈：`wangjun7665@gmail.com`
