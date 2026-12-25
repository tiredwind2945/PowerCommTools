# PowerCommTools 架构说明

本文档是项目结构、依赖方向和运行时边界的统一入口。开发与 AI 修改约束见
[AGENTS.md](AGENTS.md)，产品目标和使用入口见 [README.md](README.md)。

## 1. 系统定位

PowerCommTools 是电力通信桌面工具集的产品层，使用 Qt 6.10、QML/Qt Quick、C++17
和 CMake。它负责界面、交互、产品流程、配置、日志和数据展示；协议状态机、报文编解码和
工程数据解析属于 PowerCommCore。当前产品只提供彼此独立的协议调试与数据工具，不承载
跨协议业务点、协议绑定或通用点间映射运行时；单个协议模拟器内部的命令与反馈关联属于该工具的配置。

```text
QML / Qt Quick UI
        ↓
ViewModel / Controller
        ↓
Product Service / Adapter
        ├── 协议调试与数据工具 ──> PowerCommCore ──> 第三方协议库
        └── 产品无关基础能力 ────> PowerCommFoundation
```

依赖只能向下。QML 不直接访问 Core/Foundation 公共库，PowerCommCore 不依赖任何
PowerCommTools 类型，PowerCommFoundation 不感知协议和产品语义。跨线程结果通过 signals/slots
或异步接口回到 GUI 线程。

## 2. 当前重要边界

PowerCommTools 及其启用的 Core 组件统一采用 Qt 6。同级
`powercommframework` 仓库已经提供并验证 Common、DataModel、Data、SclData、Modbus、IEC104
与 IEC61850 Client/Server 的 Qt 6 构建路径；本项目在进程内
启用 Data（SCL、RCD、CIM/E、XLS/XLSX/CSV 点表、CCD、COMTRADE CFG/DAT 与 SVG 结构
解析）、Modbus、IEC104、IEC61850 Client 和基于 libiec61850 后端的 IEC61850 Server 公共目标。启用 PowerComm103 时另链接 Core 的 IEC103 公共目标，使用其只读诊断会话和保护装置测试模拟会话。
Core 的 FileTransfer、TimeSync 与 GOOSE 模块当前不启用；如需接入，必须先完成独立的 Qt 6 构建和回归。
本项目不提供 Qt 5 或 LEGACY IEC61850 Server 兼容路径。

同级 `powercommframework` 仓库的 `foundation/` 组件提供与 PowerCommCore 平级的
Qt 6 `PowerComm::Logging` 进程日志
运行时。最终 GUI 可执行程序安装唯一的 `LogManager`，统一接管 Qt、Core 和产品分类日志；
平台只负责异步写盘、轮转和有界通知，不理解产品页面、协议会话或工程语义。高频报文与性能
分类默认关闭，显式诊断规则才可启用。IEC61850 管理员辅助进程不安装该管理器，其错误仍通过
受限 IPC 返回主进程记录，避免写入管理员账户的应用数据目录。
PowerCommTools 当前没有持久工程根。IEC104/IEC61850 Client/Server 调试页分别直接使用 Core，
保留报文、写值、控制和协议诊断能力，彼此不共享业务点或通道生命周期。当前仓库不依赖
跨协议业务运行层；若未来出现相关需求，应先单独确定产品边界、资源所有权和工程持久化方案，
再评审是否引入公共能力。由于尚无持久工程根，进程日志仍只使用用户级应用数据目录，
不调用 `setContextDirectory()`，也不向打开文件的相邻目录写日志。应用启动时在安装日志
管理器前按产品策略清理历史文件；设置页可打开该目录或导出进程日志和环境摘要。
独立 IEC104 入口还向应用级诊断服务显式提供两端日志控制器，诊断包附带当前通信快照和最近一次录制；
应用级服务只冻结值和文件边界，在后台打包，不接管协议或录制生命周期。

禁止把 Core 协议代码复制到本仓库作为临时绕过。

协议说明入口由公共窗口外壳提供。Modbus 和 IEC103 复用目录、正文及搜索组件；
协议模块各自登记与打包自己的 Markdown 与截图，公共文档服务只从编译资源装载和分章。
文档不依赖源码目录或网络，不接管协议连接或会话。


## 3. 目录职责

```text
powercommtools/
├── .build/                 CMake 中间文件（忽略）
├── install/                cmake --install 的可运行树（产物忽略，bin 下构建和打包入口脚本除外）
├── dist/                   最终发布包（忽略）
├── cmake/                  可复用 CMake 模块
├── docs/                   产品、开发和运维文档
├── packaging/              Windows/Linux 打包脚本
├── src/
│   ├── app/                公共启动运行时、完整工具集入口及协议独立程序入口
│   ├── qml/                应用外壳、共享纯视觉组件和主题
│   ├── resources/          应用图标、翻译和编译期资源
│   ├── modules/            协议、网络、文件分析等完整产品模块
│   └── services/           跨页面设置、日志和工作区服务
├── tests/                  核心逻辑、QML 组件与必要的集成测试
└── 3rdparty/               本产品直接拥有的少量第三方依赖与许可证
```

安装器图标、清单和发布模板等非运行时资源放入 `packaging/resources/`；文档图片放入
`docs/images/` 并按主题分目录，文件名使用全小写无分隔符形式。三类资源不得混用。

`src/services/` 下每个服务（`settings`、`language`、`theme`、`communicationlog`）拥有
独立子目录和自己的 CMake 目标；`src/app/applicationlogging/` 集中存放进程日志分类、
路由策略与诊断包服务，`src/app/` 根目录只保留程序入口、应用运行时和窗口外壳。
通用设置页 `SettingsPage.qml` 由 `src/services/settings/` 维护，组合语言选择与诊断操作入口；
`src/services/language/` 负责语言服务及其类型注册。

`src/qml/` 只保存应用外壳和两个以上功能稳定复用的纯视觉类型。协议工具、网络诊断、
数据查看与转换等完整产品功能统一放入 `src/modules/`。产品导航分类不形成额外的源码
顶层目录；例如文件查看、校验和转换统一位于 `src/modules/fileanalysis/`。
功能专属 QML 页面与其 Controller、Model 放在同一目录，物理目录不要求与 QML 资源
别名一致。只有产生真实职责时才增加目录；需要跨模块复用的 C++ QML 类型形成后，再
建立对应共享目录。
网络信息功能的页面、Controller、Model 和平台信息 Provider 一起放在
`src/modules/network/info/`，网络诊断及模块共用能力保留在网络模块根目录。

应用页面由 `src/qml/AppPages.qml` 统一登记稳定页面标识、导航信息和页面组件；首页
通过页面标识导航，不维护另一套页面序号。尚未接入的功能使用对应占位页面。
原左侧导航工作区保留为 `PowerCommTools --classic`，仍加载该页面登记；`src/app/powercomm104`、
`src/app/powercomm61850`、`src/app/powercommmodbus` 和 `src/app/powercomm103` 是独立可执行程序的薄宿主。
四个宿主分别装配 `Iec104Workspace`、`Iec61850Workspace`、`ModbusWorkspace` 和 `Iec103ModeWindow`，不得复制协议页面、
Controller 或 Model。
`src/qml/ProtocolApplicationWindow.qml` 提供协议独立程序共用的窗口框架和关闭编排。
标题栏只保留文档与设置入口，设置弹窗集中外观（主题模式）、界面语言和日志诊断；
版本与路径信息放在从设置弹窗进入的独立“关于”小弹窗。主题与语言分别复用
`ThemeService`、`LanguageService`，日志目录与诊断包复用 `ApplicationLogService`，
默认入口 `PowerCommTools` 加载工作台，按产品登记选择 PowerComm104、PowerComm61850、PowerCommModbus、
PowerCommFiles 和 PowerCommNetwork 五个独立可执行程序；启用 IEC103 时另提供 PowerComm103。文件浏览和网络调试复用对应工具
页面，工作台不在进程内运行协议会话。每个工具有自己的窗口、进程和 Windows 任务栏身份，
可与工作台同时运行。重复打开由本工作台启动的工具时，只恢复该窗口；不接管从工作台外独立启动的进程。
工作台使用当前用户可访问的随机本机 IPC 端点和每次启动的短期随机令牌登记窗口，
传递窗口切回、显示偏好同步和退出协调请求，不传递连接参数或协议命令。
退出时先检查所有当前受管工具。快照检查覆盖窗口内全部会话和离线日志，包括 IEC61850
非当前 IED 和模拟服务端，独立于诊断包的收录范围。若遇到未保存快照、启动中或未响应的工具，
停止本次退出，不关闭其他工具。工具在回复检查通过前暂停新建快照，通信和日志采集继续。
工作台按本轮检查编号发送取消或关闭请求。取消、超时或断开工作台连接后恢复快照功能。
全部检查通过后，各窗口走原关闭流程，异步清理完成时仍检查未保存快照。工作台等待正常退出，不强制结束。
工作台发生异常时，独立工具不会被指定为随父窗口销毁。
独立程序因此不依赖完整工具集的设置页。主题模式列表由
`src/qml/ThemeModeList.qml` 提供，标题栏主题菜单与设置弹窗共用同一份实现。
常规协议独立程序启动时通过该外壳内的公共模式选择器展示各自可用工作端；选择器只接收入口提供的
模式元数据，不依赖具体协议模块。常规启动时必须在选择器中确认一个模式；进入工作区后模式在
本次进程内保持不变。Modbus 例外：进入后可用页签切换主站和设备模拟；切换保持模拟监听，停掉隐藏主站的自动轮询。PowerComm103 使用同一个启动模式选择器，由唯一的模式入口持有主站、装置模拟两个固定窗口。模式窗只可返回入口，不创建其他窗口；入口按角色打开或切回，工作台重复启动只恢复入口。两个模式各自独立管理串口、通信日志和单窗关闭，工作台退出先检查两端快照再正常关闭。

> 2026-09-23 变更：`src/app/powercomm104test` 独立程序已从本仓库移除，转移至独立仓库维护。原规约测试相关描述（12种过程信息、14种遥控/遥调命令等）仍保留在 `src/modules/iec104/server` 的 conformance 实现中，但不再作为独立入口构建。

协议独立程序使用 `src/resources/icons/` 下的协议专属 SVG 图标，运行时 PNG 和 Windows
ICO 从同一视觉源导出，完整工具集入口继续使用通用 `app` 图标。
IEC104 入口在应用导航中按客户端调试、模拟服务端、通信日志分析和故障排查分组；模块内
`Iec104Workspace.qml` 保持 Client/Server 页面及各自 Controller 常驻，切换子工具时保留
当前连接、点表和日志。日志分析页集中查看两端当前会话日志，故障排查页只组合 Controller
已经暴露的连接、监听、点表和通信统计状态。Server 的点表、选择、过滤与客户端会话由 C++ Model 管理。
每个 IEC104 模拟服务端窗口使用一个 `Iec104ServerController`，独占一个 Core 服务端、点表、主站会话、
模拟与通信日志。同一监听端口可接入多个主站。主窗口的诊断包按来源上限收集全部客户端连接和服务端日志，
退出检查覆盖这些日志的未保存快照。升级时按[设置兼容规则](docs/settings.md)继续使用旧列表选中的站。
独立 PowerComm104 在服务端模式下可显式新开临时服务端窗口。该操作已选择模式，启动新的独立进程，
只加载服务端页面，不再经过模式选择器。进程使用临时 INI 设置目录，独立管理监听、快照和退出，
不加入工作台的受管窗口集合。直接启动普通 PowerComm104 仍使用常规用户设置。
Server 的 `Iec104ServerSimulation` 在本模块内维护全点表遥信/遥测的随机规则与周期，
QtConcurrent 任务仅捕获值，每批最多 100 点；Controller 在 GUI 线程发布 Model，
通过 Core 异步确认更新快照后再向活动主站上送。无主站时仍更新快照，周期触发合并且不积压；
停止监听先结算模拟的在途更新，再切换 Core 监听代次。模拟生命周期独立于页面可见性，
遥信和遥测按各自配置比例随机选择互不重复的点，遥测波动幅度按量程百分比配置；
同时到期的两类点一并编排，七项模拟参数经设置服务保存，
不引入工程文件、离线事件缓存或协议实现。
Client 的 `Iec104ConnectionModel` 在客户端模块内持有多个独立 Controller，每个 Controller
继续独占一个 Core 客户端、点表 Model、遥信历史 Model、命令状态与通信日志；QML 只将当前选择绑定到原有工作区，
不因切换销毁后台连接。新建连接保留用户填写的目标地址。使用示例点表连接非环回地址前，界面要求确认。
从连接卡片导入本地点表时打开 `Iec104PointImportDialog`，异步导入由对应 Controller 编排。命令执行或预置期间
拒绝切换，移除连接要求先停止活动。命名连接列表通过统一 Settings Service 保存用户级参数及点表
路径，不引入工程根；诊断包按来源上限枚举客户端日志（优先有记录的连接，未收录项写入清单），
日志分析与排查页面跟随当前选择。
`src/modules/iec104/pointtable` 是两端共享的点表导入与快速生成模块，编入
`powercommtools_iec104pointtable`。它使用 QtConcurrent 调度 Core 的 `PointTableParser`、
`XlsxParser::parseWithDeviceList` 和 `RcdParser`，
负责 IOA 映射、容量和重复点等产品导入策略。快速生成在后台向用户应用数据目录写入 CSV，再复用同一导入流程。
Client/Server 分别应用结果，彼此不依赖。
两端共用编入该模块的 `src/resources/pointtables/iec104example.csv`。工作区首次装配时，
若两端均无历史配置，首个客户端使用环回地址并与默认服务端分别异步导入示例，保持离线。
两端各自沿用点表路径保存来源，内置资源路径表示示例，空路径表示清空。
新建客户端连接或临时服务端窗口时异步加载示例，不弹出导入窗口，也不自动连接或监听。
恢复外部文件失败时不自动加载示例。
另存示例在后台写入用户选择的 CSV，不改变当前点表。
快速生成只在从空表连接或启动流程进入时才继续联网。
IEC104 模块根 `CMakeLists.txt` 统一装配 `shared`、`pointtable`、`client` 和 `server` 子目录；
上层构建只添加 IEC104 模块入口。
`src/modules/iec104/shared` 编入 `powercommtools_iec104shared`，集中存放两端共用实现：
品质描述词（QDS）位解码、通信日志记录装配、连接与监听参数校验、设置分组持久化、Core 协议
契约（四遥类型编号与显示文本、IOA 范围与 `0x4000` 分段、CP24 时标哨兵），以及共用
QML 组件（状态药丸、错误提示、表格右键复制菜单）。四遥名称的翻译上下文固定为
`Iec104Shared`，两端共用同一份条目；通信日志记录只能经端点工厂创建，通道标识不会缺失。
表格列布局（列宽比例与隐藏列）经
`Iec104TableLayout` 单例写入统一设置，重启后由共享表头恢复；表头位于 Controls 模块，
通过页面的读写钩子接入，不直接依赖服务模块。Client/Server 页面与控制器只保留各自
场景相关的文案和字段，不重复这些规则。
解析任务仅捕获值，页面关闭不等待文件解析；GUI 线程发布模型，服务端以导入结果替换当前点表、
分批提交点值且完成前禁止启动监听。CSV 的 IOA 和 Core 识别的 Excel 绝对地址直接使用。
Excel/RCD 的相对点号按四遥分组判定，含点号 0 时按 0 基，否则按 1 基。
Excel 表头起始地址优先，未声明时使用四遥固定分段。对 Core 单独识别的无点号设备清单，
导入器按各类型有效行序生成模拟地址，在点名和导入摘要中标明来源，不将行序当作原始点号。
`Iec104PointImportResult` 通过 `baseSummary` 和各组基址信息反馈判定结果，Client/Server 的
`importMessage` 直接展示，导入界面不提供地址策略选项。
RCD 导入遥信、遥测、遥控和遥调。Client 点表保留控制定义，并把同 IOA 的遥信/遥测回读显示在
对应遥控/遥调行；累计量按 Core 的整数和 BCR 独立展示。遥信历史由客户端有界 Model 按接收
处理顺序保存，后台导出值快照；装置时标与本机处理时间保持区分。双击控制点时由 Controller
编排类型化命令的预置、直接执行、撤销和确认状态，QML 只展示覆盖式右侧抽屉。
Server 仅在点表非空时允许启动监听；页面在空点表启动时引导导入，并在成功导入后继续启动。
服务端默认把导入的单点遥控/短浮点遥调映射到同 IOA 的反馈点；用户也可在赋值窗口将命令
关联到当前点表已有的遥信/遥测。服务端控制器通过 Core 公共接口配置映射，用户配置按当前服务端设置分组和点表
文件内容摘要经设置服务保存，恢复时校验命令与反馈点的类型；文件内容变化不会自动套用旧关联。
未知控制地址由 Core 返回否定确认。Core 的结构化命令事件
提供来源会话、端点、协议阶段、类型化值和失败类别，产品层不得从描述文案反推协议状态；
收到控制命令时页面展示只读右侧抽屉，Core 更新反馈值后自动收起；未配置地址保留抽屉供日志核对。
IEC61850 Server 页面在左侧列出当前 SCD/ICD/CID 中的 IED；选中 IED 后，产品层根据
Core 解析出的 FC、CDC 和数据属性形成遥信、遥测、遥控、遥调展示模型。启动前由模块内
网络配置流程列出物理网卡及 Core 解析出的 MMS A/B 网服务地址，当前网络侧的有效地址
默认全选；平台提权助手只把所选地址作为 `/32` 辅助地址增量挂载到承载网卡，不修改现有
主地址、DHCP、网关或 DNS，并在回读成功后才把模型文件和所选 IED 过滤条件交给 Core。
管理员操作在独立的非 GUI 助手进程执行：Windows 使用校验双方进程身份的受限命名管道，
Linux 使用 `pkexec` 的标准管道；管理员侧在修改前保存仅管理员可写的易失恢复记录，崩溃后
的下一次网络操作先恢复遗留地址。恢复记录同时保存所有者进程身份：记录属于其它仍在运行的
实例时拒绝接管并提示用户先在该实例中清理，避免删除对方正在使用的服务地址；接管结果只上报
本次请求实际变更的地址，不把恢复阶段删除的历史地址计入本次变更。恢复记录按接口序号定位
承载网卡，序号变化但系统名仍在时按系统名重新定位；网卡已不存在时清除记录后继续操作，
避免遗留记录同时挡住配置与清理。选择保留辅助 IP 且配置
成功后清除恢复记录，避免后续操作
删除用户明确保留的地址；配置失败或启用停止清理时继续保留恢复信息。Controller 通过后台
任务串联应用、失败回滚、服务启动、可选停止清理及应用退出等待，QML 不执行系统命令。
恢复记录归属 GUI 主进程而非短生命周期助手；部分回滚失败保留剩余地址。服务使用加载时
的不可变工程快照，点表通过 Core 的有界异步读取分批刷新，GUI 不等待同步 readData。
服务运行期间持续回读承载网卡和服务
地址，并可以在本次已启动的 IED 间切换展示；模拟值和带 IED/AccessPoint 身份的客户端写入
通过 Core 精确接口关联。点表行以 AccessPoint、MMS 域与引用三元组标识，共享点表 Model 按
该三元组回填，同名引用不再依赖单一字段区分，协议事件和原始帧适配到统一通信日志。
IEC61850 入口由模块内 `Iec61850Workspace.qml` 组合 Client/Server 标签页。Client 会话管理器
最多允许 10 个同时连接或正在连接的 IED，每个会话以独立 Controller 接入 Core 的 Qt 6
`IEC61850Client`，分别持有连接、点表、报告、控制状态和通信日志；工程模型在会话间复用，
点击工程 IED 只切换展示，通过连接按钮建立当前 IED 的连接；切换不关闭其他会话，
控制操作或预置未结束时拒绝切换，更换工程模型前必须断开所有会话。
未加载工程模型时可直接连接远端 IED，关闭工作区时逐个断开。Controller 负责关联、在线模型枚举、顺序读写、控制、
报告订阅和通信日志适配；点表与报告列表由 C++ Model 持有。主工作区按遥信、遥测、遥控、
遥调分类，报告订阅作为独立入口。Client 默认导航以 IED 为最小节点，选中 IED 后切换其
全部四遥和报告信息；LD/LN/DO/DA 协议层级只在辅助的完整模型对话框中展开，不占用日常
调试主流程。SCD/ICD/CID 提供可靠的 IED 名称、点描述、CDC 和基本类型，MMS 在线枚举负责
确认远端模型并更新运行值；没有工程模型时允许直接连接并在线浏览，但协议未提供的描述和
CDC 显示为 `—`，不得根据对象引用伪造业务描述。点表与报告控制块的 MMS 域名统一按
`LDevice@ldName`（缺省回退 IED 名 + inst）推导；同一 IED 的多个 AccessPoint 复用同一逻辑
设备时只保留一条点。模型一致性判定只比较本次关联到的逻辑设备域，AccessPoint 子集不作为
“连接到了其它设备”的依据。遥控确认对话框展示的控制值编码、控制模式和控制来源由 Controller
按同一套判定给出，页面不得另行推导实际下发的命令参数。Client 的远端地址、端口、出口网卡和
自动刷新开关经统一设置服务持久化，页面不写死默认值；出口网卡列表按需重新枚举。点表只展开
当前选择的 SCL AccessPoint（A/B 网只是同一访问点的不同服务地址），可选地址来自 SCL
`Communication` 节，避免把其它访问点的逻辑设备当成同一台装置；批量读取单次上限 512 点，
手动超出部分由过滤缩小范围后读取，自动刷新则分轮覆盖全部可见点。每次重连从完整工程
基线核验，浏览失败或未完成时拒绝修改操作；遥控提交检查确认快照及上下文版本。关闭自动
刷新时对已发现的可读点进行空闲健康探测，请求超时断开关联。重连由用户发起；订阅可由用户选择在
重连核验成功后恢复。报告启用成功后关闭当前会话的自动刷新并保存开关设置，手动读取不受影响。
读取状态和本地接收时间不冒充装置 q/t。通信事件与完整诊断帧使用统一日志分类；RX 在 Core
确认响应/报告后回填操作编号，服务端原始观察点没有 association 身份时不得猜测。
IEC61850 模块内部按 `common/`、`client/`、`server/` 分目录维护，共享 IED/点表模型、
SCL 到四遥分类规则和复用 QML 组件位于 `common/`；Client 与 Server 的 Controller、页面和
专属适配器分别位于对应目录，模块根目录只保留工作区入口与构建清单。
Modbus 入口位于 `src/modules/modbus/`，由 `ModbusWorkspace.qml` 组合 TCP 主站、RTU 主站
和 TCP 设备模拟。TCP 主站使用 `PowerComm::Modbus::TcpClient`；RTU 使用模块内串口适配器，
负责端口枚举、参数配置与异步原始字节收发。两个主站复用显式地址格式和寄存器解析规则；
请求模板由统一设置服务持久化，实际帧仍经 Core 编解码、分帧及校验。自动轮询限读，
手动发写请求前在页面上核对有效目标、偏移和写入值。未收到真实响应时响应区保持空态。

设备模拟复用 Core `TcpServer` 监听本机回环；模拟数据表和模板独立于真实设备，
不从模拟端转发请求。模拟写入仅在明确开启后修改本地模拟值。

## 4. QML 与 C++ 边界

- QML 负责布局、视觉状态、输入和轻量交互。
- ViewModel/Controller 暴露小而稳定的属性、命令和信号。
- Service 管理配置、日志、文件和跨页面生命周期；用户级轻量设置的分组、版本与迁移契约见
  [设置持久化](docs/settings.md)。
- `src/services/language` 管理进程级翻译器及统一语言设置；QML 宿主在创建页面前
  初始化语言服务，切换时重新求值翻译绑定，保留页面、模型和协议连接。C++ 展示状态
  通过 `LanguageChange` 通知更新，不以翻译后的文本驱动业务。翻译范围与资源维护见
  [界面语言与翻译](docs/internationalization.md)。
- `src/services/communicationlog` 提供跨协议复用的通信事件/报文 QML 面板、展示模型、
  批量缓冲和导出编排；它只接收协议模块适配后的记录，不访问协议栈，也不解析协议字节。
  本产品 JSON/JSONL 存档的读取与独立离线会话也由该服务负责：后台解析文件，成功后在 GUI
  线程整体发布 C++ Model，失败保留已有文档；离线会话不访问协议、不替换在线日志，也不重新解析 APDU。
- `src/app/applicationlogging` 保存 PowerCommTools 的进程日志分类与路由策略；应用入口在创建
  QML Engine 前安装平台 `LogManager`，并保证它晚于 QML Engine 和协议日志生产者析构。
  进程日志与通信日志职责互补：前者提供运行诊断持久化，后者保留会话筛选、事件/报文关联、
  结构化详情和当前页面缓存。应用级服务负责历史日志清理、打开全局日志目录和导出诊断包；
  当前尚未把普通进程日志接入 QML 日志窗口。
- 网络诊断控制器在通过参数校验后创建一次检测批次，逐条结果归入同一编号；
  首页默认显示当前批次和摘要，历史可按批次展开。Ping 的应答和检测失败分别计数，不把 DNS、权限等失败当作丢包；
  TCP 结果只表示连接状态。已连接套接字的本地端点属于实测值，地址归属网卡不等于已验证物理出口。
  IPv4 路由与 ARP 查询使用本机只读快照；ARP 按同一出口匹配直连目标或下一跳，不主动探测；
  带入目标和源地址不会启动检测。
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

> 2026-09-23 架构清理：`CMakeLists.txt` 已移除 `../powercommfoundation`、`../powercommcore`、`third_party/libredwg/source` 等历史路径的兼容迁移逻辑，改为直接默认 `../powercommframework`、`foundation`、`core`、`3rdparty/libredwg`。旧缓存需 clean configure。Qt 本地便利路径 `C:/Qt/6.10.3/msvc2022_64` 保留但计划迁移到 `CMakePresets.json`。

> 架构守护：`tests/architecture` 新增 `architecturetest`，检查 (1) `src/` 不直接 `#include <lib60870/...>` / `<libiec61850/...>`，必须经 `PowerCommCore`；(2) Core 不反向依赖 Tools；(3) `src/qml/components` 保持纯视觉，不含协议逻辑；(4) 无硬编码绝对开发机路径。已在 `.build/architecturetests` 验证通过。

应用日志策略、设置、通信日志、IEC104 Client/Server、IEC61850 Client/Server、网络工具、文件解析、Modbus TCP/RTU 调试和可选 IEC103 串口诊断的 C++ 实现分别编入
`powercommtools_applicationlogging`、`powercommtools_settings`、`powercommtools_communicationlog`、`powercommtools_iec104client`、
`powercommtools_iec104server`、`powercommtools_iec61850client`、`powercommtools_iec61850server`、`powercommtools_network` 和
`powercommtools_fileanalysis`、`powercommtools_modbus`、`powercommtools_iec103` 静态库。IEC61850 两端共享的
IED/点表模型及展示映射编入 `powercommtools_iec61850common`，供 Client 与 Server 库复用。模块在自己的 CMake 目标中
声明头文件与依赖，IEC104 和网络模块使用设置服务，产品模块之间没有直接链接依赖。
应用与测试链接相同的模块实现，不重复编译模块源码。
`powercommtools_applicationlogging` 链接 `PowerComm::Logging`；配置时优先使用
`POWERCOMM_FOUNDATION_SOURCE_DIR` 指向的源码树，缺失时消费已安装的
PowerCommFoundation Logging 组件。PowerCommCore 只产生 Qt 分类日志，不依赖基础日志运行时。
PowerCommFramework 配置默认通过 `POWERCOMM_FRAMEWORK_SOURCE_DIR` 消费同级
`powercommframework` 源码树；Core 与 Foundation 仍可分别通过 `POWERCOMMCORE_SOURCE_DIR`、
`POWERCOMM_FOUNDATION_SOURCE_DIR` 单独覆盖。对应源码树不存在时，分别消费已安装的
`PowerCommFoundation` 和 `PowerCommCore` 包。
`powercommtools_language` 链接设置服务与 QtCore，使用 LinguistTools 将 `.ts` 编译为
嵌入式 `.qm` 资源；QML 注册仍由宿主负责，语言库不依赖具体协议模块。
IEC104 Server 通过 Core 公共会话接口管理监听、STARTDT 状态、定向上送、响应策略和
按会话关联的结构化命令事件，
复用设置服务与通信日志服务；不依赖 Client 实现。Client 同样通过独立的通信日志 Controller
接入共享面板，按连接尝试隔离会话并记录真实收发 APDU。协议操作留在 Core 私有工作线程。

QML 按依赖边界拆成静态模块：`PowerComm.Controls` 承载主题、稳定复用控件和通用占位页，
主题色板集中于 Controls 的 `Theme` 单例，提供标准（科技蓝）、浅色、深色三套色板和统一
语义色 token；模式持久化由 `PowerComm.Services` 的 `ThemeService` 负责，窗口外壳在启动与
切换时同步两者，避免 Controls 反向依赖 Services。`PowerComm.Services` 承载语言、主题模式、
设置与通信日志页面及 QML 类型，`PowerComm.AppSupport` 承载协议独立程序共用的窗口外壳、
主题与界面语言入口和应用级服务，`PowerComm.IEC104` 与
`PowerComm.IEC61850` 分别承载对应协议的工作区、页面和 QML 类型，`PowerComm.Modbus`
承载 Modbus TCP/RTU 主站和 TCP 设备模拟工作区、页面和 QML 类型。`PowerComm.Iec103` 承载串口主站、测试装置模拟和共用串口工具栏。`PowerComm.FileAnalysis` 承载文件分析工作区
及其 QML 类型，供完整工具集和独立 PowerComm61850 复用；完整工具集专属的首页、导航登记和网络页面
继续由 `PowerCommTools` 承载。模块间使用 QML
`IMPORTS` 声明导入关系，不通过链接无关模块形成隐式依赖。

各模块的 `*qmltypes.h` 用 `QML_FOREIGN` 登记库内类型，库通过 `qt_extract_metatypes`
提供类型元数据。`powercommtools` 链接全部 QML 模块并加载 `PowerCommTools` 根组件；
`powercomm104` 只链接公共 Controls、Services、AppSupport 和 IEC104 QML 模块，
`powercomm61850` 对应链接公共模块、IEC61850 和文件分析 QML 模块，启动时可选择客户端、服务端或文件查看，文件选择器限定 SCD、ICD、CID 和 SSD；`powercommmodbus` 对应链接公共模块与
Modbus QML 模块，`powercomm103` 链接公共模块和 IEC103 QML 模块。协议独立程序只负责装配根页面或工作区，不链接完整工具集 QML 模块，也不复制
页面、Controller 或 Model。
注册声明不混入业务类，应用入口只负责装配根页面及链接模块。源码和 QML 清单由所属模块或
服务维护，宿主只消费所属 QML 插件目标，不直接枚举其他目录中的实现文件。

完整工具集和 IEC61850 独立宿主的 QML 构建产物分别位于各自二进制目录的
`qmlmodules/PowerCommTools` 和 `qmlmodules/PowerComm61850`；Linux 上两者的
可执行文件输出到各自二进制目录的 `bin/`。新路径避开旧可执行文件和旧 QML 目录，
支持直接增量配置与编译；安装布局不受影响。

公共 GUI 启动、语言初始化和进程日志生命周期编入 `powercommtools_applicationruntime`；
工作台及独立工具使用相同组织名但不同应用名，因此默认拥有彼此隔离的 `QSettings` 与用户日志目录。
从工作台启动时，子程序隐藏本地主题项；初始主题随启动环境传入，并在已认证的本机
工作台连接上接收当前值和后续切换。套件主题仅在工作台持久化；脱离工作台独立启动时，
工具仍使用自己的配置，不被上次联动覆盖。语言和日志配置保持独立。

```text
源码 ──cmake configure/build──> .build/<preset>/
     ──cmake install──────────> install/<preset>/
     ──packaging──────────────> dist/PowerCommTools_<version>/ 或压缩包
```

打包只消费已安装的 Release 树，不从编译中间目录任意抓取文件。Windows 使用
`windeployqt --qmldir` 收集 Qt/QML 运行时；完整工具集发布为目录 ZIP，PowerComm104
还提供基于同一安装树的单文件自解压交付，包内只包含该独立入口的运行时依赖。Linux CI 只发布
`PowerCommTools_<版本>.run`，包含工作台、104、61850、Modbus、103、文件浏览、网络调试、
LibreDWG 转换器及共用的 Qt、QML 和非系统依赖。整包保留在 GitLab 并上传到 Nextcloud 的“测试工具”根目录。
Windows 单文件 PowerComm104 和工具集由自解压器向入口传入 `--self-extracting`。
该入口和包含 PowerComm104 的 Linux `.run` 启动脚本在解压目录提供 `powercomm-detached.pids`，
供 PowerComm104 登记从本目录新开的临时服务端进程。主窗口退出并释放协议资源后，启动程序只等待
本次解压目录内仍在运行的已登记进程，最后再清理运行时文件。普通安装目录不需要这个文件。
系统基础库及图形驱动由目标环境提供，跨发行版运行需要验证。
Linux 本地 `install/bin/build.sh` 使用独立的 `.build/linux-local-release/` 构建目录，安装到
`install/`，完整套件的六个入口位于 `install/bin/`；预设构建仍安装到 `install/<preset>/`。
本地构建脚本 `build.sh` 和 `build.bat` 以及 Windows 单文件打包入口
`packagewindows.bat`、`packagewindowsrelease.bat`、`package104windows.bat`、`package61850windows.bat` 保留在 `install/bin/`；
新工作台单文件入口要求主程序与六个子程序同包。打包实现仍由
`packaging/` 维护，生成的单文件也放在 `install/bin/`。

## 6. 当前演进顺序

1. 应用外壳、导航、主题、国际化、设置和统一日志已经形成；
2. IEC104 与 IEC61850 Client/Server 调试工具已在 Qt 6 边界内接入 Core；
3. 当前继续完善各协议调试模块、公共交互和可重复自动测试；
4. 若产品范围扩展到持久工程或跨协议运行，先形成独立需求和资源所有权设计，再引入相应公共能力。
