# PowerCommTools 使用指南

[English](Home.md) · **简体中文** · [日本語](Home-ja.md) · [한국어](Home-ko.md) · [Français](Home-fr.md) · [返回项目首页](../../README.zh-CN.md)

按现场任务选择工具，先用样例和本机模拟器核对预期结果，再接入经过授权的测试环境。

![工作台及六个工具的中文界面实录](../images/demos/workbench-tour-zh-cn.gif)

## 工具速查

| 工具 | 现场用途 |
| --- | --- |
| [**PowerComm104**](../iec104.zh-CN.md) | IEC 60870-5-104 客户端与服务端模拟。执行总召，按点表核对遥信、遥测；查看原始 APDU、会话事件和离线通信快照。 |
| [**PowerComm61850**](../iec61850client.zh-CN.md) | IEC 61850 MMS 客户端与服务端模拟。载入 SCL、浏览 IED、读取 MMS 值和品质、排查报告订阅；也可按 SCL 模型启动模拟服务端。 |
| [**PowerCommModbus**](../design/modbusguide.zh-CN.md) | Modbus TCP 主站、RTU 主站与本机 TCP 设备模拟。读寄存器，核对地址偏移、字序与倍率，查看收发报文；用本机电表模板试读已知值。 |
| [**PowerComm103**](../design/iec103master.zh-CN.md) | IEC 60870-5-103 串口主站与装置模拟。核对串口链路、轮询、总召与带时标 SOE；用 CSV 关联点名，把事件追溯到 FT1.2 报文。 |
| [**文件浏览**](../sclcomparison.zh-CN.md) | 浏览 SCL/CCD、RCD、CIM/E 和点表，对比 SCL 版本，打开 SVG/DWG 图纸与 COMTRADE 波形，支持多标签。 |
| [**网络调试**](../networktools.zh-CN.md) | 分别做 Ping、TCP 检测，指定源地址，查看网卡、IPv4 路由和 ARP，导出检测证据。 |

## 按任务开始

### 核对 IEC 104 点表和总召
打开 104 客户端或模拟服务端。先导入[样例点表](../examples/iec104points.csv)，在隔离环境核对点地址和总召结束，再把值、品质和通信报文对起来。需要交接时，保留本次会话的快照或诊断包。
[现场检查清单](../iec104-field-checklist.zh-CN.md) · [通信日志](../logging.zh-CN.md)

### 核对 IEC 61850 数据和报告
载入[样例 SCL](../examples/demostation.scd)，用 MMS 客户端核对对象引用和点值，再检查报告控制块、订阅状态和报告条目。模拟端可以用 SCL 模型启动。MMS 能连接不等于报告已经订阅。
[客户端](../iec61850client.zh-CN.md) · [模拟服务端](../iec61850server.zh-CN.md) · [现场检查清单](../iec61850-field-checklist.zh-CN.md)

### 在本机复核 Modbus 读值
在 TCP 模拟端启动内置电表，用主站试读。先核对设备手册编号与报文偏移，再核对寄存器个数、数据类型和字序。TCP 模拟只监听回环，不能作为 RTU 串口从站。
[Modbus 手册](../design/modbusguide.zh-CN.md)

### 区分 IEC 103 串口、轮询和总召问题
在隔离虚拟串口或台架用主站与装置模拟。分别核对串口打开、链路握手、数据轮询及总召完成；用 SOE 行关联帧和 CSV 点名。主站会发送查询，不是被动监听器，也不支持遥控、对时和定值写入。
[IEC 103 串口台架与诊断](../design/iec103master.zh-CN.md)

### 打开工程资料或排查网络
文件浏览支持多标签：可对比两版 SCL，切到 [SVG 接线图](../examples/demobay.svg)，或查看 COMTRADE 波形。网络调试先按需选择源网卡的地址，将 Ping、TCP 和本机路由结果分开记录。TCP 成功只说明端口可连接，不证明应用协议握手成功。
[文件对比](../sclcomparison.zh-CN.md) · [网络工具说明](../networktools.zh-CN.md)

## 构建、打包与验证边界

完整套件使用 Qt 6.10、Qt Quick/QML、C++17、CMake 和 PowerCommFramework。Windows 两个完整打包入口都要求六个子程序；仅自定义源码构建可按组件选择。Linux 实录、回环联调和虚拟串口验证不等于现场设备或实物串口验收。

[系统架构](../../ARCHITECTURE.md) · [构建与发布打包](../build.zh-CN.md) · [文档索引](../README.zh-CN.md)
