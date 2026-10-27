# 设置持久化

PowerCommTools 使用 `SettingsService` 统一保存用户级轻量设置。服务基于 `QSettings`：
Windows 使用当前用户注册表，其他平台使用 Qt 的用户级原生设置位置。应用偏好、协议页的
默认连接参数和最近选择适合放入此处；点表数据、工程模型、大型结构化数据以及密码、证书和
Token 不得作为普通设置保存（IEC104 两端只记录最近成功导入的点表文件路径，点表数据本身仍由文件承载）。

## 分组与版本

当前分组约定如下：

| 功能 | 当前分组 | 旧分组 |
| --- | --- | --- |
| 界面设置 | `interface` | 无 |
| 通信日志（保留条数、导出目录） | `communicationlog` | 无 |
| IEC104 客户端 | `protocols/iec104/client` | `iec104Client` |
| IEC104 服务端 | `protocols/iec104/server` | `iec104server` |
| IEC61850 客户端 | `protocols/iec61850/client` | 无 |
| IEC61850 服务端 | `protocols/iec61850/server` | `iec61850server` |
| Modbus RTU | `protocols/modbus/rtu` | 无 |
| Modbus TCP | `protocols/modbus/tcp` | 无 |
| 网络诊断 | `tools/network/diagnostics` | `networkDiagnostics` |

`interface`、`communicationlog` 与点表最近目录这类纯界面偏好直接使用无版本分组；协议和工具
配置使用正整数 `schemaVersion`。当前版本为 `1`。首次读取新版分组时，如果新版
分组不存在而旧分组存在，设置服务会复制旧值到新版分组、补充版本号并继续恢复旧配置；旧分组
暂时保留，供旧版本应用回退使用。后续字段语义发生变化时，由所属模块先转换旧版本数据，再提升
版本号，不能只改版本号而跳过数据迁移。

## 写入契约

- 分组名和键名不能为空。
- 写入只更新传入的键，保留同组内其他设置。
- 写入后必须同步到底层存储并检查 `QSettings` 状态；调用方只能在返回成功后提示“已保存”。
- 配置读取后仍由所属模块进行范围和业务校验，不能把注册表或配置文件内容视为可信输入。

当前应用没有持久工程根。如果以后需要多套命名方案、导入导出或随工程共享的协议配置，应另行
设计显式工程文件；`QSettings` 继续只保存应用偏好和最近一次默认参数。

专项测试目标为 `settingsservicetest`，CTest 用例名为 `settingsservice`。测试使用临时 INI
目录，不读写开发机的真实注册表或用户配置。
