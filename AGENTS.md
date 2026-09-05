# AGENTS

## 项目定位

`PowerCommTools` 是基于 Qt/C++ 开发的电力通信桌面工具集。

PowerCommTools 属于：

> 产品层 / UI 层 / 工具编排层。

通信协议、工程数据解析等公共核心能力由：

```text
PowerCommCore
```

提供。

整体关系：

```text
PowerCommTools
      ↓
PowerCommCore
      ↓
第三方协议库
```

PowerCommTools 不应重新实现已经存在于 PowerCommCore 中的公共协议核心。

---

## 技术栈

```text
Qt 6.10（最低兼容 Qt 6.5）
C++17
CMake
Windows + Linux
```

主要使用：

```text
QtCore
QtGui
QtQml
QtQuick
QtQuickControls2
QtNetwork
```

其他依赖必须根据真实需求引入。

禁止为了简单功能引入重量级第三方框架。

---

# 核心原则

## 1. PowerCommTools 是产品层

PowerCommTools 主要负责：

```text
UI
用户操作
工具页面
数据显示
参数配置
状态展示
日志展示
文件选择
导入 / 导出入口
工具流程组织
```

协议实现和工程数据解析属于 PowerCommCore。

---

## 2. 禁止协议实现分叉

如果 PowerCommCore 已存在：

```text
IEC104
IEC61850
IEC103
ScdParser
RcdParser
CimeParser
```

PowerCommTools 禁止复制一份后自行修改。

例如禁止：

```text
powercommtools/src/iec104core/
```

重新维护 IEC104 协议。

应该：

```text
PowerCommTools IEC104 UI
        ↓
PowerCommCore IEC104
```

发现 Core Bug 时，应修改 PowerCommCore，而不是在 PowerCommTools 中绕过或复制修复。

---

## 3. 产品专属代码留在 PowerCommTools

以下内容属于 PowerCommTools：

```text
MainWindow
导航栏
工具页面
IEC104 Client 页面
IEC104 Server 页面
报文监视页面
SCD Viewer
CIM/E Viewer
设置页面
产品日志窗口
主题
窗口布局
用户配置
```

这些代码不应反向进入 PowerCommCore。

---

# 推荐依赖方向

```text
UI
 ↓
Module / Tool
 ↓
Service / Controller
 ↓
PowerCommCore
```

禁止：

```text
MainWindow
直接承担协议状态机
```

也禁止：

```text
PowerCommCore
      ↓
PowerCommTools Widget
```

---

# UI 与业务分离

界面类负责：

```text
读取用户输入
展示数据
响应用户操作
更新状态
```

复杂逻辑不要全部堆进：

```cpp
ApplicationWindow
QML Page
QML Component
```

例如不要：

```text
点击连接按钮
↓
MainWindow 内部直接实现完整 IEC104 通信
```

而应该：

```text
IEC104 Client Page
      ↓
Iec104ClientController / Service
      ↓
PowerCommCore
```

---

# PowerCommCore 使用规则

调用 Core 前先检查是否已有对应能力。

优先：

```text
复用 Core
```

而不是：

```text
重新实现
```

PowerCommTools 可以围绕 Core 增加：

```text
Adapter
Controller
ViewModel
Service
```

用于适配产品 UI。

但这些层不得复制底层协议实现。

---

# Core API 修改

如果开发 PowerCommTools 时发现 PowerCommCore API 不够用：

禁止第一反应是在 PowerCommTools 内复制 Core 代码。

应先判断：

### 属于通用能力

修改：

```text
PowerCommCore
```

例如：

```text
IEC104 缺少某个报文回调
IEC61850 缺少 Report 数据
ScdParser 缺少必要字段
```

### 属于 PowerCommTools 专属展示需求

保留在：

```text
PowerCommTools
```

例如：

```text
表格排序
页面过滤
列显示
数据显示格式
按钮状态
```

---

# 目录原则

推荐：

```text
src/
├── app/
├── modules/
├── datatools/
├── utilities/
├── widgets/
└── services/
```

协议工具 UI 放：

```text
src/modules/
```

例如：

```text
modules/
├── iec104/
├── iec61850/
├── iec101/
└── modbus/
```

数据工具：

```text
datatools/
```

简单辅助工具：

```text
utilities/
```

真正多个模块复用的 UI：

```text
widgets/
```

跨页面公共服务：

```text
services/
```

---

# 不要过度设计目录

当前属于项目初期。

不要一开始创建大量：

```text
manager
controller
service
repository
factory
provider
adapter
facade
```

却没有真实需求。

遵循：

> 有真实职责再建层。

优先保持项目简单和容易理解。

---

# QML UI 文件规则

正式界面优先使用：

```text
.qml
```

文件。QML 负责布局、视觉状态、输入和轻量交互；C++ 负责 Model、Controller、
Service 和耗时任务。禁止为了沿用 Qt Widgets 习惯，把普通界面全部在 C++ 中创建。

只有性能、平台能力或复杂 Model 确有需要时，才注册 C++ QML 类型。

---

# 命名规范

## 类

```text
PascalCase
```

例如：

```cpp
Iec104ClientPage
PacketMonitorWidget
ScdViewerWidget
```

---

## 成员变量

```text
m_xxx
```

例如：

```cpp
m_client
m_model
m_connected
```

---

## 函数

```text
camelCase
```

例如：

```cpp
connectToDevice()
updateConnectionState()
loadPointTable()
```

---

## 宏

```text
ALL_CAPS
```

---

## 文件名

C++、CMake 辅助文件和普通资源文件统一：

```text
全小写
多词直接连接
不使用下划线
不使用中划线
不使用大写
```

例如：

```text
iec104clientpage.cpp
iec104clientpage.h
packetmonitorwidget.cpp
scdviewerwidget.cpp
```

禁止：

```text
Iec104ClientPage.cpp
iec104_client_page.cpp
iec104-client-page.cpp
```

QML 组件文件按类型名使用 `PascalCase.qml`，例如：

```text
Main.qml
AppPage.qml
PacketTableView.qml
```

---

# QML 对象 id 与 objectName

测试或 C++ 查找确实需要 `objectName` 时统一：

```text
控件缩写 + 功能描述
```

多个单词使用：

```text
_
```

分隔。

例如：

```text
btn_104_connect
btn_104_disconnect
le_104_ip
spb_104_port
lbl_104_connstatus
tbv_104_packet
```

---

# Qt/QML 控件缩写

| 控件 | 缩写 |
| --- | --- |
| Label | lbl |
| CheckBox | chk |
| Button | btn |
| SpinBox | spb |
| ToolButton | btn |
| ComboBox | cmb |
| RadioButton | rdo |
| TextField | le |
| GroupBox | grp |
| TabBar / StackLayout | tab / stk |
| Dialog | dlg |
| Slider | sld |
| ScrollBar | scb |
| TextArea | txb |
| ListView | lsv |
| TableView | tbv |
| TreeView | tree |
| SplitView | sp |
| 图表控件 | plot |

---

# 表格原则

优先使用：

```text
QTableView + Model
```

处理大量数据。

避免大规模协议数据长期使用：

```text
QTableWidget
```

保存。

协议数据应该存在：

```text
Model / 数据对象
```

中。

UI 只负责展示。

---

# 公共 Widget

如果两个以上页面出现明显相同 UI 能力，应考虑抽取。

例如：

```text
PacketTableView
HexViewer
LogWidget
ConnectionStatusWidget
FilterTableView
PropertyViewer
```

不要为了极小重复提前创建大量通用组件。

---

# 线程规则

禁止长时间任务阻塞 GUI 线程。

例如：

```text
网络连接
文件解析
Excel 导入
SCD 大文件解析
批量模拟
大量数据处理
```

必须合理使用：

```text
异步接口
Worker
signals / slots
QThread
线程池
```

UI 线程只负责 UI。

禁止后台线程直接操作 QML 对象或任何 GUI 对象。

---

# signals / slots

模块之间优先使用：

```text
signals / slots
```

进行事件通知。

例如：

```text
connected
disconnected
dataReceived
errorOccurred
progressChanged
finished
```

避免不同页面之间通过裸指针直接修改对方状态。

---

# 生命周期

QObject 优先通过：

```text
parent-child
```

管理生命周期。

普通 C++ 资源使用 RAII。

禁止无理由使用：

```cpp
new
delete
```

确实需要动态创建 QWidget / QObject 时，应明确 parent 或销毁逻辑。

---

# IEC104 页面原则

IEC104 页面不得重新实现：

```text
ASDU
APCI
协议状态机
总召报文编码
遥控编码
TCP 协议处理
```

这些属于 PowerCommCore。

UI 主要负责：

```text
IP
端口
参数
操作按钮
连接状态
数据展示
日志
报文展示
```

---

# IEC61850 页面原则

IEC61850 UI 不直接依赖第三方 IEC61850 Library。

正确：

```text
UI
 ↓
PowerCommCore IEC61850
 ↓
第三方 IEC61850 Library
```

不要：

```text
UI
 ↓
第三方 IEC61850 API
```

否则未来 Core 封装会失去意义。

---

# SCD / CIM/E Viewer

Viewer 只负责：

```text
加载入口
树形展示
表格展示
过滤
搜索
属性展示
导出
```

实际解析优先使用 PowerCommCore。

例如：

```text
ScdViewer
   ↓
PowerCommCore::ScdParser
```

禁止 Viewer 内重新写 XML 解析。

---

# 报文监视

报文监视模块应尽量复用真实协议通信产生的数据。

禁止为了报文监视重新建立另一套 IEC104 / IEC61850 Parser。

报文对象应来自：

```text
PowerCommCore
```

或者由 Core 提供原始报文及结构化解析结果。

---

# 配置管理

用户配置应统一管理。

不要每个页面各自随意使用：

```text
QSettings
JSON
ini
数据库
```

建立统一 Settings Service 后，页面通过统一接口读写。

---

# 日志

PowerCommTools 应使用统一日志机制。

不要在不同模块大量直接：

```cpp
qDebug()
```

作为正式日志。

建议统一：

```text
TRACE
DEBUG
INFO
WARNING
ERROR
```

日志需要能够：

```text
写文件
显示到 UI
过滤
定位模块
记录时间
```

---

# 错误处理

PowerCommCore 返回错误后，PowerCommTools 决定：

```text
状态栏
日志
Toast
Dialog
页面提示
```

如何展示。

不要在 UI 中忽略 Core 错误。

同样不要所有错误都：

```text
QMessageBox
```

阻塞用户操作。

错误展示方式根据严重程度决定。

---

# AI 生成代码要求

AI 修改代码必须：

- 写必要注释。
- 声明和实现合理拆分。
- 单文件原则上不得超过 2000 行。
- 核心逻辑必须可测试。
- 遵循 SOLID，但禁止过度抽象。
- 优先局部修改。
- 修改前搜索已有实现。
- 优先复用现有 Widget / Service / Core 能力。
- 不重复实现 PowerCommCore 已存在能力。
- 不把所有逻辑堆入 MainWindow。
- 不为了架构美观大规模重构无关代码。

---

# AI 修改前检查

Coding Agent 修改前必须：

1. 阅读本 `AGENTS.md`。
2. 阅读相关模块。
3. 判断功能属于 PowerCommTools 还是 PowerCommCore。
4. 搜索 PowerCommCore 是否已有能力。
5. 搜索项目是否已有类似 Widget / Service。
6. 确认线程影响。
7. 确认 UI 生命周期。
8. 尽量局部修改。

如果功能实际属于公共核心：

> 优先建议修改 PowerCommCore。

禁止直接在 PowerCommTools 中复制实现。

---

# 功能归属判断

新增代码前首先判断。

## 通信协议核心

例如：

```text
ASDU
APDU
Report
Control Model
SCD Parser
```

属于：

```text
PowerCommCore
```

---

## 协议工具页面

例如：

```text
IEC104 Client Widget
IEC104 Server Widget
Report 页面
报文监视页面
```

属于：

```text
PowerCommTools
```

---

## 数据解析核心

例如：

```text
ScdParser
RcdParser
CimeParser
```

属于：

```text
PowerCommCore
```

---

## 数据查看工具

例如：

```text
SCD Viewer
CIM/E Viewer
```

属于：

```text
PowerCommTools
```

---

## 通用 UI

例如：

```text
HexViewer
LogWidget
FilterTableView
```

属于：

```text
PowerCommTools/widgets
```

---

# 测试要求

核心 UI 外逻辑需要测试。

例如：

```text
Controller
Service
Model
数据转换
过滤
状态逻辑
```

至少覆盖：

```text
正常
边界
异常
重复操作
错误状态
```

修改现有功能后应进行回归测试。

涉及 PowerCommCore + PowerCommTools 的流程时，应增加必要的集成测试。

---

# UI 冒烟测试

完成主要页面后至少验证：

```text
页面能打开
按钮状态正确
输入能够读取
无连接时不会崩溃
重复点击不会创建重复任务
页面关闭时资源正确释放
切换页面不会崩溃
错误能正常显示
```

---

# 工作约束

默认禁止编译 / 构建完整项目。

包括：

```text
cmake 完整配置
完整编译
运行正式产品
```

原则上只修改代码。

唯一例外：

> 测试目标可以编译、运行并验证。

如果用户明确要求：

```text
编译
运行
排查编译错误
验证完整应用
```

则按用户要求执行。

---

# 修改范围约束

未经明确要求禁止：

- 大规模重构。
- 修改无关模块。
- 更换 Qt 版本。
- 更换 C++ 标准。
- 更换 CMake。
- 替换 PowerCommCore。
- 复制 PowerCommCore 代码。
- 引入重量级第三方框架。
- 大规模移动目录。
- 大规模重命名文件。
- 将协议核心重新写入 PowerCommTools。
- 将所有页面逻辑集中到 MainWindow。

---

# 当前开发优先级

当前阶段：

```text
1. 建立 PowerCommTools 基础主框架
2. 正确集成 PowerCommCore
3. 建立统一导航
4. 建立统一日志
5. 建立统一设置
6. 完成 IEC104 Client
7. 完成 IEC104 Server
8. 完成报文监视
9. 完成点表管理
10. 完成 IEC104 批量模拟
11. 再进入 IEC61850
```

不要同时开始多个大型协议模块。

---

# 最重要的项目边界

始终保持：

```text
PowerCommTools
=
产品
UI
工具
交互
展示
```

以及：

```text
PowerCommCore
=
协议
解析
模型
公共底层能力
```

遇到代码归属不明确时，首先问：

> 这段代码脱离 PowerCommTools 的 UI 后，是否仍然是一项通用电力通信或工程数据能力？

如果答案是：

```text
是
```

优先考虑 PowerCommCore。

如果答案是：

```text
否
```

留在 PowerCommTools。

最终目标不是让 PowerCommTools 自己拥有所有代码，而是：

> 让 PowerCommTools 成为 PowerCommCore 各项能力最好用、最完整的桌面工具入口。
