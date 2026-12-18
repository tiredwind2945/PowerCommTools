# PowerCommTools

[English](README.md) · **简体中文** · [日本語](README.ja.md) · [한국어](README.ko.md) · [Français](README.fr.md)

面向变电站调试和故障排查的桌面工作台。四种协议调试工具、工程文件浏览、网络诊断集成在一个入口。104、61850 等工具各自运行在独立进程和窗口里，可以同时使用。

在工作台标题栏点击主题按钮旁的语言图标，即可切换工作台及其启动的六个工具。已打开的工具不必重启。[语言支持与限制](docs/internationalization.zh-CN.md)。

[工具一览](#六个工具) · [界面动图](#界面动图) · [快速开始](#快速开始) · [中文 Wiki](https://github.com/tiredwind2945/PowerCommTools/wiki/Home-zh-CN)

## 六个工具

| 工具 | 现场用途 |
| --- | --- |
| [**PowerComm104**](docs/iec104.zh-CN.md) | IEC 60870-5-104 客户端与服务端模拟。执行总召，按点表核对遥信、遥测；查看原始 APDU、会话事件和离线通信快照。 |
| [**PowerComm61850**](docs/iec61850client.zh-CN.md) | IEC 61850 MMS 客户端与服务端模拟。载入 SCL、浏览 IED、读取 MMS 值和品质、排查报告订阅；也可按 SCL 模型启动模拟服务端。 |
| [**PowerCommModbus**](docs/design/modbusguide.zh-CN.md) | Modbus TCP 主站、RTU 主站与本机 TCP 设备模拟。读寄存器，核对地址偏移、字序与倍率，查看收发报文；用本机电表模板试读已知值。 |
| [**PowerComm103**](docs/design/iec103master.zh-CN.md) | IEC 60870-5-103 串口主站与装置模拟。核对串口链路、轮询、总召与带时标 SOE；用 CSV 关联点名，把事件追溯到 FT1.2 报文。 |
| [**文件浏览**](docs/sclcomparison.zh-CN.md) | 浏览 SCL/CCD、RCD、CIM/E 和点表，对比 SCL 版本，打开 SVG/DWG 图纸与 COMTRADE 波形，支持多标签。 |
| [**网络调试**](docs/networktools.zh-CN.md) | 分别做 Ping、TCP 检测，指定源地址，查看网卡、IPv4 路由和 ARP，导出检测证据。 |

## 界面动图

实录依次展示工作台、104、61850、Modbus、103、文件浏览和网络调试。在 Linux 隔离环境录制，使用样例文件和本机测试环境，未连接现场设备。

![PowerCommTools 中文工作台与六个工具的真实界面](docs/images/demos/workbench-tour-zh-cn.gif)

## 快速开始

1. 启动完整套件里的 **PowerCommTools**。双击工具打开；已运行时再次双击会切回原窗口。
2. 按任务选客户端／主站或模拟端。没有现场设备时，先用[样例工程](docs/examples/)或本机模拟器。
3. Windows 可用 `install/bin/packagewindows.bat` 日常打包，或用 `install/bin/packagewindowsrelease.bat` 生成高压缩正式包。两个入口均包含六个工具；源码构建要求见[构建指南](docs/build.zh-CN.md)。

**独立 104 / 61850 下载：** [夸克网盘](https://pan.quark.cn/s/8d6b90b0339f?pwd=m7XY)（提取码：`m7XY`）。这里不是完整工作台安装包。

## 文档

[使用指南](docs/wiki/Home-zh-CN.md) · [系统架构](ARCHITECTURE.md) · [构建与打包](docs/build.zh-CN.md) · [通信日志](docs/logging.zh-CN.md) · [文档索引](docs/README.zh-CN.md)

问题反馈: `wangjun7665@gmail.com`
