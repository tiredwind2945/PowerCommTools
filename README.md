# PowerCommTools

`PowerCommTools` 是一套面向电力自动化、变电站调试、远动通信、协议开发与工程测试人员的桌面端电力通信工具集。

IEC104 当前提供客户端与服务端标签页；服务端支持监听、客户端会话、模拟点表、
主动上送和通信日志，使用入口与范围见 [服务端说明](docs/iec104server.md)。

设置页支持跟随系统、简体中文和 English，切换后保留工作区与连接。
当前中英翻译覆盖应用外壳、IEC104、IEC61850、网络、文件分析、Modbus、共享通信日志和
统一运行时状态；历史记录的语言边界见
[界面语言与翻译](docs/internationalization.md)。

项目采用：

> 一个统一桌面框架 + 多个协议工具模块 + PowerCommApp 统一业务运行时 + PowerCommCore 公共核心库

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

IEC104/IEC61850 的业务点、协议绑定、实时值和点间映射由：

```text
PowerCommApp
```

统一编排；协议实现、工程文件解析等底层公共能力由：

```text
PowerCommCore
```

统一提供。

---

# 一、整体架构

项目关系：

```text
PowerCommFramework
├── PowerCommApp          统一业务运行时
├── PowerCommCore         协议与数据能力
└── PowerCommFoundation   日志等产品无关基础能力
             │
             ↓
      PowerCommTools      电力通信工具集
```

其中 `PowerCommApp` 负责：

```text
业务点与协议地址解耦
IEC104 / IEC61850 通道与绑定
实时点值存储
点间映射
统一启停、状态和错误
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

统一工程运行路径为：

```text
产品工程工作流
    ↓ 类型安全的 ProjectModel + 不可变资源快照
PowerCommAppRuntimeService
    ↓
PowerComm::App（IEC104 / IEC61850 共用业务点运行时）
    ↓
PowerCommCore
```

现有 IEC104/IEC61850 Client/Server 页面是协议调试工具，继续直接调用 Core，以保留读写、
控制、原始报文和连接诊断能力；跨协议业务点映射不得在这些 Controller 中另建一套运行时。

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
├── powercommfoundation/
│   ├── core/
│   ├── app/
│   └── foundation/
├── powercommtestdata/
├── powercommtools/
└── pointmatchguide/
```

PowerCommTools 通过 CMake 引用同级 `powercommfoundation` 仓库中的 App、Core 和 Foundation
组件。统一工程运行时链接 `PowerComm::App`；进程日志链接 `PowerComm::Logging`；各协议调试
Controller 按需直接链接 Core 的独立公共目标。

## 共享工程测试数据

同级仓库 `../powercommtestdata` 是本工具与其他 PowerComm 工程共用的工程测试数据源，可用于文件浏览、解析与校验、点表导入以及大文件人工验证。选择样本时以该仓库 `archive_manifest.csv` 中的稳定 ID 和 `CurrentPath` 为准，并核对 SHA-256；不要把共享工程文件复制进本仓库，也不要在代码、脚本或配置中写死开发机绝对路径。

可重复的单元测试仍应使用本仓库内最小、合成或脱敏的夹具。共享样本适用于已显式准备 `powercommtestdata` 的本地或集成验证；样本的新增、归类、改名和用途记录统一回到该仓库维护，并遵循其 README 与 `SAMPLE_INDEX.md`。

> 当前边界：PowerCommTools 使用 Qt 6，并同时启用 Core 的 Data、SclData、Modbus、IEC104、
> IEC61850 Client 和基于 libiec61850 的 IEC61850 Server。PowerCommApp 统一运行时固定使用
> SclData、IEC104 和 IEC61850 Client/Server，不支持 Qt 5 或 LEGACY Server 后端。文件浏览使用
> Core 的 SCL、RCD、CIM/E、XLS/XLSX 等解析与校验能力；产品侧承担异步调度、展示和交互。

例如：

```cmake
add_subdirectory(
    ${CMAKE_CURRENT_SOURCE_DIR}/../powercommfoundation/core
    ${CMAKE_CURRENT_BINARY_DIR}/powercommcore
)
add_subdirectory(
    ${CMAKE_CURRENT_SOURCE_DIR}/../powercommfoundation/app
    ${CMAKE_CURRENT_BINARY_DIR}/powercommapp
)
```

统一工程运行服务链接 App，协议调试模块按需链接 Core：

例如：

```cmake
target_link_libraries(product_runtime PRIVATE PowerComm::App)
target_link_libraries(protocol_debug_tools PRIVATE
    PowerComm::IEC104
    PowerComm::IEC61850Client
    PowerComm::IEC61850Server
    PowerComm::Data)
```

源码目录不存在时，CMake 分别消费已安装的 `PowerCommApp`、`PowerCommCore` 和
`PowerCommFoundation` 包。完整变量与命令见 [构建说明](docs/build.md)。

---

# 七、依赖原则

整个项目遵循：

```text
UI
 ↓
Tool / Module
 ↓
Service / ViewModel
 ├─ 协议调试 ─────────────→ PowerCommCore ─→ 第三方库
 └─ 统一工程运行 → PowerCommApp ────────────┘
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

IEC104 是当前第一阶段重点模块。

## IEC104 Client

计划支持：

- TCP 连接
- 断开
- STARTDT / STOPDT
- 总召
- 时钟同步
- 遥控
- 遥信接收
- 遥测接收
- 自动重连
- 实时状态
- 收发统计
- 报文监视

页面负责参数和展示。

实际通信通过 PowerCommCore 完成。

---

## IEC104 Server

计划支持：

- Server 启动 / 停止
- 多客户端连接
- 总召响应
- 遥信模拟
- 遥测模拟
- 遥控响应
- 时钟同步响应
- 主动上送
- 数据初始化
- 批量模拟

---

## 报文监视

建议显示：

```text
时间
方向
连接
Type ID
COT
CA
IOA
Value
Raw Hex
```

支持：

- 暂停
- 清空
- 搜索
- 过滤
- 复制
- 十六进制查看
- 结构化解析
- 导出

报文解析必须复用 PowerCommCore。

禁止重新实现一套 IEC104 ASDU Parser。

---

## 点表管理

计划支持：

- Excel
- CSV
- RCD
- 手工编辑
- 搜索
- 排序
- 过滤
- 重复点检查
- 地址检查
- 导入
- 导出

数据解析和校验优先复用 PowerCommCore。

---

## 批量模拟

基于点表批量执行：

```text
遥信
遥测
状态变化
周期变化
随机变化
指定值
批量初始化
```

用于：

- 主站联调
- 自动化测试
- 性能测试
- 协议验证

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

# 十五、工程工作区与统一运行时

应用启动时已经创建进程级 `PowerCommAppRuntimeService`，持有 IEC104/IEC61850 共用的内存
`ProjectRuntime`，并向 QML 提供启停、状态和结构化错误。产品 C++ 工作流通过类型安全接口装载
`ProjectModel` 和不可变资源快照，不使用 QVariantMap 复制 App 模型。

当前尚未实现持久工程根和工程编辑/加载页面。后续可以增加：

```text
Workspace
```

用于保存：

```text
当前协议连接
SCD 文件
点表
Server 配置
模拟参数
窗口布局
过滤条件
```

从而形成真正的工程化使用方式。

持久化介质、原子保存、备份和迁移 UI 属于 PowerCommTools；公共模型校验、运行时和 104/61850
数据闭环属于 PowerCommApp。

---

# 十六、技术栈

当前技术栈：

```text
Qt 6.10
C++17
CMake
Windows + Linux
```

PowerCommTools 可以使用：

```text
QtCore
QtGui
QtQml
QtQuick
QtQuickControls2
QtNetwork
```

以及项目实际需要的其他模块。

统一业务运行时通过 PowerCommApp 提供，底层通信与数据能力通过 PowerCommCore 提供。

---

# 十七、开发路线

## Phase 1

基础框架：

- [x] QML 应用窗口地基
- [x] 左侧导航地基
- [x] 模块目录与页面框架
- [x] PowerCommCore IEC104 Qt 6 集成
- [x] PowerCommApp Qt 6 集成与进程级统一运行时服务
- [x] 统一日志底座（进程日志持久化与结构化通信日志）
- [ ] 统一设置
- [ ] 公共表格组件

IEC104：

- [x] IEC104 Client（连接参数、自动总召、实时遥信/遥测与统计）
- [x] IEC104 Server（监听、会话、点表、模拟值和主动上送）
- [x] 结构化通信日志与报文监视基础能力
- [ ] 点表管理

---

## Phase 2

- [ ] IEC104 批量模拟
- [ ] IEC104 离线报文解析
- [x] IEC61850 Client（IED 级四遥浏览、读写/控制、报告订阅与通信日志）
- [x] IEC61850 Server 模型浏览与四遥模拟
- [x] SCD / ICD / CID / SSD 只读解析
- [x] SCD Viewer
- [x] RCD Viewer
- [x] XLS/XLSX 主站点表浏览
- [x] CSV 主站点表浏览
- [x] CCD 装置配置浏览
- [x] COMTRADE CFG/DAT 配对解析、波形及采样数据浏览
- [x] SVG 原图预览、缩放、拖动及节点与属性结构浏览
- [x] DWG 只读浏览、缩放拖动及按图中文字名称定位

---

## Phase 3

- [x] IEC61850 Client Report 订阅与调试
- [x] IEC61850 Client Write/Control 调试
- [x] IEC61850 Server（SCD/ICD/CID、多 IED、A/B 地址映射与启停清理）
- [ ] 数据集工具
- [ ] RCB 工具

---

## Phase 4

- [ ] IEC101
- [x] Modbus RTU 协议通信与调试原型（TCP 当前仍为模拟原型）
- [x] CIM/E Viewer
- [ ] 点表转换
- [ ] CSV / Excel 工具
- [x] PowerCommApp 61850 ↔ 104 公共映射运行时接入
- [ ] PowerCommTools 统一工程编辑、资源快照与运行监控页面

---

## Phase 5

逐步发展为：

```text
电力自动化通信测试平台
```

增加：

- 测试任务
- 自动模拟
- 自动测试
- 多协议联动
- 工程工作区
- 测试结果
- 报告导出

---

# 十八、当前开发重点

当前工作从单协议调试能力转向统一工程运行，优先顺序为：

```text
PowerCommTools 现有 IEC104 / IEC61850 调试工具
        ↓
PowerCommApp 统一运行时服务（已接入）
        ↓
持久工程根与原子保存
        ↓
SCD 等资源的不可变快照
        ↓
业务点、Binding 与 Mapping 编辑/校验
        ↓
统一启停、状态与错误监控
        ↓
自动测试与报告
```

原则：

> 一个模块做到真正可用，再开始下一个核心模块。

---

# 十九、长期方向

最终架构：

```text
        PowerCommCore                       PowerCommFoundation
  IEC104 / IEC61850 / Data                         Logging
          │        │                                  │
          │        └────→ PowerCommApp                 │
          │          业务点 / 绑定 / 映射 / 运行时     │
          │                       │                    │
          └───────协议调试────────┼────────────────────┘
                                  ↓
                           PowerCommTools
                                │
           ┌────────────────────┼────────────────────┐
           ↓                    ↓                    ↓
       通信调试              数据查看             工程运行/自动测试
```

最终希望形成：

> 一套真正适合电力自动化工程人员长期使用的通信、数据和测试工具平台。

IEC104 客户端和服务端均支持 [XLS/XLSX/CSV 点表导入](docs/iec104pointimport.md)，分别用于接收点描述匹配和模拟数据源配置。
