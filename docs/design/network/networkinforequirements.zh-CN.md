# PowerCommTools「网卡 / IP / 路由」需求设计文档

[English](networkinforequirements.md) · **简体中文**

> 文档类型：功能需求 + UI 交互 + 技术实现约束\
> 适用项目：PowerCommTools\
> 技术栈：Qt 6 + QML + C++ Controller + PowerCommCore\
> 页面所属模块：辅助工具 / 网络排障工具\
> 页面名称：网卡 / IP / 路由\
> 文档版本：v1.0
> UI 参考：[网卡、IP 与路由页面原型](networkinfoprototype.png)

---

# 1. 功能目标

“网卡 / IP / 路由”页面用于帮助现场工程人员快速查看当前计算机的网络配置，并判断访问目标设备时实际会从哪张网卡、哪个源 IP、哪条路由发出。

该页面不只是展示系统网卡信息，而应承担基础网络诊断职责，解决以下常见现场问题：

- 当前电脑有哪些物理网卡、虚拟网卡和无线网卡。
- 哪些网卡已启用、已连接、已断开或被禁用。
- 每张网卡当前 IPv4、子网掩码、网关、DNS、MAC、速率等信息。
- 当前系统默认出口是哪张网卡。
- 当前系统有哪些路由项。
- 某个目标 IP 最终会匹配哪条路由。
- 访问指定目标时应该使用哪个本地源 IP。
- 是否存在多个默认路由、异常路由或潜在冲突。
- 选定某张网卡后，可直接带入 Ping / TCP 端口检测页面进行指定源地址测试。

目标用户主要为：

- 变电站现场调试人员
- 自动化 / 通信工程师
- IEC 104 / IEC 61850 调试人员
- 系统集成工程师
- 软件测试与维护人员

---

# 2. 页面定位

网络排障模块顶部包含四个一级功能页：

```text
Ping
TCP端口检测
网卡 / IP / 路由
ARP
```

当前页面负责“网络配置查看 + 路由诊断”，不重复实现 Ping 和 TCP 检测逻辑。

页面之间通过参数传递串联：

```text
网卡 / IP / 路由
      ↓
选择某张网卡
      ↓
使用此网卡测试
      ├─ Ping 测试
      └─ TCP 检测
```

例如用户选择：

```text
网卡：以太网 (Ethernet)
源 IP：192.168.1.102
```

点击“Ping 测试”后跳转到 Ping 页面，并自动带入：

```text
sourceInterface = Ethernet
sourceIp        = 192.168.1.102
```

TCP 检测同理。

---

# 3. 页面整体布局

推荐采用 PC 工程工具高信息密度布局：

```text
┌──────────────────────────────────────────────────────────────┐
│ Ping │ TCP端口检测 │ 【网卡/IP/路由】 │ ARP                │
├────────────────────────────────────┬─────────────────────────┤
│ 网卡列表                           │ 网卡详情                │
│                                    │                         │
├─────────────────────────────┬──────┴─────────────────────────┤
│ 路由表                      │ 网络概览 / 路由查询           │
│                             │                                │
├─────────────────────────────┴────────────────────────────────┤
│ 网络事件日志                                                 │
└──────────────────────────────────────────────────────────────┘
```

布局原则：

- 左侧承担列表和表格类信息。
- 右侧承担当前选中对象详情及诊断结果。
- 下方日志横跨全宽。
- 页面默认适配 1920×1080，最小建议宽度 1366。
- 窗口缩小时优先保证网卡列表、详情、路由查询可用。

---

# 4. 网卡列表

## 4.1 功能

显示当前系统发现的全部网络接口，包括：

- 有线以太网
- WLAN / Wi-Fi
- USB 网卡
- 虚拟网卡
- VPN 网卡
- VMware / Hyper-V 网卡
- 蓝牙网络连接
- 其他系统网络接口

## 4.2 表格字段

| 字段 | 说明 |
|---|---|
| 序号 | 当前显示顺序 |
| 网卡名称 | 系统显示名称 |
| 状态 | 已连接 / 已启用 / 已断开 / 已禁用 |
| IPv4 地址 | 当前主要 IPv4 地址 |
| 子网掩码 | IPv4 子网掩码 |
| 网关 | 默认网关，若无则显示“-” |
| MAC 地址 | 网卡物理地址 |
| DNS | 首选 DNS，多个可显示第一个 |
| 速率 | 10 Mbps / 100 Mbps / 1.0 Gbps 等 |

## 4.3 状态展示

建议：

```text
绿色圆点  已连接 / 已启用
橙色圆点  已启用但未连接
灰色圆点  已禁用
红色圆点  异常
```

注意：“已启用”和“已连接”在底层模型中必须区分，UI 可根据平台能力展示更准确状态。

## 4.4 默认选中规则

页面首次加载时按以下优先级选择默认网卡：

1. 当前默认路由对应的网卡
2. 已连接的物理有线网卡
3. 已连接 WLAN
4. 其他已启用网卡
5. 第一张网卡

## 4.5 操作

顶部操作按钮：

```text
[刷新] [导出]
```

刷新：重新读取网卡和路由信息。

导出：导出当前网络信息，建议首版支持 TXT / JSON，后续可增加 CSV。

---

# 5. 网卡详情

## 5.1 功能

显示当前网卡列表中选中网卡的详细信息。

## 5.2 字段

| 字段 | 说明 |
|---|---|
| 网卡名称 | 系统接口显示名称 |
| 状态 | 当前启用和链路状态 |
| IPv4 地址 | 当前主要 IPv4 |
| 子网掩码 | IPv4 Mask |
| 默认网关 | 网关地址 |
| MAC 地址 | 物理地址 |
| 首选 DNS | Primary DNS |
| 备用 DNS | Secondary DNS |
| 连接速度 | 当前链路速率 |
| 接口索引 | 系统 Interface Index |
| DHCP | 已启用 / 已关闭 |
| 描述 | 网卡驱动 / 硬件描述 |

可选扩展字段：

- MTU
- IPv6 地址
- DHCP Server
- Lease 时间
- 接口 Metric

IPv6 建议默认折叠，不占用主界面空间。

## 5.3 使用此网卡测试

详情面板底部提供：

```text
[ 使用此网卡测试 ▼ ]
```

展开：

```text
Ping 测试
TCP 检测
```

行为：

### Ping 测试

跳转到 Ping 页面，并传入：

```text
interfaceId
interfaceName
sourceIp
```

### TCP 检测

跳转到 TCP 检测页面，并传入相同源网卡信息。

如果当前网卡：

- 已禁用
- 无 IPv4 地址
- 链路断开

则按钮应禁用或弹出明确提示。

---

# 6. 路由表

## 6.1 功能

显示当前操作系统 IPv4 路由表，并支持筛选、搜索、刷新和导出。

## 6.2 表格字段

| 字段 | 说明 |
|---|---|
| 目标网络 | Destination |
| 子网掩码 | Netmask / Prefix |
| 网关 | Gateway |
| 接口 | 对应本地接口地址或接口名称 |
| 跃点数 | Metric |
| 类型 | 默认路由 / 直连 / 静态 / 系统 |

内部数据模型建议统一使用 CIDR：

```text
192.168.1.0/24
```

UI 可根据设计展示为“目标网络 + 子网掩码”。

## 6.3 工具栏

```text
网卡筛选 [全部网卡 ▼]
搜索 [搜索目标网络，如 192.168.1.0]
[刷新]
[导出]
```

## 6.4 网卡筛选

筛选值：

- 全部网卡
- Ethernet
- WLAN
- 各虚拟 / VPN 网卡

切换后仅显示对应接口的路由项。

## 6.5 搜索

支持：

```text
192.168.1.0
192.168
0.0.0.0
```

首版采用文本包含匹配即可。

---

# 7. 网络概览

## 7.1 设计目标

该区域禁止重复网卡列表内容，应提供“当前网络实际工作状态”的摘要。

## 7.2 显示内容

```text
默认出口     以太网 (Ethernet)
当前源 IP    192.168.1.102
默认网关     192.168.1.1
默认路由     0.0.0.0/0 → 192.168.1.1
活动网卡     3
网络状态     检测正常
```

## 7.3 基础诊断

首版建议实现以下检查：

### 多默认路由检测

若存在多条：

```text
0.0.0.0/0
```

则提示：

```text
⚠ 检测到多个默认路由，访问目标设备时可能走错网卡。
```

### 默认网关异常

默认路由存在，但网关为空或接口不可用：

```text
⚠ 默认路由对应接口当前不可用。
```

### 无默认路由

```text
⚠ 当前系统未配置默认路由。
```

### 正常状态

```text
✓ 未检测到明显路由冲突，网络配置正常。
```

注意：此区域只做“基础提示”，不能宣称系统绝对无网络问题。

---

# 8. 目标 IP 路由查询

## 8.1 功能目标

用户输入一个目标设备 IP，工具判断：

- 会匹配哪条路由
- 从哪张网卡发出
- 使用哪个本地源 IP
- 下一跳网关是什么

这属于本页面核心诊断功能。

## 8.2 输入

```text
目标 IP
[ 192.168.1.200 ] [查询]
```

仅支持 IPv4 时应进行格式校验。

## 8.3 路由匹配规则

按操作系统正常路由规则进行，核心逻辑遵循：

1. 最长前缀匹配
2. 同前缀时比较 Metric
3. 确定出口接口
4. 确定对应本地源地址

禁止仅通过“是否同网段”做简单判断。

## 8.4 正常结果

示例：

```text
192.168.1.200
    ↓
192.168.1.0/24
    ↓
以太网 (Ethernet)
    ↓
源 IP：192.168.1.102
```

UI 简化显示：

```text
192.168.1.200 → 192.168.1.0/24 → 以太网 (192.168.1.102)
```

详情可补充：

```text
目标地址：192.168.1.200
匹配路由：192.168.1.0/24
下一跳：直连
出口网卡：以太网 (Ethernet)
源 IP：192.168.1.102
Metric：281
```

## 8.5 默认路由场景

例如：

```text
目标：8.8.8.8
匹配：0.0.0.0/0
网关：192.168.1.1
出口：Ethernet
源 IP：192.168.1.102
```

## 8.6 查询失败

可能结果：

```text
未找到可用路由
出口接口不可用
目标 IP 格式错误
当前无可用 IPv4 地址
```

不得静默失败。

---

# 9. 网络事件日志

## 9.1 定位

用于记录页面运行期间发生的重要网络状态变化。

此功能建议列为 P2，可在第一阶段先完成 UI 和日志模型，再逐步补充平台级实时监听。

## 9.2 字段

| 字段 | 说明 |
|---|---|
| 时间 | 事件发生时间 |
| 类型 | 信息 / 警告 / 错误 |
| 网卡 | 涉及的接口 |
| 事件描述 | 具体变化 |

示例：

```text
网卡已启用，获取 IPv4 地址 192.168.1.102
网络连接已断开
链路状态变更：已连接（1.0 Gbps）
默认路由发生变化
IPv4 地址由 192.168.1.100 变更为 192.168.1.102
```

## 9.3 操作

```text
[清空日志]
[x] 自动滚动
```

建议最大保留 1000～5000 条，超过后丢弃最早记录，避免长期运行无限增长。

---

# 10. 页面刷新逻辑

## 10.1 页面首次进入

执行：

```text
加载网卡
  ↓
加载路由表
  ↓
识别默认路由
  ↓
识别默认出口网卡
  ↓
更新网络概览
  ↓
自动选中默认出口网卡
```

## 10.2 手动刷新

点击刷新时：

- 重新读取网卡
- 重新读取 IP
- 重新读取路由
- 重新计算默认出口
- 更新诊断状态

尽量保留原选中网卡；若该网卡已消失，则重新按默认选择规则选择。

## 10.3 自动刷新

首版不建议每秒轮询。

推荐：

```text
页面进入时刷新
用户点击刷新
系统网络变化事件触发刷新
```

如平台事件监听暂未实现，可使用较低频率定时刷新作为临时方案，例如 5～10 秒，但需避免 UI 抖动。

---

# 11. 数据模型建议

## 11.1 NetworkAdapterInfo

```cpp
struct NetworkAdapterInfo
{
    QString id;
    QString name;
    QString description;

    bool enabled;
    bool connected;

    QString ipv4Address;
    QString subnetMask;
    QString gateway;

    QString macAddress;
    QStringList dnsServers;

    qint64 linkSpeed;
    int interfaceIndex;

    bool dhcpEnabled;
    int metric;
};
```

后续 IPv6 不建议硬塞进字符串字段，可单独扩展地址列表模型。

## 11.2 RouteInfo

```cpp
struct RouteInfo
{
    QString destination;
    int prefixLength;

    QString gateway;
    QString interfaceId;
    QString interfaceName;
    QString sourceAddress;

    int metric;
    RouteType type;
};
```

## 11.3 RouteQueryResult

```cpp
struct RouteQueryResult
{
    bool success;
    QString errorMessage;

    QString targetIp;
    QString matchedNetwork;
    QString gateway;

    QString interfaceId;
    QString interfaceName;
    QString sourceIp;

    int metric;
};
```

## 11.4 NetworkEvent

```cpp
struct NetworkEvent
{
    QDateTime time;
    NetworkEventLevel level;
    QString interfaceName;
    QString message;
};
```

---

# 12. Controller 设计建议

QML 不直接调用平台网络 API。

推荐：

```text
QML
 ↓
NetworkInfoController
 ↓
NetworkService / PlatformNetworkProvider
 ↓
Windows / Linux / Android 实现
```

建议接口：

```cpp
class NetworkInfoController : public QObject
{
    Q_OBJECT

    Q_PROPERTY(bool refreshing READ refreshing NOTIFY refreshingChanged)
    Q_PROPERTY(QString selectedAdapterId READ selectedAdapterId WRITE setSelectedAdapterId NOTIFY selectedAdapterIdChanged)

public:
    Q_INVOKABLE void refresh();
    Q_INVOKABLE void selectAdapter(const QString &adapterId);
    Q_INVOKABLE void queryRoute(const QString &targetIp);
    Q_INVOKABLE void exportNetworkInfo(const QUrl &fileUrl);

signals:
    void refreshFinished();
    void errorOccurred(const QString &message);

    void openPingRequested(const QString &interfaceId,
                           const QString &sourceIp);

    void openTcpTestRequested(const QString &interfaceId,
                              const QString &sourceIp);
};
```

列表数据建议使用：

```text
QAbstractListModel
```

而不是把 `QVariantList` 当作长期主模型。

建议模型：

```text
NetworkAdapterModel
RouteTableModel
NetworkEventModel
```

---

# 13. PowerCommCore 边界

如果 PowerCommCore 已经具备通用网络能力，可把可复用部分放入 Core。

建议边界：

```text
PowerCommCore
└─ network
   ├─ NetworkInterfaceProvider
   ├─ RouteProvider
   ├─ RouteResolver
   └─ NetworkTypes

PowerCommTools
└─ application
   └─ NetworkInfoController
```

其中：

- Core 不依赖 QML 页面。
- Core 不处理按钮、选中状态、页面跳转。
- Controller 负责把 Core 数据转换为 UI 状态。
- QML 只负责展示和用户交互。

---

# 14. 与 Ping / TCP 页面参数联动

建议统一定义网络源接口上下文：

```cpp
struct NetworkSourceContext
{
    QString interfaceId;
    QString interfaceName;
    QString sourceIp;
};
```

页面跳转：

```text
NetworkPage
    ↓
NetworkSourceContext
    ↓
PingPage / TcpPortPage
```

Ping / TCP 页面仍允许用户自行切换源网卡，不能锁死。

---

# 15. QML 组件拆分建议

```text
NetworkInfoPage.qml
│
├─ NetworkAdapterCard.qml
│  └─ AdapterTable.qml
│
├─ NetworkAdapterDetailCard.qml
│
├─ RouteTableCard.qml
│
├─ NetworkOverviewCard.qml
│  └─ RouteQueryPanel.qml
│
└─ NetworkEventLogCard.qml
```

复用项目公共组件：

```text
AppCard
AppButton
AppIconButton
AppTextField
AppComboBox
AppTable
StatusBadge
SectionHeader
EmptyState
```

禁止在一个 QML 文件内堆积全部实现逻辑。

---

# 16. UI 视觉规范

整体风格：现代、简洁、工程化，高信息密度。

建议：

```text
主色：蓝色
正常：绿色
警告：橙色
错误：红色
禁用：灰色
背景：极浅灰 / 浅蓝灰
卡片：白色
```

视觉原则：

- 不使用大面积渐变和高饱和背景。
- 蓝色主要用于选中态和主要操作按钮。
- 状态颜色只承担状态表达。
- 表格行高紧凑但需保证可点击。
- 卡片圆角统一。
- 表格、输入框、按钮边框风格统一。
- 页面内最多保留一个主要强调按钮。

---

# 17. 空状态和异常状态

必须明确处理以下情况：

## 无网卡

```text
未检测到网络接口
```

## 网卡无 IPv4

详情中：

```text
IPv4 地址：-
```

同时“使用此网卡测试”禁用。

## 无路由

```text
当前未读取到 IPv4 路由信息
```

## 系统权限不足

若平台读取某些网络信息需要权限：

```text
部分网络信息读取失败，请检查运行权限。
```

页面必须允许部分信息加载成功，禁止因单个字段读取失败导致整个页面不可用。

---

# 18. 平台实现要求

项目长期考虑：

```text
Windows
Linux
Android
```

但首版 PC 可优先：

```text
P0：Windows
P1：Linux
P2：Android
```

上层 Controller 和 QML 不应依赖具体平台命令输出格式。

禁止在 QML 中直接执行：

```text
ipconfig
route print
ip route
ifconfig
```

平台命令如果需要使用，只允许封装在 Provider 内部，并转换为统一数据结构。

若 Qt 自带 API 能完成的部分优先使用 Qt API；路由等 Qt 不直接完整覆盖的能力由平台实现层补充。

---

# 19. 功能优先级

## P0：首版必须实现

- 网卡列表
- 网卡详情
- IPv4 / Mask / Gateway / MAC / DNS
- 接口状态
- 路由表
- 默认路由识别
- 默认出口网卡识别
- 目标 IP 路由查询
- 网卡筛选
- 路由搜索
- 手动刷新
- 复制关键字段
- 跳转 Ping 并携带源网卡
- 跳转 TCP 检测并携带源网卡
- 基本空状态和错误处理

## P1：推荐实现

- 导出网络信息
- 多默认路由警告
- 路由异常提示
- 链路速度
- DHCP 状态
- 接口索引
- 实时监听网卡变化

## P2：后续实现

- 网络事件日志完整监听
- IPv6
- 路由变化历史
- 网络配置快照对比
- 高级路由诊断
- Android 平台适配

---

# 20. 验收标准

满足以下条件可认为首版功能通过验收。

### 网卡列表

- 能正确展示系统主要网络接口。
- 启用 / 禁用 / 连接状态不明显错误。
- IPv4、Mask、Gateway、MAC 信息和系统实际配置一致。

### 网卡详情

- 点击列表任意网卡，右侧立即切换对应详情。
- 网卡无某项信息时显示“-”，不报错。

### 默认路由

- 系统存在正常默认路由时，能识别正确出口网卡和网关。

### 路由查询

输入：

```text
192.168.1.200
```

如果存在：

```text
192.168.1.0/24 via Ethernet
```

则查询结果必须匹配此路由，而不是错误匹配默认路由。

输入公网地址时，应正确匹配默认路由。

### 页面联动

点击：

```text
使用此网卡测试 → Ping 测试
```

Ping 页面能够收到正确 `interfaceId` 和 `sourceIp`。

### 稳定性

- 连续刷新 100 次不崩溃。
- 插拔网线或启停网卡后可以重新读取状态。
- 某张网卡信息读取异常时不会导致整个页面失效。

---

# 21. AI 实现约束

AI 编码时必须遵守：

1. QML 不直接访问系统网络 API。
2. QML 不直接执行系统命令。
3. 平台网络读取必须封装在 C++ Service / Provider。
4. 页面业务状态由 Controller 管理。
5. 网卡表、路由表、事件日志采用独立 Model。
6. Ping / TCP 不在本页面重复实现，仅通过参数跳转调用现有功能。
7. 路由查询必须使用最长前缀匹配，不允许简单判断“目标是否和本机同网段”。
8. UI 不保存平台原始命令文本，只展示结构化数据。
9. 所有后台读取操作不得长时间阻塞 GUI 主线程。
10. 实现时优先保证功能正确，再进行动画、阴影等视觉精修。

---

# 22. 推荐目录结构

```text
PowerCommTools/
├─ qml/
│  ├─ pages/
│  │  └─ network/
│  │     ├─ NetworkInfoPage.qml
│  │     ├─ PingPage.qml
│  │     ├─ TcpPortTestPage.qml
│  │     └─ ArpPage.qml
│  │
│  └─ components/
│     ├─ AppCard.qml
│     ├─ StatusBadge.qml
│     └─ ...
│
├─ src/
│  ├─ controllers/
│  │  └─ NetworkInfoController.*
│  │
│  ├─ models/
│  │  ├─ NetworkAdapterModel.*
│  │  ├─ RouteTableModel.*
│  │  └─ NetworkEventModel.*
│  │
│  └─ network/
│     ├─ INetworkProvider.h
│     ├─ WindowsNetworkProvider.*
│     └─ LinuxNetworkProvider.*
│
└─ PowerCommCore/
   └─ network/
      ├─ NetworkTypes.*
      ├─ RouteResolver.*
      └─ ...
```

---

# 23. 最终用户操作流程

典型现场排障流程：

```text
进入“网卡 / IP / 路由”
        ↓
查看当前所有网卡
        ↓
确认调试网卡 IP / Mask / Gateway
        ↓
查看系统默认出口
        ↓
输入目标 IED IP
        ↓
查询实际路由
        ↓
确认出口网卡 + 源 IP
        ↓
使用此网卡测试
        ↓
Ping / TCP 2404 / TCP 102
```

页面最终应让现场人员不用反复切换：

```text
ipconfig
route print
ping
PowerShell
网络适配器设置
```

就能快速判断：

> “我的电脑现在有哪些网卡、目标设备到底从哪张网卡走，以及接下来应该用哪个源 IP 做 Ping 或协议连接测试。”
