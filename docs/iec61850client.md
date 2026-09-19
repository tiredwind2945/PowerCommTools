# IEC61850 客户端实现说明

IEC61850 客户端是调试工具：加载 SCD/ICD/CID 或直接连接远端 IED，完成在线模型枚举、四遥
读取、遥控/遥调、报告订阅与通信日志查看。协议栈来自 Core 的 Qt 6 `IEC61850Client`
（MMS 单请求模型：同一时刻只有一个在途请求），本模块只做编排、展示模型与日志适配。

## 目录与职责

- `src/modules/iec61850/common/`：两端共享的 IED/点表 Model、SCL 到四遥的分类规则
  （`iec61850modelmapping`）与复用 QML 组件。
- `src/modules/iec61850/client/`：`Iec61850ClientController`、报告 Model 与客户端页面。
- 模块 CMake 目标：`powercommtools_iec61850common`、`powercommtools_iec61850client`。

## 模型、域名与访问点

- 点表与报告控制块的 MMS 域名统一由 `logicalDeviceDomain()` 推导：优先 `LDevice@ldName`，
  缺省回退 `IED 名 + inst`；报告控制块按 `logicalDeviceDomainForInst()` 使用同一规则。
- 点表行的身份是“AccessPoint + 域 + 引用”三元组：同名引用可能来自同一 IED 的多个 Server。
  客户端在线侧只能看到域，因此回填时 `accessPoint` 允许为空（表示不区分访问点）。
- 点表只展开当前选择的 SCL AccessPoint；可选地址来自 SCL `Communication` 节（A/B 网分别
  作为可选项），默认第一项为主用地址。没有地址信息的工程展开全部访问点并按引用去重。

## 在线枚举与模型一致性

关联成功后按 VMD → 域 → 域内变量的顺序枚举。工程模型与远端的比对只在“本次枚举到的域”
范围内进行：AccessPoint 子集不构成“远端模型与所选 IED 不匹配”。判定不匹配时禁止写入、
遥控与报告控制。

## 读取与批量上限

- 单点读取走 `readVariable`；批量读取把当前分类的可见点入队并顺序执行。
- 单次批量上限 512 点：Core 同一时刻只有一个在途请求，点数过多会让页面长时间忙碌；
  超出部分由分类与列过滤缩小范围后再次读取，状态栏会给出提示。
- 自动刷新固定 1 秒，仅在关联成功后启动，忙碌时自动跳过。

## 遥控与遥调

- 遥控按在线变量探测 SBOw/SBO 决定控制模式（直接控制、普通安全、增强安全），Select 与
  Operate 复用同一 `ControlCommand`；选择结果 10 秒内有效。
- 提交前可通过 `controlPreview()` 获取实际下发的控制值编码、控制模式与来源
  （orCat=3，标识 `PowerCommTools`）；确认对话框展示的内容与提交命令同源，预览无效时
  不允许确认。
- 遥调走 MMS Write 并在成功后自动回读该点。

## 报告与通信日志

- 报告控制块按在线变量过滤（存在 `$RptEna` 才展示），订阅状态与最后报告时间由
  `Iec61850ClientReportModel` 持有。
- 高频报告按刷新窗口聚合成一条事件；原始报文与事件通过 correlationId 关联，操作结束或
  失败后释放编号，避免后续报文被误归入已结束的操作。

## 配置持久化

分组 `protocols/iec61850/client`（`schemaVersion` 1），保存最后一次使用的地址、端口、
出口网卡与自动刷新开关；读取后仍按业务范围校验。详见 [设置持久化](settings.md)。

## 测试

测试目标 `iec61850clientcontrollertest`，CTest 用例 `iec61850clientcontroller`，使用
内存中的 MMS 报文序列驱动真实 Controller，覆盖连接、枚举、读写、控制时序、报告、模型
一致性、访问点选择、批量上限与配置持久化。
