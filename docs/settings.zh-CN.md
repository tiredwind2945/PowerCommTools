# 设置持久化

[English](settings.md) · **简体中文**

PowerCommTools 使用 `SettingsService` 统一保存用户级轻量设置。服务基于 `QSettings`：
Windows 使用当前用户注册表，其他平台使用 Qt 的用户级原生设置位置。应用偏好、协议页的
默认连接参数和最近选择适合放入此处；点表数据、工程模型、大型结构化数据以及密码、证书和
Token 不得作为普通设置保存（IEC104 两端只记录最近成功导入的点表文件路径，点表数据本身仍由文件承载）。
IEC61850 服务端同样只记录最近成功加载的模型文件路径，不保存模型内容。

## 分组与版本

当前分组约定如下：

| 功能 | 当前分组 | 旧分组 |
| --- | --- | --- |
| 界面设置 | `interface` | 无 |
| 通信日志（保留条数、导出目录） | `communicationlog` | 无 |
| IEC104 客户端 | `protocols/iec104/client` | `iec104Client` |
| IEC104 客户端连接列表 | `protocols/iec104/clientConnections` | 首次使用时读取原单连接配置 |
| IEC104 服务端 | `protocols/iec104/server` | `iec104server` |
| IEC104 服务端实例列表 | `protocols/iec104/serverInstances` | 默认站沿用原单站设置 |
| IEC104 服务端数据模拟 | `protocols/iec104/server/simulation` | 无 |
| IEC61850 客户端 | `protocols/iec61850/client` | 无 |
| IEC61850 服务端 | `protocols/iec61850/server` | `iec61850server` |
| Modbus RTU | `protocols/modbus/rtu` | 无 |
| Modbus TCP | `protocols/modbus/tcp` | 无 |
| 网络诊断 | `tools/network/diagnostics` | `networkDiagnostics` |

`interface`、`communicationlog` 与点表最近目录这类纯界面偏好直接使用无版本分组；协议和工具
配置使用正整数 `schemaVersion`。除下文单独说明的分组外，当前版本为 `1`。首次读取新版分组时，如果新版
分组不存在而旧分组存在，设置服务会复制旧值到新版分组、补充版本号并继续恢复旧配置；旧分组
暂时保留，供旧版本应用回退使用。后续字段语义发生变化时，由所属模块先转换旧版本数据，再提升
版本号，不能只改版本号而跳过数据迁移。

## 写入契约

- 分组名和键名不能为空。
- 写入只更新传入的键，保留同组内其他设置。
- 分组写入后调用 `sync()` 并检查 `QSettings` 状态。调用方只能在返回成功后提示“已保存”。
- 切换 IEC104 服务端时，`writeSelection` 仅更新 `activeId`。Windows 原生注册表写入后禁用回退并回读校验，由系统安排写盘。文件后端仍调用 `sync()`。
- 删除分组后检查父组。若仍有同名子组或值，即使 Qt 未报告错误，也按清理失败处理。
- 配置读取后仍由所属模块进行范围和业务校验，不能把注册表或配置文件内容视为可信输入。

IEC104 客户端连接列表使用版本 1：`connections` 保存最多 64 条带稳定 `id`、`name` 的连接参数
与点表路径，`activeId` 保存最后选择。列表缺失时沿用旧单连接配置作为第一条连接，旧分组保留。
各连接的数据、日志和在线状态不写入设置。该列表属于用户的调试
配置，不是工程文件；列表内 Controller 通过连接管理器统一写入，不再覆盖旧单连接分组。

当前应用没有持久工程根。如果以后需要连接方案的导入导出或随工程共享的协议配置，应另行
设计显式工程文件；`QSettings` 只保存用户级应用偏好、连接列表和最近一次默认参数。

IEC104 服务端列表使用版本 1。`instances` 保存最多 8 个站的稳定 `id` 和名称 `name`，`activeId` 记录上次选中的站。
`default` 沿用原服务端、模拟及 `protocols/iec104/serverfeedback` 分组，移除后保留兼容组。
新站在 `protocols/iec104/serverInstances/<id>` 保存端口、最大客户端数、响应设置、点表路径和内容摘要，
`simulation` 与 `feedback` 子组分别保存模拟参数和按文件摘要区分的反馈关联。移除新站时清理对应分组，保留原文件。
复制服务端时先将新站设置合并为一次分组写入，成功后再更新列表。自动恢复在后台检查点表文件，
仅在摘要变化时回写。文件缺失时保持空表，不提示启动错误。手动导入缺失文件仍会报错。

IEC104 服务端数据模拟分组使用版本 3，只保存 `minimum`、`maximum`、`measurementIntervalMs`、
`measurementChangePercent`、`measurementAmplitudePercent`、`statusChangeIntervalMs` 和 `statusChangePercent` 七项默认参数。
读取版本 1 或 2 时保留原有参数：缺少的遥信变化比例补用 20%，缺少的遥测变化比例和波动幅度补用 100% 和 1%，
下次保存写入版本 3。
参数窗口可在未导入点表、未启动监听时保存，不会自动启动模拟；窗口保存失败时保留原参数并提示错误。
上下限须为有限短浮点数且顺序有效，遥测周期为 1000–60000 ms，遥信间隔为
1000–3600000 ms，两类点的变化比例均为 1–100 的整数百分数；遥测波动幅度为量程的 0–100%，须为有限数值，可用小数。
损坏的历史参数整组回退到遥测 0–100、2000 ms、100% 参与、1% 幅度，以及遥信 1000 ms、20% 翻转。
点值、随机状态、发送计数和运行标志均不持久化，重启不会自动运行。
启动模拟时的参数写入失败只影响下次恢复，不阻断当前模拟。

专项测试目标为 `settingsservicetest`，CTest 用例名为 `settingsservice`。文件测试使用临时目录。
原生后端用例使用独立的随机应用名，在 Windows 上访问当前用户的测试注册表项，测试结束后清除对应设置。
