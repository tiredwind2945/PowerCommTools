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
- 页面内有界缓存、暂停显示、复制、清空和当前筛选结果导出；
- 底栏“命中数 / 缓冲区总数”、异常快速定位（上一个/下一个 warning 或 error 事件）、
  原始报文截断提示和相邻帧单调时间差。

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
