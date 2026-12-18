# PowerCommTools 网络检测工具需求设计

[English](networkdiagnosticsrequirements.md) · **简体中文**

> 模块：网络工具 / Ping + TCP 端口检测\
> 目标技术栈：Qt 6 + QML + C++\
> 核心依赖：PowerCommCore（优先复用网络能力）\
> 文档版本：V1.0\
> UI 参考：[网络检测页面原型](networkdiagnosticsprototype.png)

---

## 1. 设计目标

本页面用于变电站现场、联调环境和日常网络排障，快速完成以下动作：

1. 判断目标 IP / 域名是否可达；
2. 查看 Ping 延迟、超时、失败等情况；
3. 判断指定 TCP 端口是否可建立连接；
4. 支持选择本地网卡 / 源 IP，解决多网卡、A/B 网环境下“走错网卡”的问题；
5. 对 IEC 104、IEC 61850 MMS、Modbus TCP 等常见协议端口提供快捷输入；
6. 同时提供结构化检测结果和详细日志，便于现场快速判断和后续保存。

本页面不是端口扫描器，也不是抓包工具。V1 聚焦于“指定目标 + Ping + 单个 TCP 端口检测”。

---

## 2. 当前原型合理性分析

### 2.1 总体评价

当前界面整体结构是合理的，适合作为 PowerCommTools 的正式页面继续实现。

页面形成了清晰的四区结构：

```text
┌──────────────────────┬──────────────────────────┐
│ 检测设置              │ 检测结果                  │
│ 目标 / 网卡 / Ping    │ Ping / TCP 结构化结果     │
│ TCP 端口 / 开始停止   │                          │
├──────────────────────┼──────────────────────────┤
│ 详细检测日志          │ 常用协议端口              │
│ 原始过程、错误详情    │ 2404 / 102 / 502 ...     │
└──────────────────────┴──────────────────────────┘
```

主流程也比较自然：

```text
设置参数 → 开始检测 → 查看结果 → 必要时看详细日志
```

对于桌面工程工具来说，比把 Ping、TCP 检测拆成两个页面更高效。

### 2.2 建议保留的设计

- Ping 与 TCP 放在同一页面；
- “开始检测 / 停止”作为唯一主操作；
- 顶部结果表用于快速判断；
- 底部日志用于查看详细过程；
- 常用协议端口独立成快捷区域；
- 明确显示失败原因，而不仅仅显示“失败”；
- 支持保存日志和自动滚动；
- 使用状态圆点区分成功 / 失败。

### 2.3 实现前必须修正的交互问题

#### 2.3.1 “Ping 次数”和“连续 Ping”冲突

当前同时存在：

- Ping 次数 = 4；
- 连续 Ping（不停止）。

两者不能同时生效。

规则定义为：

```text
连续 Ping = false
    → 按 Ping 次数执行

连续 Ping = true
    → Ping 次数控件禁用
    → 一直执行，直到用户点击“停止”
```

V1 连续 Ping 的发送间隔固定为约 1000 ms，不额外增加“Ping 间隔”控件。

#### 2.3.2 TCP 检测不能依赖 Ping 成功

现场存在非常常见的情况：

```text
Ping 失败，但 TCP 2404 / 102 可以正常连接
```

原因可能是对端禁用了 ICMP。

因此：

> Ping 与 TCP 必须作为两个独立检测任务，不能因为 Ping 失败就跳过 TCP。

#### 2.3.3 本地网卡必须显示源 IP

下拉框不要只显示“以太网 1 / 以太网 2”。

推荐显示：

```text
自动选择（默认路由）
以太网 · 192.168.1.25
USB Ethernet · 172.18.87.10
USB Ethernet 2 · 172.18.81.10
```

用户明确选择网卡后，Ping 和 TCP 都应尽可能绑定该源地址。

#### 2.3.4 IEC 61850 端口名称修改

端口 102 对应的是 IEC 61850 中的 MMS/TCP 通信，不应笼统写成整个 IEC 61850 协议。

界面建议使用：

```text
IEC 61850 MMS    102
```

#### 2.3.5 “使用”按钮语义必须固定

常用协议端口中的“使用”按钮只做一件事：

> 将该端口填写到左侧“目标端口”输入框。

不要点击“使用”后立即开始检测，避免误操作。

#### 2.3.6 “刷新”按钮建议修改

检测结果本身应实时更新，因此“刷新”语义不强。

V1 建议将其改为：

```text
清空结果
```

如果仍保留“刷新”，其含义只能是重新刷新数据模型显示，不得重新发起网络检测。

---

## 3. 页面布局

### 3.1 页面整体

桌面端使用上下两行布局。

推荐比例：

```text
第一行高度约 58%
第二行高度约 42%
```

第一行：

```text
检测设置 46% | 检测结果 54%
```

第二行：

```text
详细检测日志 63% | 常用协议端口 37%
```

最小建议窗口尺寸：

```text
1100 × 680
```

低于最小宽度时优先保证控件可用，不允许文字、表格严重重叠。

### 3.2 视觉原则

沿用当前原型的轻量现代桌面风格：

- 页面浅色背景；
- 白色卡片；
- 轻蓝色边框；
- 8～12 px 圆角；
- 主操作使用主题蓝色；
- 成功使用绿色状态点；
- 失败使用红色状态点；
- 禁用态使用浅灰；
- 日志区使用深色等宽字体背景。

所有颜色、字号、圆角必须来自统一 Theme，不允许在各 QML 页面散落硬编码。

---

## 4. 检测设置区域

### 4.1 目标 IP / 域名

控件：文本输入框。

支持：

- IPv4；
- IPv6（如果底层能力支持）；
- 域名。

示例：

```text
192.168.1.102
172.18.87.101
ied01.station.local
```

校验规则：

- 不能为空；
- 去除首尾空格；
- 域名解析失败时给出明确错误；
- 输入错误时禁止开始检测并在控件附近提示。

### 4.2 本地网卡

控件：ComboBox。

第一项固定为：

```text
自动选择（默认路由）
```

其他项来自当前系统可用网卡 / 地址。

只显示：

- 已启用；
- 可用于 IP 通信；
- 非无效地址。

建议的数据字段：

```text
interfaceName
friendlyName
localAddress
addressFamily
isUp
isLoopback
isDefaultRoute
```

用户选择明确源地址后，本次检测使用该源地址。

### 4.3 Ping 次数

控件：SpinBox。

默认值：

```text
4
```

范围：

```text
1 ~ 100
```

当“连续 Ping”开启时禁用。

### 4.4 超时时间

控件：SpinBox。

单位：ms。

默认：

```text
1000 ms
```

范围：

```text
100 ~ 30000 ms
```

作用于单次 Ping 和 TCP 连接超时。

如果后续认为两种超时需要分离，再扩展为 Ping Timeout / TCP Timeout；V1 使用统一值即可。

### 4.5 连续 Ping

控件：CheckBox。

默认：关闭。

开启后：

- Ping 次数失效并禁用；
- Ping 以约 1 秒间隔持续执行；
- 必须由“停止”结束；
- TCP 检测仍然只执行一次，不随 Ping 循环。

### 4.6 检测 TCP 端口

控件：CheckBox。

默认：开启。

关闭后：

- “TCP 端口设置”区域整体进入禁用态；
- 开始检测时只执行 Ping。

### 4.7 目标端口

控件：SpinBox 或只允许数字的 TextField。

默认：

```text
2404
```

范围：

```text
1 ~ 65535
```

### 4.8 常用端口快捷按钮

左侧设置区保留少量高频快捷按钮：

```text
2404
102
+ 自定义
```

点击 2404 / 102：

> 只修改“目标端口”的值，不启动检测。

“+ 自定义”用于添加用户常用端口预设，可作为 V1.1；如果 V1 暂不实现持久化，自定义按钮可以暂时仅弹出端口输入对话框。

### 4.9 开始检测

主按钮。

开始前依次校验：

1. 目标地址；
2. 本地源地址是否合法；
3. Ping 参数；
4. TCP 开启时端口是否合法。

检测开始后：

- 开始按钮禁用；
- 停止按钮启用；
- 会影响本次任务的输入控件禁用；
- 结果和日志实时追加；
- UI 主线程不得阻塞。

### 4.10 停止

初始禁用。

点击后：

- 立即进入 `Stopping`；
- 取消连续 Ping；
- 中止仍在等待中的 TCP 连接；
- 已完成记录保留；
- 最终返回 Idle 状态。

停止操作必须是幂等的，多次点击不能崩溃。

---

## 5. 检测执行逻辑

### 5.1 有限 Ping + TCP

示例配置：

```text
Ping 次数 = 4
连续 Ping = false
TCP = true
端口 = 2404
```

开始后：

```text
                ┌→ Ping #1
                ├→ Ping #2
开始检测 ────────┼→ Ping #3
                ├→ Ping #4
                └→ TCP 2404 一次连接检测
```

Ping 与 TCP 可以异步并行执行，TCP 不需要等待全部 Ping 完成。

整个检测在：

- 4 次 Ping 完成；
- TCP 检测完成；

后自动结束。

### 5.2 连续 Ping + TCP

```text
连续 Ping = true
TCP = true
```

逻辑：

```text
开始
 ├─ TCP 端口检测一次
 └─ Ping 持续运行
       ↓
     用户停止
```

TCP 不重复执行。

### 5.3 Ping 失败但 TCP 成功

允许出现：

```text
Ping    失败 / 请求超时
TCP     成功 / 12 ms
```

UI 不得将目标整体标记为“离线”。

### 5.4 TCP 连接成功定义

只要 TCP 三次握手成功并建立 Socket，即认为端口检测成功。

本工具不继续判断该端口上运行的协议是否真的是 IEC104、MMS、Modbus 等。

例如：

```text
192.168.1.10:2404 TCP 可连接
```

只能说明：

> 2404 端口有 TCP 服务响应。

不能说明：

> IEC104 协议通信一定正常。

---

## 6. 检测结果区域

结果区域采用结构化表格，快速呈现本次会话以及当前页面生命周期内的检测记录。

### 6.1 列定义

```text
类型 | 目标地址 | 端口 | 状态 | 响应时间 | 失败原因 | 时间
```

字段：

#### 类型

```text
Ping
TCP
```

#### 目标地址

显示用户输入的目标；如果域名已解析，可在 Tooltip 中显示解析后的 IP。

#### 端口

Ping 显示：

```text
-
```

TCP 显示具体端口。

#### 状态

状态枚举：

```text
Running
Success
Failed
Cancelled
```

显示建议：

```text
● 成功
● 失败
● 检测中
○ 已取消
```

#### 响应时间

成功时：

```text
2 ms
12 ms
```

失败时：

```text
-
```

#### 失败原因

典型值：

```text
请求超时
连接超时
连接被拒绝
目标不可达
域名解析失败
无可用路由
源地址绑定失败
网络错误
已取消
```

成功时显示 `-`。

#### 时间

格式：

```text
yyyy-MM-dd HH:mm:ss
```

### 6.2 结果表行为

- 新记录实时追加；
- 默认滚动到最新结果；
- 连续 Ping 时不能无限占用内存；
- 建议默认最多保留 1000 条结构化结果；
- 超过上限时删除最旧记录；
- 点击“清空结果”只清空结果模型，不影响正在运行的检测；
- 正在运行的检测后续产生的新记录仍继续显示。

### 6.3 结果和日志不视为重复

两者职责不同：

结果表：

> 用于快速查看成功 / 失败 / 延时 / 端口。

日志：

> 用于查看任务启动、源网卡、DNS、错误细节、每一步执行过程。

---

## 7. 详细检测日志

### 7.1 日志内容

示例：

```text
[2026-09-06 12:00:01] [INFO] 开始检测 192.168.1.102
[2026-09-06 12:00:01] [INFO] 本地网卡：自动选择（默认路由）
[2026-09-06 12:00:01] [Ping] Reply 192.168.1.102: bytes=32 time=2ms TTL=64
[2026-09-06 12:00:02] [TCP] Connecting 192.168.1.102:2404
[2026-09-06 12:00:02] [TCP] Connected, time=12ms
```

失败：

```text
[2026-09-06 12:01:03] [Ping] FAILED: request timeout
[2026-09-06 12:01:05] [TCP] FAILED: connection timeout
```

### 7.2 日志颜色

建议：

```text
普通信息：默认浅色文字
成功：绿色
警告：黄色 / 橙色
失败：红色
时间：灰色
```

不要依赖颜色作为唯一状态表达，文字必须同时存在。

### 7.3 日志操作

顶部操作：

- 清空；
- 保存；
- 自动滚动。

“保存”默认导出 UTF-8 `.log` 或 `.txt`。

建议文件名：

```text
network-diagnostics_20260906_120001.log
```

### 7.4 日志容量

内存中限制最大行数，例如：

```text
5000 行
```

超过后删除最旧日志，避免连续 Ping 数小时后内存不断增长。

---

## 8. 常用协议端口区域

### 8.1 默认预设

V1 内置：

| 协议名称 | 默认端口 | 说明 |
|---|---:|---|
| IEC 104 | 2404 | 电力远动通信常用 TCP 端口 |
| IEC 61850 MMS | 102 | MMS over TCP 常用端口 |
| Modbus TCP | 502 | 工业自动化通信 |
| HTTP | 80 | Web 服务 |
| HTTPS | 443 | HTTPS Web 服务 |
| SSH | 22 | SSH 远程登录 |

### 8.2 使用按钮

点击：

```text
IEC 104 → 使用
```

效果：

```text
目标端口 = 2404
```

仅填值，不启动任务。

### 8.3 自定义预设

建议数据结构预留：

```text
name
port
description
userDefined
```

V1 可以只实现运行期新增；V1.1 再使用 QSettings / 配置文件持久化。

---

## 9. 状态机

页面至少具有以下状态：

```text
Idle
Running
Stopping
```

### Idle

```text
设置控件：可编辑
开始：可用
停止：禁用
```

### Running

```text
设置控件：禁用
开始：禁用
停止：可用
结果 / 日志：实时更新
```

### Stopping

```text
开始：禁用
停止：禁用或显示“停止中…”
等待后台任务退出
```

后台任务全部退出后回到 Idle。

---

## 10. 推荐代码架构

必须遵守 PowerCommTools 当前分层原则：

```text
QML UI
  ↓
Application / Controller
  ↓
PowerCommCore / Network Service
```

禁止：

```text
QML
 ├─ 直接创建 Socket
 ├─ 直接执行 ping 命令
 ├─ JS 解析网络结果
 └─ JS 保存业务状态
```

### 10.1 推荐目录

```text
src/
├── application/
│   └── network/
│       ├── NetworkDiagnosticsController.h
│       ├── NetworkDiagnosticsController.cpp
│       ├── DetectionResultModel.h
│       ├── DetectionResultModel.cpp
│       ├── NetworkInterfaceModel.h
│       └── NetworkInterfaceModel.cpp
│
├── infrastructure/                # 仅当 PowerCommCore 尚未提供对应能力
│   └── network/
│       ├── PingAdapter.*
│       └── TcpProbeAdapter.*
│
└── qml/
    ├── pages/network/
    │   └── NetworkDiagnosticsPage.qml
    ├── components/network/
    │   ├── DetectionSettingsCard.qml
    │   ├── DetectionResultCard.qml
    │   ├── DetectionLogCard.qml
    │   └── ProtocolPortPresetCard.qml
    └── components/common/
        └── ...
```

如果 PowerCommCore 已有 Ping / TCP Probe / 网卡枚举能力，`infrastructure/network` 不得重复实现，直接由 Controller 适配 PowerCommCore。

---

## 11. Controller 对 QML 的接口建议

以下为接口方向，不要求类名一字不差，但职责必须一致。

```cpp
class NetworkDiagnosticsController : public QObject
{
    Q_OBJECT

    Q_PROPERTY(QString target READ target WRITE setTarget NOTIFY targetChanged)
    Q_PROPERTY(QString selectedLocalAddress READ selectedLocalAddress
               WRITE setSelectedLocalAddress NOTIFY selectedLocalAddressChanged)

    Q_PROPERTY(int pingCount READ pingCount WRITE setPingCount NOTIFY pingCountChanged)
    Q_PROPERTY(int timeoutMs READ timeoutMs WRITE setTimeoutMs NOTIFY timeoutMsChanged)
    Q_PROPERTY(bool continuousPing READ continuousPing
               WRITE setContinuousPing NOTIFY continuousPingChanged)

    Q_PROPERTY(bool tcpEnabled READ tcpEnabled WRITE setTcpEnabled NOTIFY tcpEnabledChanged)
    Q_PROPERTY(int tcpPort READ tcpPort WRITE setTcpPort NOTIFY tcpPortChanged)

    Q_PROPERTY(bool running READ running NOTIFY runningChanged)

    Q_PROPERTY(QAbstractItemModel* resultModel READ resultModel CONSTANT)
    Q_PROPERTY(QAbstractItemModel* networkInterfaceModel READ networkInterfaceModel CONSTANT)
    Q_PROPERTY(QAbstractItemModel* protocolPresetModel READ protocolPresetModel CONSTANT)

public:
    Q_INVOKABLE void start();
    Q_INVOKABLE void stop();

    Q_INVOKABLE void refreshNetworkInterfaces();
    Q_INVOKABLE void clearResults();
    Q_INVOKABLE void clearLogs();
    Q_INVOKABLE void saveLogs(const QUrl& fileUrl);

    Q_INVOKABLE void useProtocolPort(int port);
};
```

Controller 负责：

- 参数校验；
- 状态机；
- 调用 PowerCommCore；
- 将异步结果转换为 UI Model；
- 取消任务；
- 日志；
- 防止重复启动；
- 生命周期管理。

Controller 不负责绘制 UI。

---

## 12. 结果模型建议

推荐基于 `QAbstractListModel`。

Role 示例：

```cpp
enum Roles {
    TypeRole = Qt::UserRole + 1,
    TargetRole,
    PortRole,
    StatusRole,
    LatencyRole,
    FailureReasonRole,
    TimestampRole,
    SessionIdRole
};
```

状态不要直接使用 UI 文案作为业务值。

例如业务枚举：

```cpp
enum class ProbeStatus {
    Running,
    Success,
    Failed,
    Cancelled
};
```

QML 再根据状态映射：

```text
Success → 成功 + 绿色状态点
Failed  → 失败 + 红色状态点
```

---

## 13. Ping / TCP 服务约束

### 13.1 优先复用 PowerCommCore

实现 AI 在写代码前必须先检查 PowerCommCore 是否已有：

- Ping；
- TCP connect probe；
- 本机网卡枚举；
- 路由 / 源地址选择；
- 异步取消能力。

已有能力必须复用，不允许在 PowerCommTools 再造一套协议 / 网络核心实现。

### 13.2 如果 PowerCommCore 暂无 Ping

平台相关实现必须封装到单独 Adapter 中，例如：

```text
IPingService
  ├─ WindowsPingAdapter
  └─ LinuxPingAdapter
```

禁止把：

```text
QProcess + ping 参数 + 输出解析
```

直接写进 QML 或 NetworkDiagnosticsController。

如果使用系统 ping 命令，需要考虑 Windows / Linux 参数差异和操作系统语言差异。

### 13.3 TCP 检测

若 Core 暂无能力，可使用 Qt 异步 Socket 实现，但仍放在 Service / Adapter 层。

要求：

- 非阻塞；
- 可超时；
- 可取消；
- 可指定源地址；
- 成功后立即断开，不保持长期连接。

---

## 14. 本地网卡 / 多网卡处理

此功能是本工具的重要现场价值点，不能只做一个装饰性下拉框。

### 自动模式

```text
selectedLocalAddress = empty
```

交给系统路由决定出口。

### 指定模式

用户选择：

```text
172.18.87.10
```

则：

- TCP 建连前绑定该本地地址；
- Ping 使用底层服务提供的 source interface/source IP 能力；
- 绑定失败必须在日志和结果中明确显示。

典型错误：

```text
源地址 172.18.87.10 已不存在
网卡已断开
IPv4 / IPv6 地址族不匹配
```

---

## 15. 错误处理

禁止只弹统一的“检测失败”。

尽可能映射为现场可理解的原因。

### Ping

```text
RequestTimeout      → 请求超时
HostUnreachable     → 目标不可达
NetworkUnreachable  → 网络不可达
DnsFailed           → 域名解析失败
BindFailed          → 源地址绑定失败
Cancelled           → 已取消
Unknown             → 网络错误
```

### TCP

```text
ConnectionRefused   → 连接被拒绝（目标可达，但端口可能未监听）
ConnectionTimeout   → 连接超时
HostNotFound        → 域名解析失败
NetworkUnreachable  → 网络不可达
BindFailed          → 源地址绑定失败
Cancelled           → 已取消
Unknown             → 网络错误
```

---

## 16. QML 交互细节

### 键盘

在目标地址 / 端口输入完成后按 Enter：

```text
Idle → 开始检测
```

Running 状态下 Enter 不重复启动。

### Tooltip

以下位置建议提供 Tooltip：

- 本地网卡；
- IEC 61850 MMS；
- 失败原因过长的单元格；
- 被截断的目标地址。

### 表格

- 表头固定；
- 行高统一；
- 状态列宽固定；
- 时间列右侧；
- 失败原因允许省略号 + Tooltip；
- 不要因某条长错误信息把整张表撑宽。

---

## 17. 持久化建议

使用 `QSettings` 保存非敏感偏好：

```text
lastTarget
lastTcpPort
pingCount
timeoutMs
continuousPing
tcpEnabled
autoScroll
lastSelectedLocalAddress（存在时恢复，不存在则回退自动）
```

不要自动保存检测日志内容。

自定义协议端口可在 V1.1 持久化。

---

## 18. 性能和线程要求

必须满足：

- 网络检测期间 QML 动画、拖动窗口、表格滚动不卡死；
- 不允许在 UI 线程做阻塞式 socket wait；
- 不允许 `QThread::sleep()` 阻塞主线程；
- 连续 Ping 运行 8 小时后，结果和日志内存不能无限增长；
- Stop 后后台任务不得继续向已经销毁的 QML 对象回调；
- 页面切换 / 程序退出时必须安全取消任务。

---

## 19. V1 不做的功能

为了避免网络工具第一版失控，以下功能不放入本页面 V1：

- IP 段批量扫描；
- 多端口批量扫描；
- traceroute；
- ARP 扫描；
- 抓包；
- 协议握手检测；
- IEC104 STARTDT / 总召；
- IEC61850 Association；
- TCP 长连接监控；
- 网络吞吐测试。

这些应属于其他独立工具或后续版本。

---

## 20. 验收标准

### 基础功能

- [ ] 输入 IPv4 可执行 Ping；
- [ ] Ping 次数按配置执行；
- [ ] 连续 Ping 可正常开始和停止；
- [ ] 连续 Ping 开启时 Ping 次数控件禁用；
- [ ] TCP 检测可单独关闭；
- [ ] TCP 2404 / 102 / 502 等端口可正常检测；
- [ ] TCP 不依赖 Ping 成功；
- [ ] 端口连接被拒绝与连接超时能够区分；
- [ ] 用户可明确选择本地源 IP；
- [ ] 自动模式由系统默认路由选择出口；
- [ ] 常用协议端口“使用”只填充端口；
- [ ] 结果表实时显示；
- [ ] 日志实时显示；
- [ ] 日志可清空、保存；
- [ ] 结果可清空；
- [ ] 自动滚动可开关。

### 稳定性

- [ ] 连续快速点击开始不会产生重复任务；
- [ ] 检测过程中点击停止不会崩溃；
- [ ] 检测过程中切换页面不会崩溃；
- [ ] 无网络时不会卡 UI；
- [ ] DNS 失败不会卡 UI；
- [ ] TCP 超时不会卡 UI；
- [ ] 连续 Ping 长时间运行内存稳定；
- [ ] 程序退出时后台任务能安全结束。

### UI

- [ ] 与原型整体布局一致；
- [ ] 使用统一 Theme；
- [ ] 禁用态清晰；
- [ ] 成功 / 失败除颜色外还有文字；
- [ ] 1100×680 及以上无严重布局错位；
- [ ] 高 DPI 下文字和控件正常。

---

## 21. AI 实现时的强制约束

将本文交给 AI Coding 时，额外强调以下要求：

```text
1. 使用 Qt 6 + QML。
2. UI 只负责展示和用户交互，不在 QML 中实现网络业务逻辑。
3. 网络业务统一由 NetworkDiagnosticsController 调用 PowerCommCore。
4. 开始编码前先检查 PowerCommCore 是否已有 Ping、TCP Probe、网卡枚举能力，已有能力必须复用。
5. 如果 Core 缺少平台相关能力，新代码放 Service/Adapter，不得塞进 Controller。
6. 所有网络操作异步执行，禁止阻塞 UI 线程。
7. 必须支持任务取消和页面销毁时安全退出。
8. 结果使用 QAbstractListModel 暴露给 QML，不要在 QML 中维护业务数组。
9. 页面颜色、字号、圆角统一使用 Theme。
10. 首先完成可运行的功能骨架，再进行视觉精修，不要为了还原图片把业务逻辑写进 QML。
```

---

## 22. 推荐实现顺序

```text
阶段 1
NetworkDiagnosticsController
+ ResultModel
+ NetworkInterfaceModel
        ↓
阶段 2
接入 PowerCommCore Ping / TCP Probe
        ↓
阶段 3
完成开始 / 停止 / 超时 / 取消状态机
        ↓
阶段 4
完成 QML 四区页面骨架
        ↓
阶段 5
绑定结果表和日志
        ↓
阶段 6
常用协议端口
        ↓
阶段 7
QSettings、保存日志、异常处理
        ↓
阶段 8
视觉精修、高 DPI、长时间稳定性测试
```

不要先花大量时间逐像素还原原型，再补业务代码。

---

## 23. 最终页面业务定位

本页面最终应让现场人员在 10～20 秒内回答三个问题：

```text
1. 目标能不能 Ping 通？
2. 指定 TCP 端口能不能连上？
3. 当前检测到底从哪张网卡 / 哪个本地 IP 发出去？
```

只要这三个问题足够清晰，这个页面就达到了设计目标。
