# PowerCommTools 架构说明

本文档是项目结构、依赖方向和运行时边界的统一入口。开发与 AI 修改约束见
[AGENTS.md](AGENTS.md)，产品目标和使用入口见 [README.md](README.md)。

## 1. 系统定位

PowerCommTools 是电力通信桌面工具集的产品层，使用 Qt 6.10、QML/Qt Quick、C++17
和 CMake。它负责界面、交互、产品流程、配置、日志和数据展示；业务点、协议绑定、
实时值、点间映射和统一通道生命周期由 PowerCommApp 提供；协议状态机、报文编解码和
工程数据解析属于 PowerCommCore。

```text
QML / Qt Quick UI
        ↓
ViewModel / Controller
        ↓
Product Service / Adapter
        ├── 协议调试 ──────────────> PowerCommCore ──> 第三方协议库
        ├── 统一工程运行 ──> PowerCommApp ────────────┘
        └── 产品无关基础能力 ──────> PowerCommFoundation
```

依赖只能向下。QML 不直接访问 App/Core/Foundation 公共库，PowerCommApp 不依赖 PowerCommTools，
PowerCommCore 不依赖 PowerCommApp 或任何 PowerCommTools 类型，PowerCommFoundation 不感知
协议和产品语义。跨线程结果通过 signals/slots 或异步接口回到 GUI 线程。

## 2. 当前重要边界

PowerCommTools、PowerCommApp 及其启用的 Core 组件统一采用 Qt 6。同级
`powercommfoundation` 仓库已经提供并验证 Common、DataModel、Data、SclData、Modbus、IEC104
与 IEC61850 Client/Server 的 Qt 6 构建路径；本项目在进程内
启用 Data（SCL、RCD、CIM/E、XLS/XLSX/CSV 点表、CCD、COMTRADE CFG/DAT 与 SVG 结构
解析）、Modbus、IEC104、IEC61850 Client 和基于 libiec61850 后端的 IEC61850 Server 公共目标。Core 的 IEC103、
FileTransfer、TimeSync 与 GOOSE 模块当前不启用；如需接入，必须先完成独立的 Qt 6 构建和回归。
本项目不提供 Qt 5 或 LEGACY IEC61850 Server 兼容路径。

同级 `powercommfoundation` 仓库的 `foundation/` 组件提供与 PowerCommCore 平级的
Qt 6 `PowerComm::Logging` 进程日志
运行时。最终 GUI 可执行程序安装唯一的 `LogManager`，统一接管 Qt、Core 和产品分类日志；
平台只负责异步写盘、轮转和有界通知，不理解产品页面、协议会话或工程语义。高频报文与性能
分类默认关闭，显式诊断规则才可启用。IEC61850 管理员辅助进程不安装该管理器，其错误仍通过
受限 IPC 返回主进程记录，避免写入管理员账户的应用数据目录。
PowerCommTools 当前没有持久工程根，但应用入口已创建进程级 `PowerCommAppRuntimeService`，用于
承载 104/61850 共用的内存 `ProjectRuntime` 生命周期。具体产品工作流负责把类型安全的
`ProjectModel` 和不可变资源快照交给该服务；QML 只观察状态、结构化错误并发出启停命令，不使用
无类型 Map 重建 App 公共模型。现有 IEC104/IEC61850 Client/Server 调试页仍直接使用 Core，保留
报文、写值、控制和协议诊断能力；需要跨协议业务点映射的数据运行流程必须经 PowerCommApp，不能
在各调试 Controller 中复制统一运行时。由于尚无持久工程根，进程日志仍只使用用户级应用数据目录，
不调用 `setContextDirectory()`，也不向打开文件的相邻目录写日志。应用启动时在安装日志
管理器前按产品策略清理历史文件；设置页可打开该目录或导出只包含进程日志和环境摘要的诊断包。

禁止把 Core 协议代码复制到本仓库作为临时绕过。

## 3. 目录职责

```text
powercommtools/
├── .build/                 CMake 中间文件（忽略）
├── install/                cmake --install 的可运行树（忽略）
├── dist/                   最终发布包（忽略）
├── cmake/                  可复用 CMake 模块
├── docs/                   产品、开发和运维文档
├── packaging/              Windows/Linux 打包脚本
├── src/
│   ├── app/                入口与应用级组装
│   ├── qml/                应用外壳、共享纯视觉组件和主题
│   ├── resources/          应用图标、翻译和编译期资源
│   ├── modules/            协议、网络、文件分析等完整产品模块
│   └── services/           跨页面设置、日志和工作区服务
├── tests/                  核心逻辑、QML 组件与必要的集成测试
└── 3rdparty/               本产品直接拥有的少量第三方依赖与许可证
```

安装器图标、清单和发布模板等非运行时资源放入 `packaging/resources/`；文档图片放入
`docs/images/`。三类资源不得混用。

`src/qml/` 只保存应用外壳和两个以上功能稳定复用的纯视觉类型。协议工具、网络诊断、
数据查看与转换等完整产品功能统一放入 `src/modules/`。产品导航分类不形成额外的源码
顶层目录；例如文件查看、校验和转换统一位于 `src/modules/fileanalysis/`。
功能专属 QML 页面与其 Controller、Model 放在同一目录，物理目录不要求与 QML 资源
别名一致。只有产生真实职责时才增加目录；需要跨模块复用的 C++ QML 类型形成后，再
建立对应共享目录。

应用页面由 `src/qml/AppPages.qml` 统一登记稳定页面标识、导航信息和页面组件；首页
通过页面标识导航，不维护另一套页面序号。尚未接入的功能使用对应占位页面。
IEC104 入口在应用导航中按客户端调试、模拟服务端、通信日志分析和故障排查分组；模块内
`Iec104Workspace.qml` 保持 Client/Server 页面及各自 Controller 常驻，切换子工具时保留
当前连接、点表和日志。日志分析页集中查看两端当前会话日志，故障排查页只组合 Controller
已经暴露的连接、监听、点表和通信统计状态。Server 的点表、选择、过滤与客户端会话由 C++ Model 管理。
`src/modules/iec104/pointtable` 是两端共享的点表导入编排，编入
`powercommtools_iec104pointtable`；使用 QtConcurrent 调度 Core 的 `PointTableParser`，
只处理 IOA 映射、容量和重复点等产品导入策略。Client/Server 分别应用结果，彼此不依赖。
解析任务仅捕获值，页面关闭不等待文件解析；GUI 线程发布模型，服务端以导入结果替换当前点表、
分批提交点值且完成前禁止启动监听。Excel 默认按工程规则归一化 IOA：遥测段内点号进入
`0x4000` 段，遥控优先使用表头起始地址；RCD 导入遥信和遥测。
Server 仅在点表非空时允许启动监听；页面在空点表启动时引导导入，并在成功导入后继续启动。
服务端把导入的单点遥控作为同 IOA 遥控反馈点展示，并建立命令到该反馈点的允许项；产品层
不维护独立控制映射模型，未知控制地址由 Core 返回否定确认。
IEC61850 Server 页面在左侧列出当前 SCD/ICD/CID 中的 IED；选中 IED 后，产品层根据
Core 解析出的 FC、CDC 和数据属性形成遥信、遥测、遥控、遥调展示模型。启动前由模块内
网络配置流程列出物理网卡及 Core 解析出的 MMS A/B 网服务地址，当前网络侧的有效地址
默认全选；平台提权助手只把所选地址作为 `/32` 辅助地址增量挂载到承载网卡，不修改现有
主地址、DHCP、网关或 DNS，并在回读成功后才把模型文件和所选 IED 过滤条件交给 Core。
管理员操作在独立的非 GUI 助手进程执行：Windows 使用校验双方进程身份的受限命名管道，
Linux 使用 `pkexec` 的标准管道；管理员侧在修改前保存仅管理员可写的易失恢复记录，崩溃后
的下一次网络操作先恢复遗留地址。选择保留辅助 IP 且配置成功后清除恢复记录，避免后续操作
删除用户明确保留的地址；配置失败或启用停止清理时继续保留恢复信息。Controller 通过后台
任务串联应用、失败回滚、服务启动、可选停止清理及应用退出等待，QML 不执行系统命令。
服务运行期间持续回读承载网卡和服务
地址，并可以在本次已启动的 IED 间切换展示；模拟值和带 IED/AccessPoint 身份的客户端写入
通过 Core 精确接口关联，协议事件和原始帧适配到统一通信日志。
IEC61850 入口由模块内 `Iec61850Workspace.qml` 组合 Client/Server 标签页。Client 通过独立
Controller 接入 Core 的 Qt 6 `IEC61850Client`，负责关联、在线模型枚举、顺序读写、控制、
报告订阅和通信日志适配；点表与报告列表由 C++ Model 持有。主工作区按遥信、遥测、遥控、
遥调分类，报告订阅作为独立入口。Client 默认导航以 IED 为最小节点，选中 IED 后切换其
全部四遥和报告信息；LD/LN/DO/DA 协议层级只在辅助的完整模型对话框中展开，不占用日常
调试主流程。SCD/ICD/CID 提供可靠的 IED 名称、点描述、CDC 和基本类型，MMS 在线枚举负责
确认远端模型并更新运行值；没有工程模型时允许直接连接并在线浏览，但协议未提供的描述和
CDC 显示为 `—`，不得根据对象引用伪造业务描述。
IEC61850 模块内部按 `common/`、`client/`、`server/` 分目录维护，共享 IED/点表模型、
SCL 到四遥分类规则和复用 QML 组件位于 `common/`；Client 与 Server 的 Controller、页面和
专属适配器分别位于对应目录，模块根目录只保留工作区入口与构建清单。
Modbus 入口位于 `src/modules/modbus/`，由模块内 `ModbusWorkspace.qml` 组合 TCP 与 RTU
两个子工具。TCP 使用独立的原型 Controller 提供确定性 MBAP/PDU、地址映射、响应值和通信
日志，并始终显式标记为模拟数据，不建立网络连接；RTU 已接入串口传输适配器，负责端口枚举、
参数配置、异步原始字节收发和通信日志适配。页面只负责连接配置、请求编辑、显式轮询设置与
数据展示。RTU 的功能码 03/04/06/10 请求编解码、CRC 校验、响应解码和串口字节流分帧由
`PowerComm::Modbus` 提供；Controller 负责编排单请求超时、响应展示和只允许读请求进入轮询的
产品安全策略。真实响应到达前不展示模拟成功数据，TCP 原型数据保持隔离。

## 4. QML 与 C++ 边界

- QML 负责布局、视觉状态、输入和轻量交互。
- ViewModel/Controller 暴露小而稳定的属性、命令和信号。
- Service 管理配置、日志、文件和跨页面生命周期。
- `src/services/language` 管理进程级翻译器及统一语言设置；QML 宿主在创建页面前
  初始化语言服务，切换时重新求值翻译绑定，保留页面、模型和协议连接。C++ 展示状态
  通过 `LanguageChange` 通知更新，不以翻译后的文本驱动业务。翻译范围与资源维护见
  [界面语言与翻译](docs/internationalization.md)。
- `src/services/communicationlog` 提供跨协议复用的通信事件/报文 QML 面板、展示模型、
  批量缓冲和导出编排；它只接收协议模块适配后的记录，不访问协议栈，也不解析协议字节。
- `src/app/powercommappruntimeservice` 持有 `PowerComm::App::ProjectRuntime`，负责跨页面的统一
  IEC104/IEC61850 工程运行时生命周期；产品工程加载和资源快照流程通过 C++ 类型安全接口接入。
  服务以 QML 单例 `PowerCommAppRuntime` 注册，暴露启停、状态、状态文本和保留 Core cause 的
  结构化错误；QML 不直接构造 `ProjectModel`。
- `src/app/applicationlogging` 保存 PowerCommTools 的进程日志分类与路由策略；应用入口在创建
  QML Engine 前安装平台 `LogManager`，并保证它晚于 QML Engine 和协议日志生产者析构。
  进程日志与通信日志职责互补：前者提供运行诊断持久化，后者保留会话筛选、事件/报文关联、
  结构化详情和当前页面缓存。应用级服务负责历史日志清理、打开全局日志目录和导出诊断包；
  当前尚未把普通进程日志接入 QML 日志窗口。
- 大数据列表使用 C++ `QAbstractItemModel`，不在 QML 中维护协议数据副本。
- 文件校验规则由 PowerCommCore 返回结构化结果，产品侧将其适配为只读问题 Model，并负责
  筛选及定位回当前浏览上下文；QML 不推断或复制校验规则。
- 文件解析多标签工作区在 `src/modules/fileanalysis` 内管理文档会话；每个标签独立拥有
  Controller、数据 Model、筛选和选中状态，工作区级操作只转发给当前活动会话。
- `FileAnalysisSession` 拥有单文档的 SCL 与结构化文件 Controller，统一负责格式分派、
  活动文档、重载和关闭；加载期间不允许切换文件或关闭，非法 URL 和不支持的类型不替换
  当前文档。加载状态持续到 GUI 线程完成结果提交，不能仅以后台任务结束为准。
  QML 工作区负责标签交互，`FileAnalysisPage` 组合会话和浏览组件，
  `ScdFileBrowser` 与 `StructuredFileBrowser` 分别负责两种浏览布局。
  SVG 默认由 `SvgFileBrowser` 通过 Qt SVG 图像插件异步预览，QML 只编排缩放、平移和
  视图切换；工程结构解析仍来自 Core，节点与属性复用结构化浏览布局。
  DWG 只读浏览由 `DwgCanvas` 在后台调用独立 LibreDWG `dwg2dxf` 进程解码，再将临时 DXF
  适配为轻量绘图场景；主进程不链接 GPL 库。画布负责平移、缩放和绘制，文字索引保留
  图纸坐标，按点位名称匹配后直接居中并高亮。临时文件不进入文档模型或安装目录。
  LibreDWG 0.13.4 标签源码由 `3rdparty/libredwg` 固定管理；CMake 只构建
  读 DWG/写 DXF 所需的静态库和 `dwg2dxf`，关闭 JSON、DWG 写入、测试与其他工具，
  并把转换器安装到 `libexec/libredwg`。
  COMTRADE 原始采样保存在 C++ 文档值类型中；Controller 按当前时间窗和显示宽度返回
  保留极值的抽稀序列，`ComtradeWaveformBrowser` 只负责通道选择、视窗交互和绘制。
- 结构化文件的产品展示适配放在 `filebrowseradapter`，输入来自 Core 公共解析与校验接口，
  输出独立值类型 `BrowserDocument`；`BrowserTableModel` 单独维护表格展示，不依赖 Controller。
- 网络、解析、导入和批量任务不得阻塞 GUI 线程。
- QML 文件采用 PascalCase；C++ 文件仍采用全小写无分隔符命名。

## 5. 构建与发布布局

开发与验证以 Qt 6.10 为基线，CMake 最低要求 Qt 6.10。

统一 App 运行时、应用日志策略、设置、通信日志、IEC104 Client/Server、IEC61850 Client/Server、网络工具、文件解析和 Modbus RTU 传输适配的 C++ 实现分别编入
`powercommtools_powercommappruntime`、`powercommtools_applicationlogging`、`powercommtools_settings`、`powercommtools_communicationlog`、`powercommtools_iec104client`、
`powercommtools_iec104server`、`powercommtools_iec61850client`、`powercommtools_iec61850server`、`powercommtools_network` 和
`powercommtools_fileanalysis`、`powercommtools_modbus` 静态库。IEC61850 两端共享的
IED/点表模型及展示映射编入 `powercommtools_iec61850common`，供 Client 与 Server 库复用。模块在自己的 CMake 目标中
声明头文件与依赖，IEC104 和网络模块使用设置服务，产品模块之间没有直接链接依赖。
应用与测试链接相同的模块实现，不重复编译模块源码。
`powercommtools_applicationlogging` 链接 `PowerComm::Logging`；配置时优先使用
`POWERCOMM_FOUNDATION_SOURCE_DIR` 指向的源码树，缺失时消费已安装的
PowerCommFoundation Logging 组件。PowerCommCore 只产生 Qt 分类日志，不依赖基础日志运行时。
PowerCommFramework 配置默认通过 `POWERCOMM_FRAMEWORK_SOURCE_DIR` 消费同级
`powercommfoundation` 源码树；`powercommtools_powercommappruntime` 链接 `PowerComm::App`，
App 和 Core 仍可分别通过 `POWERCOMMAPP_SOURCE_DIR`、`POWERCOMMCORE_SOURCE_DIR` 单独覆盖。
对应源码树不存在时，分别消费已安装的 `PowerCommFoundation` 和
`PowerCommCore`、`PowerCommApp` 包。
`powercommtools_language` 链接设置服务与 QtCore，使用 LinguistTools 将 `.ts` 编译为
嵌入式 `.qm` 资源；QML 注册仍由宿主负责，语言库不依赖具体协议模块。
IEC104 Server 通过 Core 公共会话接口管理监听、STARTDT 状态、定向上送和响应策略，
复用设置服务与通信日志服务；不依赖 Client 实现。Client 同样通过独立的通信日志 Controller
接入共享面板，按连接尝试隔离会话并记录真实收发 APDU。协议操作留在 Core 私有工作线程。

QML 仍使用统一的 `PowerCommTools` URI；各模块的 `*qmltypes.h` 用 `QML_FOREIGN` 在宿主中
登记库内类型，库通过 `qt_extract_metatypes` 提供类型元数据。注册声明不混入业务类，
应用入口只负责组装页面、注册类型及链接模块。源码和 QML 清单由所属模块或服务维护，
宿主只消费清单变量，不直接枚举其他目录中的实现文件。

```text
源码 ──cmake configure/build──> .build/<preset>/
     ──cmake install──────────> install/<preset>/
     ──packaging──────────────> dist/PowerCommTools_<version>/ 或压缩包
```

打包只消费已安装的 Release 树，不从编译中间目录任意抓取文件。Windows 使用
`windeployqt --qmldir` 收集 Qt/QML 运行时；Linux 打包入口先保留明确检查，待目标
发行版和部署格式确定后再完善，不假定开发机产物可直接跨发行版运行。

## 6. 当前演进顺序

1. 应用外壳、导航、主题、国际化、设置和统一日志已经形成；
2. IEC104 与 IEC61850 Client/Server 调试工具已在 Qt 6 边界内接入 Core；
3. PowerCommApp 已通过进程级服务接入，104/61850 共用业务点运行时可由产品 C++ 工作流装载；
4. 下一步实现 PowerCommTools 自己的持久工程根、原子保存、资源快照和模型编辑/加载流程；
5. 在该产品工作流上增加统一运行监控、跨协议映射配置和自动测试，不在协议调试 Controller 中
   复制 PowerCommApp 能力。
