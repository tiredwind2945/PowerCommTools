# 日志系统

PowerCommTools 同时保留进程运行日志和结构化通信日志，两者用途不同。

## 进程运行日志

GUI 主进程在创建 QML Engine 前安装 `PowerComm::Logging::LogManager`。它接管 Qt、
PowerCommCore 和 PowerCommTools 的 Qt 分类日志，通过有界后台队列写盘。正常退出时，QML
Engine 和协议 Controller 先析构，日志管理器随后排空已受理记录。

默认日志根目录是 `QStandardPaths::AppLocalDataLocation/logs`：

- Windows：`%LOCALAPPDATA%/PowerComm/PowerCommTools/logs`；
- Linux：通常是 `~/.local/share/PowerComm/PowerCommTools/logs`。

PowerCommTools 当前没有持久工程概念，因此全部进程日志使用该全局目录，不设置平台日志上下文，
也不会在 SCD、点表、COMTRADE 或其他打开文件旁创建 `logs`。协议连接和文件会话是运行期身份，
需要时应作为日志内容或结构化通信日志字段记录，而不是作为持久化目录边界。

普通日志写入 `system/YYYYMMDD.log`。平台默认把单文件限制为 20 MiB，并保留 `.1`、`.2`
两个轮转文件。应用每次启动时还会清理历史文件：

| 目录 | 最长保留 | 目录容量上限 |
| --- | ---: | ---: |
| `system` | 30 天 | 200 MiB |
| `communication` | 7 天 | 500 MiB |
| `performance` | 7 天 | 200 MiB |

清理只识别按平台日期规则命名的 `.log` 及其数字轮转文件；目录中的其他文件和符号链接不会删除。
超过期限的日志先删除，仍超过容量时再从最早日期开始删除。清理发生在日志管理器启动前，避免与
当前进程的后台写入竞争。
异常终止或断电可能丢失尚未写盘的尾部。

IEC61850 管理员辅助进程不单独安装日志管理器。辅助进程错误通过 IPC 返回 GUI 主进程，避免
日志落入管理员账户的应用数据目录。

## 分类和默认过滤

当前路由识别 PowerCommCore 的 `powercomm.import`、`powercomm.validate`、
`powercomm.comm`、`powercomm.sim`、`powercomm.file`，以及产品的 `powercommtools.*`。
`powercomm.comm.packet.104`、`powercomm.comm.packet.103` 和
`powercomm.comm.packet.mms` 已登记为通信报文分类；`powercomm.performance.*` 与
`powercommtools.performance.*` 已登记为性能分类。

所有构建默认关闭高频报文和性能分类，避免无保留期限时持续占用磁盘；Release 还默认关闭
Debug。需要现场诊断时，通过 Qt 原生 `QT_LOGGING_RULES` 显式覆盖。例如 Windows
PowerShell 中只开启 IEC104 报文：

```powershell
$env:QT_LOGGING_RULES="*.debug=false;powercomm.comm.packet.*=false;powercomm.comm.packet.104=true"
```

设置环境变量后重新启动应用。报文写入
`communication/YYYYMMDD_104.log`。当前报文文件来自 Core 的文本日志，不携带产品通信日志
模型中的会话、端点、关联编号和结构化字段，因此不能替代通信日志导出。

## 结构化通信日志

`src/services/communicationlog` 继续保存当前协议 Controller 的事件和原始报文记录，负责：

- 通道、会话、方向、级别和协议字段筛选；
- 事件与报文关联；
- 完整十六进制、ASCII 和解析详情；
- 页面内有界缓存、暂停显示、复制、清空、当前筛选结果导出和现场快照；
- 底栏“命中数 / 缓冲区总数”、异常快速定位（上一个/下一个 warning 或 error 事件）、
  原始报文截断提示和相邻帧单调时间差。

事件和报文的新增计数分别确认：用户向上滚动、展开历史事件或切换到未显示的列表时，
保留该列表的新增提示；跟随到最新记录或主动跳到最新后再确认，尚未刷新的批次不提前确认。
相邻帧时间差以当前筛选结果中的上一条可见报文为准，筛选或缓存裁剪后同步更新。
只有时间来源和单调时基相同的记录才计算间隔；详情显示时间来源，不能把相邻帧间隔当作
请求响应耗时。接入方未提供单调时间时使用 GUI 接收时的观察时间，并明确标注受界面调度影响。

全局搜索同时替换事件和报文的查询，两侧当前生效条件分别显示并可清除；关联导航造成两侧
搜索不同时，输入框明确提示。异常定位在窄面板自动切换到事件页，到达边界与没有异常使用
不同提示。事件详情可复制完整记录，包括端点、关联号、原始详情、时间来源和请求元数据。

### 现场快照与导出范围

普通“导出事件/报文”在打开保存对话框前冻结**当前筛选下已显示的记录**；后续新流量、清空、
筛选变化和选择保存路径所用的时间不改变这份数据。暂停期间尚未刷新的记录不进入普通导出。
写盘失败保留冻结数据，可从“重试上次导出”选择新路径；新流量不会清除保存失败提示。

“现场快照”立即冻结控制器已收到的**全部保留记录和待刷新记录**，同时包含事件与报文，
不受搜索或会话筛选影响，不改变通信、暂停或列表状态。确认框说明捕获时间、记录数、已省略
及已清空数量。保存失败后可以从导出菜单“再次保存现场快照”重试原快照；取消会释放该快照。
快照边界是日志控制器已收到的记录，不包括仍在协议线程或 Qt 回调队列中的数据。

面板仍使用有界缓存：事件默认最多 1000 条、超限裁剪至 900 条，报文默认最多 500 条、
超限裁剪至 450 条；两种记录各有 500 条待刷新队列。暂停显示和停止自动跟随均不能防止
后续采集淘汰旧记录。现场快照不会恢复此前已省略或清空的内容，也不等于连续磁盘录制。

界面导出的 JSON 使用 `schema: powercomm.communication-log`、`version: 2` 对象容器，
包含 `kind`（`events`、`frames` 或 `snapshot`）、`context`、`events` 与 `frames`。
相较旧版顶层记录数组，接收方需读取相应的 `events` / `frames` 数组。`context` 保存冻结
时间、范围、暂停状态、筛选条件、保留/待刷新数量、队列省略/容量裁剪/历史清空计数，以及
本次导出记录的首末序号。关联筛选另外保存实际限定的协议、通道、会话和记录编号集合，
不依赖另一份导出才能解释范围。记录分别保留 UTC 的 `timestampSource`、单调时间的
`monotonicSource` 和 `monotonicClock`；一项缺失时由 GUI 补值，不冒充另一项的采集来源。
64 位序号和计数使用十进制字符串，避免 JSON 消费端精度丢失。TXT 包含同一份范围信息、可读摘要及完整结构化
记录。两种格式都明确说明它们来自有限缓存，不能仅凭文件缺少某条报文断言该报文没有发生。

从报文定位关联事件会清除事件侧的搜索、级别和分类条件，并按报文的协议、通道、会话及
关联号限定结果；缺少身份或关联号时保留原筛选并提示原因。
IEC104 客户端的总召失败保留请求所属会话与端点；服务端记录连接数上限拒绝和 I 帧 T1
确认超时，后者保留会话、超时参数及是否保留连接的信息。尚未建立连接的拒绝记录不生成会话号。

进程日志不直接进入 `CommunicationLogPanel`，高频报文也不会通过平台的普通日志通知刷新 UI。
若后续提供运行日志页面，应单独消费 `LogManager::messageLogged`，不得把纯文本通知转换成伪造
的协议记录。

## 用户诊断入口

设置页提供“打开日志目录”和“导出诊断包”。诊断包是标准 ZIP 文件，内部固定为
`diagnostics.txt` + `logs/system|communication|performance/<按日期命名的日志>`，
即保留上述三个目录的层级；`diagnostics.txt` 附带应用版本、Qt 版本、操作系统和导出时间摘要。
它不包含 QSettings、已打开文档或文件分析结果。由于平台写盘是异步的，导出期间仍在队列中的
最新少量记录可能不会进入本次诊断包。

如果以后引入具有清单、根目录和明确打开/关闭生命周期的可保存诊断工作区，可再由产品显式把
该根目录传给 `setContextDirectory()`；普通文件标签页和临时协议连接仍不能充当工程上下文。

## IEC61850 现场诊断

IEC61850 两端的通信事件写入 `powercomm.comm`；错误包含 Core 错误码与上下文，客户端
包含会话、通道、远端和操作编号。辅助 IP 错误由 GUI 收取 IPC 结果并持久记录。

要保留完整 MMS 帧，在启动前设置：

```bash
QT_LOGGING_RULES='*.debug=false;powercomm.comm.packet.*=false;powercomm.comm.packet.mms=true' ./powercomm61850
```

PowerShell 使用同一规则设置 `$env:QT_LOGGING_RULES`。报文写入
`communication/YYYYMMDD_mms.log`，包含完整 TPKT 十六进制、方向；客户端带远端，
libiec61850 服务端带 IED/AccessPoint。服务端该观察点没有 association 身份，不代表能按
客户端拆分每一帧。页面预览仍有界，截断和遗漏不等于协议丢包；完整现场证据应及时导出。

| 症状 | 定位顺序 |
| --- | --- |
| 无法关联 | 查看 error 事件与 Core errorCode/context；核对本机出口、地址端口、COTP/ACSE 响应与超时 |
| TCP 在但装置不回答 | 查 HEALTH/READ 超时；客户端超时断开后保留最后快照，人工重连 |
| 写入/遥控被拒绝 | 先确认远端浏览完成及工程核验通过，再核对控制对象、编码和 SBO 模式 |
| 报告与回读值不同 | 分别查看 REPORT 与 READ 编号；报告异步到达，不能用到达顺序代替装置时间 |
| 多客户端事件看似串线 | 连接/报告事件用 associationId；原始帧身份未知时结合 IED/AP 及外部抓包定位 |
| 辅助 IP 配置/清理失败 | 查看退出码、DAD、回读或回滚错误，以及仍待恢复的地址；不要反复覆盖恢复记录 |
| 大工程刷新不完整 | 自动刷新分轮覆盖全部可见点；手动单轮上限 512，可过滤缩小范围 |

点表读取状态和本地接收时间不等同于设备 q/t；相邻帧时间差也不等同于请求响应耗时。
