# IEC61850 服务端实现说明

IEC61850 服务端在本机模拟 SCD/ICD/CID 中的 IED：按 Core 的 libiec61850 后端启动 MMS
服务，承载网卡与辅助 IP 由模块内提权助手配置，模拟值与客户端写入通过 Core 精确接口
关联。本模块不复制协议栈实现。

独立程序 PowerComm61850 可通过标题栏的文档中心查阅服务端操作及客户端、文件查看说明。

首次进入服务端时选择模型文件；后续进入时异步加载上次成功打开的文件。路径通过统一设置服务
保存，加载失败时显示原因并可重新选择，取消选择后仍可使用页面中的加载模型入口。恢复模型
不会自动配置网络或启动服务，客户端及文件查看模式不受影响。

## 目录与职责

- `src/modules/iec61850/server/`：`Iec61850ServerController`、网卡/服务地址 Model、
  页面与启动前网络配置对话框、提权助手 `iec61850networkhelper`。
- 模块 CMake 目标：`powercommtools_iec61850server`；助手逻辑与主程序同库，通过
  `isIec61850NetworkHelperInvocation()` 在 `main()` 创建 GUI 前分流。

## 点表与四遥

点表行的身份是“AccessPoint + 域 + 引用”三元组：同一 IED 的多个 AccessPoint 可能发布
同名引用，服务端用 AccessPoint 区分并按三元组回填模拟值。域名规则与客户端一致
（`LDevice@ldName`，缺省 `IED 名 + inst`）。四遥分类与属性过滤规则在
`common/iec61850modelmapping`；遥调点兼容 `setVal` 为 AnalogueValue 结构的情况，此时列表
给出实际可写的 `setVal.f` / `setVal.i` 子项，而不是整类丢弃。

服务启动、IED 展示切换及网络恢复时，通过 Core `requestDataRead()` 异步回读模型值。
每批最多 48 点，GUI 仅应用值副本，不等待协议线程；旧 IED 或停止前的结果按请求编号丢弃。
点值更新按引用索引定位，再校验 AccessPoint/域。

## 启动前网络配置

1. `prepareNetworkConfiguration()` 校验模型、列出物理网卡（排除虚拟网卡）与 Core 解析出的
   MMS A/B 网服务地址，当前网络侧的有效地址默认全选。
2. `applyNetworkAndStart()` 在后台任务中启动提权助手，仅把所选地址作为 `/32` 辅助地址
   增量挂载到承载网卡，不修改现有地址、DHCP、网关或 DNS；回读成功后才把模型文件和
   IED 过滤条件交给 Core。

工程在加载时保存为临时不可变快照，显示和 Core 启动均使用此快照；原文件删除或覆盖不改变
已加载的模型。Core 的 libiec61850 后端每次启动只解析一次 DOM，各 IED/AccessPoint 共用此解析快照。
显式指定的 SCD 不存在或解析失败时拒绝启动，不退回最小模型。

每个 IED/AccessPoint 的最大 MMS 连接数可在网络配置对话框设为 1–64，默认 5，并经统一
Settings Service 保存。启动后不可更改。

## 提权助手与恢复记录

- Windows 使用校验双方进程身份的受限命名管道，Linux 使用 `pkexec` 标准管道；助手不安装
  进程日志管理器，错误经受限 IPC 返回主进程。
- 管理员侧在修改前保存仅管理员可写的易失恢复记录（Windows 为 HKLM 易失键，Linux 为
  `/run` 下的状态文件）。记录包含需要移除的遗留地址与所有者进程身份，两个平台共用同一份
  字节格式（`encodeIec61850RecoveryRecord` / `decodeIec61850RecoveryRecord`）。
- 所有者记录为 GUI 主进程的路径和 PID，助手校验请求归属；助手退出不释放该归属。
- 下一次网络操作先恢复遗留地址；记录归属判定（`iec61850MayTakeOverRecovery`）在记录属于
  其它仍在运行的实例时拒绝接管，避免删除对方正在使用的服务地址。
- 承载网卡按接口序号定位，序号变化但系统名仍在时按系统名重新定位
  （`iec61850ResolveRecoveryInterface`）；网卡已不存在时清除记录后继续操作。
- 记录去留由 `iec61850KeepsRecoveryRecord()` 判定：实际改动过网络且（停止时需要清理地址或
  本次操作失败）时保留；明确保留且成功时清除。失败时逆序回滚，只有确认删除成功的地址
  从恢复集合移除，回滚失败的地址和错误继续保留，供停止清理或下一次启动恢复。
- 助手返回的变更地址必须全部来自本次请求
  （`iec61850ChangedAddressesWithinRequest`）。

## 启动、停止与关闭编排

- 页面启动固定走 `prepareNetworkConfiguration()` + `applyNetworkAndStart()`；
  `start(address, port)` 是无网络配置的简单监听入口，仅供自动化测试使用，不暴露给 QML。
- 停止时按设置决定是否移除本次添加的辅助 IP；应用关闭通过 `requestClose()` 串联停止、
  清理与 `closeReady()`，QML 不执行系统命令。
- 关闭过程中的清理失败不得让应用失去退出能力：页面收到 `networkCleanupFailedOnClose` 后
  由用户选择「保留地址并退出」或「重试清理」。保留退出会留下辅助 IP 与管理员侧恢复记录，
  下次启动或再次停止时仍按恢复记录回收；`closeKeepingNetworkAddresses()` 只对本次退出生效，
  新的网络操作会重新获得清理授权。
- 服务运行期间持续回读承载网卡与服务地址（连续两次失败才判定中断），中断时点表标记为
  数据陈旧，恢复后重新异步回读并更新状态；停止清理成功不会清除先前的启动错误。
- 顶部工具条展示本次实际生效的承载网卡与服务地址（`activeServiceAdapter` /
  `activeServiceAddresses`），清理成功后清空为空；没有 `Communication` 地址的模型仍无法启动，
  当前不支持手工填写服务地址。

## 模拟值与客户端写入

- 单击点位查看右侧对象详情，双击可修改的遥信、遥测点进入模拟值编辑；不可编辑点也可查看详情。
  筛选、切换分类或 IED 后清除旧选择和编辑状态。详情可通过卡片标题旁的按钮收起，通过点表右侧的“展开详情”或上方的“对象详情”重新展开；当前值与未启动时的预设值分开显示。
- “报告事件”快捷入口切换到底部通信事件并筛选所有 IED 的报告记录，同时清除旧事件及来源筛选。
  日志记录报告启停和提交发送时 Core 提供的 IED、客户端地址及会话身份；提交发送不等于对端已处理。
- “报告状态”展示当前 IED 的在线会话和 Core 已观察到的报告控制块启停状态；尚未观察到事件的
  会话显示状态未知，不推测未出现的控制块。会话断开或服务停止时清除对应状态。批量监测仅提供
  按会话汇总的发送数量，面板不推测控制块级发送次数或对端处理结果。

- 遥信/遥测通过 `requestDataUpdateAtAccessPoint()` 异步更新，结果按请求编号回填并区分
  已更新/已取消/已超时/已拒绝。
- 输入按 IEC 61850 基本类型校验：INT8/INT16/INT32 与 INT8U/INT16U/INT24U/INT32U 越界直接拒绝
  并给出取值范围，不依赖 Core 截断；BOOLEAN、FLOAT32 与枚举各有对应提示。
- Dbpos（DPC 状态）编辑时给出「中间态/分/合/无效」四个选项；其余枚举优先使用 SCL
  `EnumType` 定义的 `ord → 文本` 作为可选值（按 ord 排序），SCL 未定义时仍按序号填写。
- 服务未启动时编辑记为预设，点表显示预设值及“预设待应用”，不将其记为实际读取值；切换 IED 后仍可查看。
  启动后由 `applyPresets()` 一次性提交，结果以异步完成通知为准；提交或应用失败的预设
  保留并显示错误，成功后清除预设并异步回读实际值。
  未在本次服务中启动的 IED 的预设会被丢弃并记一条事件，更换模型时清空全部预设。
- 客户端写入带 IED/AccessPoint 身份，按“AccessPoint + 域 + 引用”回填点表并记录事件。

## 配置持久化

分组 `protocols/iec61850/server`（`schemaVersion` 1，旧分组 `iec61850server` 自动迁移），
保存监听端口、每个 IED 最大连接数、A/B 网选择、承载网卡与停止时是否清理辅助 IP。详见 [设置持久化](settings.md)。

## 测试与限制

测试目标 `iec61850servercontrollertest`，CTest 用例 `iec61850servercontroller`，覆盖点表
分类、列过滤、多 AccessPoint 引用区分、双网地址选择、Core 服务启停、恢复记录格式与归属、
网卡定位、恢复集合、部分回滚失败、源文件删除/覆盖和连接上限保存。冲突探测通过替身
进程验证成功、冲突、失败和不兼容工具，实际网卡/DAD/UAC 仍须 Windows/Linux 现场验证。
目标 `iec61850serverreportintegrationtest`、CTest 用例 `iec61850serverreportintegration` 使用
本机回环上的真实客户端与服务端验证报告启停、会话隔离和断开清理。

Linux 新增辅助地址前要求 iproute2 `ip` 与 iputils `arping`；没有正确的 arping 或探测失败
时拒绝添加地址。新地址分组、最多 8 个并行探测，全部成功后才添加；助手期限随地址数量
增长，避免大工程碰到固定三分钟上限。使用 `arping -D -q -I <网卡> -c 2 <地址>`，按
[iputils DAD 契约](https://github.com/iputils/iputils/blob/master/doc/arping.xml) 判定退出码。
添加/删除后检查系统地址回读。探测只覆盖当前二层链路，不能证明所有外部网络均无冲突。

原始报文回调缺少 association 身份，因此原始帧的会话保持未知；不按当前连接数或最后一次
连接猜测归属。连接、报告状态和报告发送摘要使用 Core 提供的稳定 associationId。批次
预览最多 8 帧、每帧前 512 字节，完整诊断须启用 [MMS 日志](logging.md#iec61850-现场诊断)
或外部抓包；日志里的截断/遗漏计数不表示协议数据丢失。
