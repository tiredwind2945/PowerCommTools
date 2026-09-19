# IEC61850 服务端实现说明

IEC61850 服务端在本机模拟 SCD/ICD/CID 中的 IED：按 Core 的 libiec61850 后端启动 MMS
服务，承载网卡与辅助 IP 由模块内提权助手配置，模拟值与客户端写入通过 Core 精确接口
关联。本模块不复制协议栈实现。

## 目录与职责

- `src/modules/iec61850/server/`：`Iec61850ServerController`、网卡/服务地址 Model、
  页面与启动前网络配置对话框、提权助手 `iec61850networkhelper`。
- 模块 CMake 目标：`powercommtools_iec61850server`；助手逻辑与主程序同库，通过
  `isIec61850NetworkHelperInvocation()` 在 `main()` 创建 GUI 前分流。

## 点表与四遥

点表行的身份是“AccessPoint + 域 + 引用”三元组：同一 IED 的多个 AccessPoint 可能发布
同名引用，服务端用 AccessPoint 区分并按三元组回填模拟值。域名规则与客户端一致
（`LDevice@ldName`，缺省 `IED 名 + inst`）。四遥分类与属性过滤规则在
`common/iec61850modelmapping`。

服务运行期间按 0 间隔定时器分批回读 Core 模型值（每批最多 48 点、8 毫秒预算），
刷新点表展示。

## 启动前网络配置

1. `prepareNetworkConfiguration()` 校验模型、列出物理网卡（排除虚拟网卡）与 Core 解析出的
   MMS A/B 网服务地址，当前网络侧的有效地址默认全选。
2. `applyNetworkAndStart()` 在后台任务中启动提权助手，仅把所选地址作为 `/32` 辅助地址
   增量挂载到承载网卡，不修改现有地址、DHCP、网关或 DNS；回读成功后才把模型文件和
   IED 过滤条件交给 Core。

## 提权助手与恢复记录

- Windows 使用校验双方进程身份的受限命名管道，Linux 使用 `pkexec` 标准管道；助手不安装
  进程日志管理器，错误经受限 IPC 返回主进程。
- 管理员侧在修改前保存仅管理员可写的易失恢复记录（Windows 为 HKLM 易失键，Linux 为
  `/run` 下的状态文件）。记录包含需要移除的遗留地址与所有者进程身份，两个平台共用同一份
  字节格式（`encodeIec61850RecoveryRecord` / `decodeIec61850RecoveryRecord`）。
- 下一次网络操作先恢复遗留地址；记录归属判定（`iec61850MayTakeOverRecovery`）在记录属于
  其它仍在运行的实例时拒绝接管，避免删除对方正在使用的服务地址。
- 承载网卡按接口序号定位，序号变化但系统名仍在时按系统名重新定位
  （`iec61850ResolveRecoveryInterface`）；网卡已不存在时清除记录后继续操作。
- 记录去留由 `iec61850KeepsRecoveryRecord()` 判定：实际改动过网络且（用户要求保留地址或
  本次操作失败）时保留，其余清除。失败时按已变更地址回滚。
- 助手返回的变更地址必须全部来自本次请求
  （`iec61850ChangedAddressesWithinRequest`）。

## 启动、停止与关闭编排

- 页面启动固定走 `prepareNetworkConfiguration()` + `applyNetworkAndStart()`；
  `start(address, port)` 是无网络配置的简单监听入口，仅供自动化测试使用，不暴露给 QML。
- 停止时按设置决定是否移除本次添加的辅助 IP；应用关闭通过 `requestClose()` 串联停止、
  清理与 `closeReady()`，QML 不执行系统命令。
- 服务运行期间持续回读承载网卡与服务地址（连续两次失败才判定中断），中断时点表标记为
  数据陈旧，恢复后自动清除。

## 模拟值与客户端写入

- 遥信/遥测通过 `requestDataUpdateAtAccessPoint()` 异步更新，结果按请求编号回填并区分
  已更新/已取消/已超时/已拒绝。
- 客户端写入带 IED/AccessPoint 身份，按“AccessPoint + 域 + 引用”回填点表并记录事件。

## 配置持久化

分组 `protocols/iec61850/server`（`schemaVersion` 1，旧分组 `iec61850server` 自动迁移），
保存监听端口、A/B 网选择、承载网卡与停止时是否清理辅助 IP。详见 [设置持久化](settings.md)。

## 测试与限制

测试目标 `iec61850servercontrollertest`，CTest 用例 `iec61850servercontroller`，覆盖点表
分类、列过滤、多 AccessPoint 引用区分、双网地址选择、Core 服务启停、恢复记录格式与归属、
网卡定位与记录去留规则。地址增删、DAD 等待与失败回滚需要真实网卡与管理权限，无法自动化，
只能在现场验证。
