# PowerCommTools

`PowerCommTools` 是一套面向电力自动化、变电站调试、远动通信、协议开发与工程测试人员的桌面端电力通信工具集。

同一源码树还生成 `PowerComm104`、`PowerComm61850` 和 `PowerCommModbus` 三个独立入口。
它们直接打开 IEC104 工作区、IEC61850 工作区或 Modbus 工作区，复用各自协议 QML 模块及公共控件、
语言、日志和窗口基础设施，不链接完整工具集页面，也不复制协议或产品逻辑。
PowerComm61850 启动时还可选择文件查看，复用文件分析工作区浏览和校验 SCD、ICD、CID 和 SSD 文件。

> 2026-09-23 变更：`PowerComm104Test` 规约测试配合工具已从本仓库移除，转移至独立仓库维护，不再在本源码树构建。

IEC104 当前提供客户端与服务端标签页；服务端支持监听、客户端会话、模拟点表、
主动上送和通信日志，使用入口与范围见 [IEC104 模块说明](docs/iec104.md)。

设置页支持跟随系统、简体中文和 English，切换后保留工作区与连接。
当前中英翻译覆盖应用外壳、IEC104、IEC61850、网络、文件分析、Modbus 和共享通信日志；
历史记录的语言边界见
[界面语言与翻译](docs/internationalization.md)。

项目采用：

> 一个统一桌面框架 + 多个彼此独立的协议与数据工具模块 + PowerCommCore 公共核心库

的架构。

`PowerCommTools` 主要负责：

- 产品界面
- 工具入口
- 用户交互
- 参数配置
- 数据展示
- 报文监视
- 点表管理
- 批量模拟
- 数据查看与转换
- 工程辅助工具

协议实现、工程文件解析等底层公共能力由：

```text
PowerCommCore
```

统一提供。

## 独立工具界面

以下为 **PowerComm104** 和 **PowerComm61850** 的原生 Qt/QML 截图。画面为离线示例，不代表实际连接状态或测试结果；点击图片可查看原图。

### PowerComm104

**客户端调试**：按点类型查看点表、信息体地址和点值。未连接时不产生实时测值。

[![PowerComm104 客户端调试（离线示例）](docs/images/screenshots/104-client.png)](docs/images/screenshots/104-client.png)

<details>
<summary>模拟服务端</summary>

查看监听配置、模拟点表和客户端会话；下图未启动监听。

[![模拟服务端（离线示例）](docs/images/screenshots/104-server.png)](docs/images/screenshots/104-server.png)

</details>

<details>
<summary>104 工作模式选择</summary>

客户端调试和模拟服务端是两个独立入口。

[![104 工作模式选择（离线示例）](docs/images/screenshots/104-mode-selector.png)](docs/images/screenshots/104-mode-selector.png)

</details>

<details>
<summary>服务端模拟参数</summary>

在启动前查看和设置模拟参数；示例未开始模拟或上送报文。

[![服务端模拟参数（离线示例）](docs/images/screenshots/104-server-simulation.png)](docs/images/screenshots/104-server-simulation.png)

</details>

<details>
<summary>104 故障排查</summary>

按当前状态查看问题线索和建议。未连接时不产生链路诊断结果。

[![104 故障排查（离线示例）](docs/images/screenshots/104-troubleshooting.png)](docs/images/screenshots/104-troubleshooting.png)

</details>

<details>
<summary>104 离线日志</summary>

通过「更多操作 → 打开离线日志」查看事件与原始帧。图中的两条事件和三帧报文来自本地合成日志，不是抓包记录。

[![104 离线日志（合成报文）](docs/images/screenshots/104-offline-log.png)](docs/images/screenshots/104-offline-log.png)

</details>

### PowerComm61850

**客户端调试**：加载本地 SCL 模型后，可在连接 IED 之前核对工程定义与数据对象。

[![PowerComm61850 客户端调试（离线示例）](docs/images/screenshots/61850-client.png)](docs/images/screenshots/61850-client.png)

<details>
<summary>客户端报告订阅</summary>

查看工程模型中定义的报告控制块。截图未建立 MMS 关联或订阅在线报告。

[![客户端报告订阅（离线示例）](docs/images/screenshots/61850-client-reports.png)](docs/images/screenshots/61850-client-reports.png)

</details>

<details>
<summary>工作模式选择</summary>

可进入客户端调试、模拟服务端，或独立使用文件查看。

[![工作模式选择（离线示例）](docs/images/screenshots/61850-mode-picker.png)](docs/images/screenshots/61850-mode-picker.png)

</details>

<details>
<summary>模拟服务端</summary>

基于本地模型选择 IED，核对 MMS 服务参数与模型信息。

[![模拟服务端（离线示例）](docs/images/screenshots/61850-server.png)](docs/images/screenshots/61850-server.png)

</details>

<details>
<summary>文件查看</summary>

不连接设备即可浏览 SCL 文件，查看模型与通信配置并运行文件校验。

[![文件查看（离线示例）](docs/images/screenshots/61850-file-viewer.png)](docs/images/screenshots/61850-file-viewer.png)

</details>

---

# 一、整体架构

项目关系：

```text
PowerCommFramework
├── PowerCommCore         协议与数据能力
└── PowerCommFoundation   日志等产品无关基础能力
             │
             ↓
      PowerCommTools      电力通信工具集
```

`PowerCommCore` 负责：

```text
IEC104
IEC61850
IEC103
SCD / CID
RCD
CIM/E
数据解析
数据导入
数据校验
公共通信能力
```

`PowerCommFoundation` 提供 `PowerComm::Logging` 等产品无关基础能力。

而：

```text
PowerCommTools
```

负责将这些能力组织成真正可供用户使用的桌面工具。

---

# 二、项目目标

项目最终目标是形成一套统一的：

> 电力自动化通信与工程数据调试平台

而不是多个相互独立的小 Demo。

第一阶段重点完成：

```text
IEC104 Client
IEC104 Server
IEC104 报文监视
IEC104 点表管理
IEC104 批量模拟
```

之后逐步加入：

```text
IEC61850
SCD Viewer
CIM/E Viewer
Modbus
IEC101
点表转换
协议解析
自动化测试
```

---

# 三、功能规划

```text
通信工具
├── IEC 60870-5-104
│   ├── IEC104 Client
│   ├── IEC104 Server
│   ├── 报文监视
│   ├── 点表管理
│   └── 批量模拟
│
├── IEC 61850
│   ├── IEC61850 Client
│   ├── IEC61850 Server
│   ├── 模型浏览
│   ├── Report
│   ├── Control
│   └── SCD/CID
│
├── Modbus
├── IEC 60870-5-101
└── 后续协议

数据工具
├── SCD Viewer
├── CIM/E Viewer
├── 点表转换
└── CSV / Excel

辅助工具
├── 十六进制转换
├── 时间戳转换
├── IP / 端口检测
└── 报文解析
```

---

# 四、项目定位

PowerCommTools 不重新实现 IEC104、IEC61850 等协议核心。

例如：

```text
IEC104 Client 页面
        ↓
PowerCommCore::IEC104
        ↓
lib60870 / 自研协议能力
```

IEC61850：

```text
IEC61850 页面
        ↓
PowerComm::IEC61850Client / PowerComm::IEC61850Server
        ↓
第三方 IEC61850 Library
```

文件模型浏览：

```text
SCD / RCD / CIM/E / 主站点表浏览页
    ↓
多文件标签工作区（每个标签独立会话）
    ↓
PowerCommCore::ScdParser / RcdParser / CIMEParser / XlsxParser
    ↓
工程模型与点表数据模型 + Core Validator
    ↓
浏览表格 / 校验问题筛选 / 模型节点与数据行定位
```

因此 PowerCommTools 的重点是：

> 将 Core 能力组织成稳定、易用、适合工程调试的产品。

IEC104/IEC61850 Client/Server 页面都是彼此独立的协议调试工具，直接调用 Core，以保留读写、
控制、原始报文和连接诊断能力。当前产品不提供跨协议业务点映射或统一工程运行。

---

# 五、项目结构

系统边界、当前目录职责和依赖方向统一以 [ARCHITECTURE.md](ARCHITECTURE.md) 为准。
功能专属页面与对应 Controller、Model 放在同一模块目录；`src/qml` 仅保存应用外壳、
主题和稳定复用的纯视觉组件。尚未实现的规划功能不预建空目录。

---

# 六、PowerCommFramework 集成

开发阶段推荐目录：

```text
workspace/
├── powercommframework/
│   ├── core/
│   ├── app/
│   └── foundation/
├── powercommtestdata/
├── powercommtools/
└── pointmatchguide/
```

PowerCommTools 通过 CMake 引用同级 `powercommframework` 仓库中的 Core 和 Foundation
组件。进程日志链接 `PowerComm::Logging`；各协议调试 Controller 按需直接链接 Core 的独立公共目标。

## 共享工程测试数据

同级仓库 `../powercommtestdata` 是本工具与其他 PowerComm 工程共用的工程测试数据源，可用于文件浏览、解析与校验、点表导入以及大文件人工验证。选择样本时以该仓库 `archive_manifest.csv` 中的稳定 ID 和 `CurrentPath` 为准，并核对 SHA-256；不要把共享工程文件复制进本仓库，也不要在代码、脚本或配置中写死开发机绝对路径。

可重复的单元测试仍应使用本仓库内最小、合成或脱敏的夹具。共享样本适用于已显式准备 `powercommtestdata` 的本地或集成验证；样本的新增、归类、改名和用途记录统一回到该仓库维护，并遵循其 README 与 `SAMPLE_INDEX.md`。

> 当前边界：PowerCommTools 使用 Qt 6，并同时启用 Core 的 Data、SclData、Modbus、IEC104、
> IEC61850 Client 和基于 libiec61850 的 IEC61850 Server，不支持 Qt 5 或 LEGACY Server 后端。文件浏览使用
> Core 的 SCL、RCD、CIM/E、XLS/XLSX 等解析与校验能力；产品侧承担异步调度、展示和交互。

例如：

```cmake
add_subdirectory(
    ${CMAKE_CURRENT_SOURCE_DIR}/../powercommframework/core
    ${CMAKE_CURRENT_BINARY_DIR}/powercommcore
)
```

协议调试模块按需链接 Core：

例如：

```cmake
target_link_libraries(iec104_tool PRIVATE PowerComm::IEC104)
target_link_libraries(iec61850_client_tool PRIVATE PowerComm::IEC61850Client)
target_link_libraries(iec61850_server_tool PRIVATE PowerComm::IEC61850Server)
target_link_libraries(data_tool PRIVATE PowerComm::Data)
```

源码目录不存在时，CMake 分别消费已安装的 `PowerCommCore` 和 `PowerCommFoundation` 包。
完整变量与命令见 [构建说明](docs/build.md)。

---

# 七、依赖原则

整个项目遵循：

```text
UI
 ↓
Tool / Module
 ↓
Service / ViewModel
    └─ 协议调试与数据工具 ──→ PowerCommCore ─→ 第三方库
```

禁止：

```text
PowerCommCore
    ↓
PowerCommTools UI
```

也禁止在 PowerCommTools 中重新实现已经属于 PowerCommCore 的底层协议能力。

---

# 八、IEC104 工具

IEC104 已提供客户端调试、模拟服务端、通信日志分析和故障排查。两端共用点表导入、
地址规则、表格交互和通信日志基础能力，协议状态机与报文编解码由 PowerCommCore 提供。

具体使用范围和地址规则只在 [IEC104 模块说明](docs/iec104.md) 维护；系统分层见
[项目架构](ARCHITECTURE.md)，构建和测试命令见 [构建说明](docs/build.md)。

---

# 九、IEC61850 工具

IEC61850 是第二阶段重点模块。

主要计划包括：

```text
IEC61850 Client
IEC61850 Server
模型浏览
Report
Control
SCD / CID
```

底层通信和数据模型优先来自 PowerCommCore。

PowerCommTools 负责：

- 参数配置
- 树形模型展示
- 属性展示
- 操作入口
- Report 页面
- Control 页面
- 日志
- 报文和数据展示

---

# 十、SCD Viewer

SCD Viewer 不自行实现 SCD Parser。

推荐流程：

```text
用户选择 SCD
      ↓
PowerCommCore::ScdParser
      ↓
SCD / SCL Model
      ↓
PowerCommTools
      ↓
树形 / 表格展示
```

Viewer 只负责：

```text
展示
搜索
过滤
定位
查看属性
导出
```

---

# 十一、公共 UI 组件

多个工具稳定复用的纯视觉组件放入：

```text
src/qml/components/
```

必须由 C++ 实现并注册给 QML 的类型，在形成两个以上真实复用点前继续留在所属模块；
需要稳定跨模块复用时再建立共享目录。功能专属页面和组件始终留在所属模块。

例如：

```text
可过滤表格
可排序表格
日志窗口
Hex Viewer
连接状态控件
属性查看器
树形模型浏览器
通用文件选择控件
```

避免 IEC104、IEC61850、SCD Viewer 分别实现功能几乎相同的表格和日志窗口。

---

# 十二、表格设计

协议工具大量使用表格，因此界面统一基于：

```text
QML TableView + C++ QAbstractItemModel
```

封装公共表格能力。

可以逐步支持：

- 点击表头排序
- 多条件过滤
- 搜索
- 显示 / 隐藏列
- 复制
- 导出
- 保存列宽
- 保存列显示状态
- 大数据量性能优化

核心数据模型不应存储在 QTableWidgetItem 中。

---

# 十三、日志

应用已接入 `PowerComm::Logging` 作为进程级日志底座，统一接管 Qt、PowerCommCore 和产品
分类日志，并采用有界异步队列按日写盘和按大小轮转。默认目录、分类与启用方式见
[日志系统](docs/logging.md)。

建议级别：

```text
TRACE
DEBUG
INFO
WARNING
ERROR
```

协议事件和报文继续使用产品侧结构化通信日志窗口；进程日志与其职责互补，尚未合并为同一个
UI 模型。设置页可直接打开全局日志目录或导出不包含用户设置和已打开文档的诊断包。

Core 日志和产品日志已经统一持久化；后续可按需把普通日志通知接入独立的运行日志窗口。

例如：

```text
[IEC104][INFO] Connected to 192.168.1.10:2404
[IEC104][RX] Type=1 COT=3 CA=1 IOA=1001 Value=1
[SCD][ERROR] Parse failed: missing IED name
```

---

# 十四、配置

建议统一管理用户配置：

```text
窗口状态
最近打开文件
最近 IP
最近端口
协议参数
表格列状态
主题
工具配置
```

避免每个页面自行使用不同方式保存配置。

---
