# 网络检测实现说明

网络工具入口使用“检测设置 / 检测结果 / 详细检测日志 / 常用协议端口”四区页面。
需求来源为 [网络检测需求](design/network/networkdiagnosticsrequirements.md)，视觉参考位于
`docs/images/network/`。入口页、子页面与后台实现统一位于 `src/modules/network/`。

## 执行与数据契约

- NetworkDiagnosticsController 负责 Idle / Running / Stopping 状态、输入校验与联合任务。
- NetworkProbeAdapter 负责异步 DNS、单次系统 Ping、TCP Socket、源地址绑定、超时和取消。
  TCP 明确禁用代理，连接建立后立即断开，不进行应用协议握手。
- Ping 与 TCP 独立发起；TCP 每次会话只执行一次。有限 Ping 按次数执行，
  连续 Ping 在单次完成后间隔约 1 秒继续，直到停止。
- DetectionResultModel 使用 QAbstractListModel，保留最多 1000 条结果，状态使用
  Running / Success / Failed / Cancelled 业务值。清空不取消当前任务。
- 日志最多保留 5000 行，每次接收的消息也有大小限制；可复制、清空或原子保存为 UTF-8 文件。
- 源地址来自已启用且链路正常的网卡，涵盖多个 IPv4 / IPv6 地址；开始前重新检查源地址有效性。
- 切换离开页面时取消检测；销毁对象时取消 DNS、Socket 和子进程。
- 预设使用仅修改端口；内置六项，允许运行期新增，上限 100 项。
- 显式保存配置经 SettingsService 统一使用 QSettings 的 `tools/network/diagnostics` 版本化
  分组，并兼容迁移旧 `networkDiagnostics` 分组；恢复不存在的源地址时回退自动。
  日志与结果不写入配置。

## 平台与边界

PowerCommCore 当前已验证的 Qt 6 子集只包含 Common、DataModel 与 IEC104，且未找到
可直接复用的通用 Ping / TCP Probe 接口；当前网络工具仍通过独立 Adapter 使用系统
诊断能力，不在产品层复制协议实现。

Windows 系统 Ping 输出按 OEM 编码解码，Echo 回复依据 TTL 与延时字段识别，
避免把 destination unreachable 误判为成功；Linux 子进程固定 LC_ALL=C。
未知平台错误保留原始日志，不推断“整个目标离线”。IPv6 需要系统 ping 支持。
日志中的原始输出作为进一步诊断依据，系统输出格式变更仍需适配。

Ping 与 TCP 合并为网络检测页，可独立或同时勾选，切换页签不会重置检测类型；
网卡/路由表保留为独立页。

## 验证范围

仅构建 networkdiagnostichelperstest，运行 CTest 用例 networkdiagnostichelpers。
覆盖联合回环检测、源地址绑定、停止、重复启动、预设仅填值、结果容量与清空，
以及真实 QML 页面加载。独立 UI 测试在 1400×850 和 900×680 页面区域捕获截图；
较小页面使用滚动保证可访问性。未构建或运行主程序，未进行 Linux 现场验证及 8 小时实测。

## 网卡 / IP / 路由页

网络工具顶部按网络检测、网卡 / IP / 路由和 ARP 分页；当前网卡页实现
需求文档中的 P0 能力及部分 P1/P2 能力：

- `NetworkInfoProvider` 在后台读取系统网卡和 IPv4 路由，Windows 使用 IP Helper API，
  Linux 使用 `QNetworkInterface`、`/proc/net/route` 及可用的 sysfs 信息。单项读取失败
  以部分错误呈现，不清空已经取得的数据。
- 网卡、路由和页面事件分别由 `QAbstractListModel` 保存。刷新时保留仍存在的网卡选择，
  路由表可按接口筛选，并按目标网络、网关或接口名称搜索。
- 目标 IPv4 查询执行最长前缀匹配，同前缀按 Metric 选择，返回匹配网络、下一跳、
  出口网卡和源 IP；无匹配路由、无源地址和非法 IPv4 均显示明确错误。
- 网卡详情支持复制关键字段，并可携带源 IP 切换至网络检测页，预选 Ping 或 TCP 检测类型。禁用、未连接或
  没有 IPv4 地址的网卡不允许发起指定源地址检测。
- 网络摘要只声明“未检测到明显冲突”，并提示无默认路由、默认出口不可用或多默认路由。
  网络信息可导出为 JSON/TXT；页面事件最多保留 1000 条。
