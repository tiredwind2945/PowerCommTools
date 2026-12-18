# Design QA

[English](designqa.md) · **简体中文**

## 验收上下文

- 视觉真值：
  - SCD：`docs/design/fileanalysisprototype.png`
  - RCD：`外部视觉参考（未纳入仓库）`
  - 主站点表：`外部视觉参考（未纳入仓库）`
  - CIM/E：`外部视觉参考（未纳入仓库）`
- 实现入口：`src/modules/fileanalysis/FileAnalysisPage.qml`
- 实现截图：`.build/<preset>/tests/fileanalysis/visualqa/*-implementation.png`
- 全页并排证据：`.build/<preset>/tests/fileanalysis/visualqa/*-comparison.png`
- 右侧详情与标签局部证据：`.build/<preset>/tests/fileanalysis/visualqa/*-focused.png`
- 视口与像素：原型和实现均为 1600 × 1000；CSS/逻辑尺寸 1600 × 1000；设备缩放 1；未做密度换算。
- 状态：每类均打开一份由对应 PowerCommCore 解析器读取的有效最小样例，默认选中首个分类与首条记录。
- 状态差异：原型使用数百条演示数据，实现证据使用 1–3 条专项测试数据，因此只比较布局、层级、样式和控件状态，不把空白区域或记录数量差异判为设计漂移。

## Findings

- 无剩余 P0/P1/P2 问题。
- [P3] 原型的演示数据密度更高
  - 位置：四类浏览页的中心表格和左侧分类计数。
  - 证据：原型包含数百条记录，实现截图只使用可重复的最小 Core 解析样例。
  - 影响：不影响浏览结构、字号和交互验证，但不能从当前截图判断万级数据下的视觉密度。
  - 后续：拥有正式工程样例后补做大数据滚动与长文本截断核验。

## 必查表面

- 字体与层级：Windows 测试字体固定为 Microsoft YaHei；正文、表头与详情标签已提高到 13–14 px，标题 17–22 px；长文件名和字段值使用中间省略或尾部省略。
- 间距与布局：四页均保留顶部操作区、左侧导航、中心数据区和右侧详情区；1600 × 1000 下无持久控件溢出，卡片间距和圆角与原型使用同一蓝白视觉体系。
- 色彩与令牌：沿用项目 `Theme` 的背景、边框、主蓝、成功绿、告警橙和错误红；对比度满足正常桌面阅读。
- 图像与图标：没有位图内容；使用项目已有 Tabler 路径图标和 Windows 图标资源，没有使用 emoji、占位图或临时 SVG。
- 文案与内容：RCD、主站点表、CIM/E 的分类、字段名、详情和诊断均来自真实 Core 结果；未在产品层伪造点记录。

## 比较历史

### 迭代 1

- [P2] SCD 的“关联信息”“文件信息”以及新浏览页详情标签字号偏小。
- [P2] 新浏览页存在只显示但不可操作的“更多筛选”按钮。
- 修复：相关小字号统一提高到 13–14 px，SCD 右栏增宽并提高关联卡片高度；状态下拉接入 Controller 过滤，按钮改为可用的“重置筛选”。

### 迭代 2

- 证据：最终 `*-comparison.png` 与 `*-focused.png`。
- 结果：四类页面的主要区域、文本层级、蓝白令牌和详情可读性与原型方向一致；状态筛选、重置、搜索、分类切换和行选择均可操作，RCD 与 CIM/E 的来源视图可切换；无剩余 P0/P1/P2。

### 迭代 3

- [P2] 三个结构化浏览页右侧详情栏默认占用偏多；SCD 数据对象表文字偏小；SCD 中间上下区不能调整；校验摘要的回退省略号图标不够明确。
- 修复：结构化浏览页右栏默认设为 280 px 最小宽度；SCD 表头和单元格提高到 13 px，并把中间区域改为纵向 SplitView；诊断项改用正式圆形告警图标。
- 证据：重新生成的最终 `*-implementation.png`、`*-comparison.png` 与实际横向/纵向鼠标拖拽测试。

### 迭代 4

- [P2] 数据表列宽不能按内容手动调整；顶部解析状态栏的“关闭”按钮高度超出容器。
- 修复：RCD、主站点表、CIM/E 共用表格启用原生列宽拖拽，SCD 数据对象表增加稳定的表头分隔线拖拽层；“关闭”按钮固定为 28 px 高并垂直居中。
- 证据：专项测试通过真实鼠标事件分别拖宽结构化表格和 SCD 表格首列；最终四类 `*-implementation.png` 中关闭按钮均完整收纳在状态栏内。

### 迭代 5

- [P3] 左侧导航栏默认宽度仍高于允许的最小宽度。
- 修复：RCD、主站点表、CIM/E 的左栏默认设为 220 px，SCD 模型树默认设为 240 px，均保持可向右拖宽。
- 证据：专项测试分别断言结构化浏览页与 SCD 页左栏以最小宽度启动，并继续执行横向拖拽验证。

### 迭代 6

- [P3] 顶部标题区层级偏弱，图标、标题、能力范围和操作区之间缺少清晰的视觉组织。
- 修复：为文件解析页启用浅蓝渐变标题卡片，放大图标与主标题，增加支持格式徽标，并统一右侧操作按钮的垂直对齐；其他页面继续使用原有紧凑标题样式。

### 迭代 7

- [P2] 文件校验只有摘要消息，无法查看、筛选和定位具体问题；未实现的功能标签占用空间并形成误导。
- 修复：移除文件解析页的占位功能标签，增加统一校验问题侧栏，展示错误/警告/提示统计、规则描述、对象和修复建议；支持级别及关键字筛选，并从问题定位回 SCD 模型树或结构化数据记录。
- 证据：`validation-implementation.png`，以及覆盖 RCD 重复 IOA、SCD 缺失 AccessPoint、面板打开和定位返回的专项测试。

### 迭代 8

- [P1] 单文件工作区会在打开下一份工程文件时丢失当前浏览位置，不利于 SCD、RCD、CIM/E 与主站点表交叉核对。
- 修复：增加模块内多文件标签工作区；初始保留一个空标签，打开不同文件时创建独立会话，同路径文件直接切回已有标签。每个标签独立保存模型、筛选、选中位置和校验状态，支持关闭、横向滚动以及 `Ctrl+T`、`Ctrl+W`、`Ctrl+Tab` 快捷键；状态信息栏的关闭按钮只收起消息，文件统一由标签叉号关闭。
- 证据：`multi-document-tabs.png`，以及覆盖空标签复用、双文件加载、同路径去重、标签切换和最后标签重置的专项测试。

### 迭代 9

- [P3] 主站点表的“字段映射”与中间表格信息重复；四类浏览页在需要更宽表格时不能快速收起右栏。
- 修复：移除主站点表“字段映射”面板，右栏只保留记录详情和校验摘要；SCD、RCD、主站点表和 CIM/E 均在“重置筛选”右侧提供右栏显隐按钮。

## 实现检查清单

- [x] 四类文件按后缀路由到对应浏览器。
- [x] RCD、CIM/E、XLS/XLSX 解析在后台调用 PowerCommCore。
- [x] 分类导航、搜索、状态筛选、重置、行选择、右栏显隐、三栏拖拽及数据表列宽拖拽可用；RCD 与 CIM/E 支持详情/来源切换。
- [x] 1600 × 1000 离屏渲染并生成同尺寸截图。
- [x] QML 页面创建与渲染无运行期警告。
- [x] 全页与重点详情区完成并排对比。

final result: passed

---

# Modbus RTU 调试原型 Design QA

日期：2026-09-10

## 对照上下文

- 视觉真值：`外部视觉参考（未纳入仓库）`。
- 实现入口：`src/modules/modbus/ModbusRtuPage.qml`。
- 实现截图：`.build/architecturetestsqt610/tests/modbus-rtu-prototype.png`。
- 全页并排证据：`.build/architecturetestsqt610/tests/modbus-rtu-design-comparison.png`。
- 工作区局部证据：`.build/architecturetestsqt610/tests/modbus-rtu-design-comparison-focus.png`。
- 视口：Qt Quick 原生窗口 1440 × 1024，设备缩放 1。
- 像素与归一化：视觉真值为 1487 × 1058，实现为 1440 × 1024；对照时将视觉真值按相同比例高质量缩放为 1440 × 1024，没有裁切，实现截图未缩放。
- 状态：测试环境无可用串口时默认显示“串口未连接”；选中“读取三相电压”、选中地址 40003、自动轮询开启，日志保留三组确定性请求/响应样例。

## Findings

- 无剩余 P0/P1/P2 问题。
- [P3] 实现表格密度比生成稿略紧凑。
  - 证据：生成稿的响应表行高略大；实现使用项目 `Theme.tableRowHeight` 的 36 px 行高和现有小号数据字体。
  - 结论：这是对 IEC104/IEC61850 现有视觉令牌的有意遵循，不影响层级、可读性或操作。
- [P3] 已连接时串口参数使用禁用态。
  - 证据：生成稿输入颜色更接近可编辑态；实现与现有客户端页面一致，在连接期间锁定串口参数。
  - 结论：这是安全交互约束，断开串口后控件恢复可编辑。

## 必查表面

- 字体与层级：实现使用测试环境的 Microsoft YaHei；标题、分区标题、正文、表头和辅助文案映射到现有 Theme 字号，长请求名和表格内容使用省略，不存在裁切或错误换行。
- 间距与布局：顶部串口栏、请求列表、响应表、详情检查器和底部通信日志的顺序与三列比例匹配视觉真值；1440 × 1024 下无重叠、隐藏的持久操作或不可达区域。
- 色彩与令牌：背景、边框、主蓝、浅蓝选中态、成功绿、禁用色和圆角均来自现有 Theme；发送/接收和正常状态同时保留文字，不只依赖颜色。
- 图像与图标：视觉真值没有照片或插画；实现复用项目现有 Tabler/Segoe 图标组件，没有新建占位图、临时 SVG 或代码绘制资产。
- 文案与内容：串口、功能码、寄存器地址、工程值、轮询策略及 Modbus RTU 报文样例语义一致；原型性质和 PowerCommCore 接入边界已在专题文档中说明。
- 交互状态：专项用例验证请求搜索、请求选择、无连接发送提示、日志记录、连接/断开和发送按钮禁用状态；QML 装载没有运行时错误。

## 比较历史

- 迭代 1：首张实现截图比视觉真值多一条初始“串口已连接”事件，日志事件数为 7 而不是 6；移除仅用于填充的初始事件后重新构建、截图和并排对照。
- 迭代 2：事件与报文均为 6 条，工作区比例、选中态、状态文案和日志密度匹配；未发现新的 P0/P1/P2 问题。

## 验证结果

- Qt QML 缓存编译（`powercommtools`/`applicationnavigationtest`）：通过。
- `applicationnavigationtest modbusRtuPrototypeLayout`：通过。
- `ctest --test-dir .build/architecturetestsqt610 -C Debug -R '^applicationnavigation$' --output-on-failure`：1/1 通过，0 失败，0 跳过。
- `cmake --build .build/architecturetestsqt610 --target powercommtools --config Debug -j 6`：通过。
- `ctest --test-dir .build/languagetestsqt610 -C Debug -R '^languageservice$' --output-on-failure`：1/1 通过，0 失败，0 跳过；两份目录均生成 1525 条完成翻译。

final result: passed

---

# IEC 61850 Server 列筛选表头 Design QA

日期：2026-09-08

## 视觉证据

- 交互参考：`外部视觉参考（未纳入仓库）`。
- 正式实现：`.build/iec61850-network-tests/iec61850-workspace.png`。
- 表格区域并排对照：`.build/iec61850-network-tests/iec61850-server-header-filter-comparison.png`。
- 参考图用于确认“列标题下方逐列筛选”的交互结构；颜色、字体和列内容继续使用 PowerCommTools 既有蓝白主题与 IEC 61850 字段。

## 核验结论

- 服务端原有统一搜索框已移除；名称、引用路径、FC、数据类型、当前值、品质、更新时间和属性八列表头下均有独立筛选框。
- 筛选框与对应数据列严格对齐，窄列仍可完整显示“过滤”提示；标题、输入框和数据行之间无裁切、重叠或异常留白。
- 多列条件按“并且”组合，匹配不区分大小写；当前值筛选同时覆盖单位，属性筛选使用界面实际显示的“模拟可改/客户端请求”。
- 遥信、遥测、遥控、遥调共用同一双层表头，页签切换和模拟值编辑行为保持不变。
- 未发现新的 P0、P1 或 P2 问题。

final result: passed

---

# IEC 61850 Server 无边框表头 Design QA

日期：2026-09-09

## 视觉证据

- 调整前：`外部视觉参考（未纳入仓库）`。
- 调整后：`.build/iec61850-network-tests/iec61850-workspace.png`。
- 同区域并排对照：`.build/iec61850-network-tests/iec61850-server-borderless-header-comparison.png`。

## 核验结论

- 四遥 Tab 的单项描边已移除，保留浅色选中背景和底部蓝色选中指示线。
- 八个列筛选框的描边已移除，默认使用浅底色，悬停与键盘聚焦使用更明显的主题底色反馈。
- 表头、筛选行和数据行仍保持列对齐，没有裁切、重叠或交互区域丢失。
- 改动仅应用于 IEC 61850 Server 四遥页；其他页面继续保持原有 Tab 样式。
- 未发现新的 P0、P1 或 P2 问题。

final result: passed

---

# IEC 61850 Server/Client 四遥内容结构一致性 Design QA

日期：2026-09-09

## 视觉证据

- 客户端目标结构：`外部视觉参考（未纳入仓库）`。
- 服务端调整前：`外部视觉参考（未纳入仓库）`。
- 服务端调整后：`.build/iec61850-network-tests/iec61850-workspace.png`。
- 客户端目标与服务端实现并排对照：`.build/iec61850-network-tests/iec61850-server-client-tab-layout-comparison.png`。

## 核验结论

- 服务端四遥 Tab 已与客户端一样脱离内容卡片，Tab 与卡片之间采用相同的 7 px 间距。
- 服务端内容卡片新增“当前 IED · 当前四遥类型 · 可见项数”标题栏，层级、字号、字重和内边距与客户端一致。
- 表头和数据列表完整收纳在独立圆角卡片内；底部状态栏继续保留服务端模拟语义。
- 按用户上一轮要求，服务端仍使用逐列表头筛选，不恢复客户端的单一搜索框和 CDC 下拉框。
- 未发现新的 P0、P1 或 P2 问题。

final result: passed

---

# IEC 61850 Client 正式页面 Design QA

日期：2026-09-08

## 视觉证据

- 参考原型：`.build/iec61850-network-tests/tests/iec61850-client-prototype.png`。
- 正式实现：`.build/iec61850-network-tests/tests/iec61850-client-page.png`。
- 全页面对照：`.build/iec61850-network-tests/tests/iec61850-client-final-compare.png`。
- 表格聚焦对照：`.build/iec61850-network-tests/tests/iec61850-client-table-compare.png`。
- 参考与实现均为 1360 × 930、密度 1 的 Qt Quick 原生窗口。两者均处于已连接、首个 IED、遥信页签状态；正式实现展示真实测试 SCL 和通信数据，因此点数与原型模拟数据不同。

## 核验结论

- 左侧保持“分组 → IED”两级结构，IED 是默认导航的最小叶节点；完整 LD/LN/DO/DA 层级保留在“查看完整模型”弹窗中。
- 中间表格第一列为“描述”，第二列为“对象引用”，随后依次为 FC、CDC、当前值、质量和更新时间；聚焦截图确认列顺序、表头和内容均完整可见。
- 遥信、遥测、遥控、遥调和报告订阅五个工作面均使用当前 IED 的真实模型数据，切换 IED 时地址、计数和内容同步更新。
- 控制、设点、报告和底部通信日志已接入 PowerCommCore IEC 61850 Client，不保留原型模拟操作或模拟报文。

## 发现与修复

- 首轮正式截图发现 IED 叶节点为空（P1）：原因是 QML 树节点继续按数组下标读取，而正式控制器返回命名字段。已统一改为 `depth`、`label`、`expanded`、`icon` 字段并复测通过。
- 未发现剩余 P0、P1 或 P2 视觉与交互问题。
- P3：高 DPI、Linux 字体栅格化和真实站端超大模型压力未纳入本轮视觉核验。

final result: passed

---

# IEC 61850 Client 正式页面 Design QA

日期：2026-09-08

**比较目标**

- 视觉真值：`.build/iec61850-network-tests/tests/iec61850-client-prototype.png`，1360 × 930 px。
- 正式实现：`.build/iec61850-network-tests/tests/iec61850-client-page.png`，1360 × 930 px。
- 全页并排证据：`.build/iec61850-network-tests/tests/iec61850-client-final-compare.png`，2720 × 930 px。
- 点表重点证据：`.build/iec61850-network-tests/tests/iec61850-client-table-compare.png`，1524 × 488 px。
- 视口、CSS 与密度：两张图均来自 1360 × 930 Qt Quick 窗口，设备缩放 1；不是网页，不涉及 CSS 或浏览器外壳，也不需要密度归一化。
- 状态：两侧均为已关联、选中首个 IED、遥信分类。原型使用四条固定示例，正式页连接本机 libiec61850 测试服务并读取 SCL 中的十二个遥信点；数据量差异是从原型到真实模型的预期变化。

**全页比较证据**

- 正式页保留原型的标题、单行连接栏、IED 叶子列表、四遥/报告分页、主点表、右侧详情和底部双栏通信日志，主要区域比例和层级没有漂移。
- 连接状态、表格选中态、主按钮、边框、圆角、字号与间距继续复用项目 Theme 和现有控件；真实数据增加后通过列表滚动承载，没有挤压固定操作区。
- 左树仍以 IED 为最小节点；LD/LN/DO/DA 只在辅助模型对话框呈现。

**重点区域比较证据**

- 点表并排图确认新增“描述”第一列，对象引用移动到第二列；FC、CDC、当前值、质量、更新时间顺序保持稳定。
- 描述、CDC、基本类型来自 SCD/ICD/CID，运行值和质量来自 MMS 读响应；在线浏览缺少工程模型时以 `—` 呈现未知元数据，没有根据引用伪造描述。
- 遥控、遥调和报告截图分别验证真实点选择、二次确认、写入/控制入口和 RCB 状态模型；通信日志显示本次关联、枚举和读取产生的真实事件与原始帧。
- 本页没有照片、插画或品牌位图；图标继续使用项目既有图标体系，无占位图、表情或自制图形替代。

**必查表面**

- 字体与排版：标题、表头、正文及等宽引用保持原型层级；七列表头和长引用使用省略与滚动，未发生重叠或裁切关键操作。
- 间距与布局：外边距、面板间距、工具栏高度、左/中/右比例和底部日志高度与原型一致；新增列通过重新分配列宽完成，没有扩大主区域。
- 颜色与令牌：浅蓝表头、蓝色选中、绿色良好/在线、灰色未读取及边框均沿用 Theme 语义色，状态同时有文字，不只依赖颜色。
- 图像与资产：无新增栅格资产；既有图标清晰且尺寸一致。
- 文案与内容：移除“原型”提示和固定 IED1/示例值；状态、计数、描述、引用和日志均由 Controller/Model 提供。

**发现与修复历史**

1. 首轮正式实现截图中，左侧 IED 行只显示空白图标和空白文字（P1）；原因是 C++ `QVariantList` 行数据与原型 JS 数组的委托访问方式不一致。
2. 将树行契约改为具名字段 `depth/label/expanded/icon`，并让委托显式绑定这些字段。
3. 复测截图显示 PL2201、PT2201、BCU2201 名称和地址完整显示；未发现剩余 P0/P1/P2。

**验证**

- `iec61850clientcontroller`：4 passed、0 failed、0 skipped；覆盖非法端点、真实 TCP/COTP/ACSE/MMS 关联、在线模型枚举、四遥分类、单点读取和无工程描述回退。
- `applicationnavigation`：7 passed、0 failed、0 skipped；覆盖 SCL 描述位于点模型首要角色、三 IED 切换、四遥分页、完整模型、真实本机 Client/Server 关联、读值、遥控/遥调确认入口、报告列表与页面截图。
- Qt Quick 离屏运行无 QML warning；原生页面没有浏览器控制台。

**后续 P3**

- 高 DPI、Linux 字体栅格化与真实站端大模型压力尚未纳入本轮视觉核验，不影响当前 1360 × 930 Windows 基线。

final result: passed
---

# CommunicationLogPanel 第 3 版还原核验

日期：2026-09-08

上一轮将“保留双栏联动”当作视觉还原通过，结论不准确，现撤回该结论。此次以用户选定的第 3 张图校正展开界面，紧凑布局单独适配。

final result: passed

此结果限于下述结构、样式及行为检查，不表示位图逐像素一致。

## 视觉证据

- 原型：[选定第 3 图](images/communicationlog/reference.png)，1774 × 887。
- 实现：[展开](images/communicationlog/linked.png)，1440 × 720；[紧凑](images/communicationlog/compact.png)，1100 × 260。
- 原型按相同纵横比映射到 1440 × 720（缩放约 0.8117），实现截图为 Qt 逻辑像素、密度 1；无 CSS 或浏览器外壳。比较时在同一图片检查输入中打开原型与实现，比较顶部、双栏和详情等对应区域。
- 状态：八条可见事件、倒数第二条事件选中、三条关联报文、第三条报文选中、摘要页签打开。测试数据数量、时间和协议说明不用于证明真实协议通信。

## 迭代与修复

- P1 顶部结构：撤销两套常驻搜索和散落操作，恢复通信对象、统一搜索、统一导出；低频操作集中在顶部更多菜单。
- P1 文字层级：展开标题 24px、分栏标题 16px、正文 15px；测试宿主加载中文常规与粗体字体，避免把缺失粗体误判为生产样式。
- P1 分栏比例：左事件、右报文；恢复左详情约 504px、右详情约 382px 的不同起点。标题栏 60px、对象栏 58px、分栏头 56px、表头 36px、数据行 37px。
- P1 详情表达：从普通文本块改为标签/值排版，恢复“摘要／原始报文／上下文”页签；不使用按钮组代替页签。字段模型在上下文中保留。
- P2 关联条件：恢复明确的描边条件标签及清除入口，底部保留“查看全部报文”。
- P2 首轮列位偏窄及说明裁切：重新对照表格列位置，补足详情内容空间；第二轮截图已完整显示事件说明。

## 必查表面

- 字体：中文使用 Microsoft YaHei，原始字节保持 Consolas；标题/表头字重清晰，长字段可换行及滚动读取。
- 间距：统一外边距，左表四列、右表四列，不额外常驻字节列；空白来自独立列表高度，与原图的上下分区一致。
- 颜色：白底、浅灰蓝边线、深色正文、蓝色标题及选中态；方向与级别保留文字，未单靠颜色。
- 资产：复用项目 Tabler/Segoe 图标和 Qt 控件。无照片、插画、位图背景或自制替代图标。
- 文案：更正原图错误的协议示例；关联号、方向、字段均来自适配器。公共面板显示“实时显示”而不是无法确认的“正在采集”。
- 紧凑与窄屏：260px 高度保留三行左右的列表空间，详情走弹窗；窄屏保留事件/报文切换。未用紧凑尺寸压缩展开界面。

## 行为验证

仅显式构建 communicationlogtest、iec104servertest、applicationnavigationtest 三个测试目标，未构建或运行主程序。

- communicationlog：11 passed、0 failed、0 skipped（含初始化与清理）。覆盖统一搜索真实键盘输入、两类模型同步筛选、重置、事件联动、缺少关联、选择及清空、跨会话/协议隔离、暂停显示、弹窗重复开关、宽/窄/紧凑布局和原有导出回归。
- iec104servercontroller、applicationnavigation：实际运行并通过。
- QML 运行期无告警。独立测试环境仍有 Qt 默认字体目录提示，已显式加载测试用中文和图标字体。

## 剩余差异与范围

- 测试示例记录数和字段内容与生成图不完全相同；没有把生成图中的错误协议解释写入 UI。
- 原图未明确区分采集与显示状态，当前保留产品真实语义。暂停只暂停显示，不能据此假定采集已连接。
- P3：Qt 字体栅格化与生成图有细微区别；未进行 Linux、高 DPI 和屏幕阅读器验证。
- 本次不新增任何协议接入或解析能力，保留其他模块已有改动。

---

# IEC 61850 Client Prototype Design QA

**Comparison target**

- Source visual truth: `.build/iec61850-network-tests/tests/iec61850-workspace.png`
- Implementation screenshot: `.build/iec61850-network-tests/tests/iec61850-client-prototype.png`
- Combined comparison: `.build/iec61850-network-tests/tests/iec61850-client-design-compare.png`
- Viewport and pixels: source and implementation are both 1360 × 930 px at a 1360 × 930 Qt Quick window; density normalization was not required.
- State: source shows the IEC 61850 server with the 遥信 category selected; implementation shows the client connected to an IED with the 遥信 category selected. The feature content differs intentionally, so the comparison treats the source as the visual-system and four-remote information-architecture truth rather than requiring identical rows.

**Full-view comparison evidence**

- The implementation preserves the source hierarchy: page header, one-row primary toolbar, left navigation rail, dominant data workspace, right contextual detail, and a bottom communication-log region.
- Panel radii, one-pixel blue-gray borders, restrained shadows, light-blue selection, blue primary action, green connection state, and compact table density map to the existing Theme tokens and shared controls.
- The client now mirrors the source's four-remote hierarchy with 遥信、遥测、遥控、遥调 tabs, while keeping report subscription as a fifth peer entry and preserving the point-details rail.
- The default navigation is now a two-level remote-device tree whose IED rows are terminal leaves. Selecting an IED updates the endpoint, status, summary counts and all visible object references without exposing protocol internals in the primary path.

**Focused region comparison evidence**

- Header and connection toolbar: title scale, subtitle weight, icon tile, status pill, field heights, and primary-action placement match the source rhythm.
- Model/data workspace: four-remote tab spacing, selected-category treatment, tree indentation, table header fill, row density, monospace object references, quality color, and contextual detail spacing remain legible at the target viewport.
- Remote-control and remote-adjustment focused captures show separate confirmation-oriented workflows; the adjustment form exposes current value, target setpoint, step, range, FC and CDC without conflating it with binary control.
- `iec61850-client-ied2.png` verifies that selecting IED2 updates the active row, endpoint, header status, counts, table references and activity feedback. The interaction test also verifies that the auxiliary LD/LN/DO/DA model dialog opens and closes safely.
- Communication log: the two-pane event/frame structure and low-height rows preserve the source hierarchy while using realistic MMS client services.

**Findings**

- No actionable P0, P1, or P2 differences remain.
- [P3] Several tertiary labels and log cells use 10 px text to retain the source's dense engineering-tool character. A later accessibility polish pass could offer a compact/comfortable density preference without changing this prototype's default layout.

**Open Questions**

- Product review should still confirm whether report subscription is primarily RCB-centric, dataset-centric, or should support both navigation modes.

**Comparison history**

1. Initial capture found blank data/report table headers and missing control execution-step rows (P2), caused by bound delegate context not declaring `modelData`.
2. The delegates were corrected to require their index and model data explicitly.
3. Post-fix captures show all headers and all three Select/Operate/final-state steps; the combined comparison contains no remaining P0/P1/P2 issue.
4. Product review identified the missing four-remote classification as a P1 information-architecture gap. The generic real-time/report/control tabs also left remote adjustment without a complete path.
5. The workspace was reorganized into 遥信、遥测、遥控、遥调、报告订阅. Read-only categories have separate ST/MX datasets, binary control retains SBO confirmation, and remote adjustment now has range validation, setpoint confirmation and readback. Post-fix captures show all five states without overflow.
6. Product review identified the deep protocol tree as unnecessary detail in the default task flow (P1 information-architecture issue).
7. The left navigation was reduced to remote group → IED leaves. IED selection now switches all four-remote/report content, while the former LD/LN/DO/DA hierarchy is available through a focused “查看完整模型” dialog. Post-fix IED1 and IED2 captures show the simpler hierarchy and correct context switching without layout drift.

**Implementation Checklist**

- [x] Match the existing IEC 61850 server visual language.
- [x] Keep connect, browse, four-remote, report subscription, and log workflows visible and interactive.
- [x] Verify signal, telemetry, control, adjustment, and report states at 1360 × 930.
- [x] Verify Client/Server role-tab assembly.
- [x] Verify connect/disconnect, report subscribe toggle, control confirmation, and adjustment confirmation interactions.
- [x] Verify IED selection switches address, counts and object references across the workspace.
- [x] Verify full protocol hierarchy remains accessible outside the primary path.

**Follow-up Polish**

- Consider a user-selectable density mode when the prototype becomes production UI.

final result: passed

---

# IEC 61850 Client IED 树字号调整 Design QA

日期：2026-09-08

## 视觉证据

- 调整前：`.build/iec61850-network-tests/tests/iec61850-client-page-before-tree-font.png`。
- 调整后：`.build/iec61850-network-tests/tests/iec61850-client-page.png`。
- 同状态对照：`.build/iec61850-network-tests/tests/iec61850-client-tree-font-compare.png`。
- 两侧均为 1360 × 930、密度 1、已连接且选中 PL2201 遥信页签的 Qt Quick 原生窗口。

## 核验结论

- IED 树文字由 10 px 调整为 12 px，行高由 26 px 调整为 30 px，提升可读性且不产生文字裁切或节点重叠。
- 左侧搜索框、标题、底部当前 IED 状态和中间表格保持原有字号，视觉变化只作用于树节点。
- 字体层级、间距、颜色、图标质量和业务文案均保持现有设计语言；三条 IED 在当前视口中完整可见。
- 未发现新的 P0、P1 或 P2 问题。

final result: passed

---

# IEC 61850 Client 完整模型字号调整 Design QA

日期：2026-09-08

## 视觉证据

- 调整前：`.build/iec61850-network-tests/tests/iec61850-client-fullmodel-before-font.png`。
- 调整后：`.build/iec61850-network-tests/tests/iec61850-client-fullmodel.png`。
- 同状态对照：`.build/iec61850-network-tests/tests/iec61850-client-fullmodel-font-compare.png`。
- 两侧均为 1360 × 930、密度 1、PL2201 完整模型弹窗打开状态。

## 核验结论

- 完整模型节点文字由 12 px 调整为 13 px，搜索框和说明文字调整为 12 px，节点行高由 30 px 调整为 34 px。
- 弹窗由 520 × 610 调整为 620 × 660，为放大后的长对象名称提供足够空间；当前可见节点没有裁切或重叠。
- 调整通过 `Iec61850NavigationTree` 的独立字号和行高属性完成，左侧 IED 列表继续保持已经审核的 12 px / 30 px，不受弹窗配置影响。
- 字体层级、间距、颜色、现有图标和业务文案均保持原设计语言，未发现新的 P0、P1 或 P2 问题。

final result: passed

---

# IEC 61850 客户端与服务端顶部信息区精简 Design QA

日期：2026-09-09

## 视觉证据

- 服务端：`.build/iec61850-network-tests/iec61850-workspace.png`。
- 客户端：`.build/iec61850-network-tests/iec61850-client-page.png`。
- 两个页面均使用 1360 × 930、密度 1 的 Qt Quick 原生离屏窗口渲染。

## 核验结论

- 客户端和服务端顶部的大型图标、模块标题和副标题区域均已移除，连接配置卡片成为页面首个内容区。
- 服务端运行状态胶囊已移入服务配置卡片，客户端连接状态胶囊已移入连接配置卡片，原有状态颜色、状态文案及业务绑定保持不变。
- 两端的地址、端口、模型加载、统计信息和启动/连接按钮均无裁切、遮挡或错位。
- 未发现新的 P0、P1 或 P2 问题。

final result: passed

---

## 其余原生控件统一 — 2026-09-08

- 新增 AppTextField、AppToolButton、AppScrollBar、AppMenu、AppMenuItem、AppDialog；沿用现有 Qt 控件行为，统一颜色、圆角、焦点和禁用样式。
- 接入应用页面中的输入框、工具按钮、滚动条、菜单和 QML 弹窗；已有局部视觉覆盖保持有效，系统文件选择器保持系统原生行为。
- 模拟点保存及文件来源视图按钮复用 AppButton；标准弹窗的确认按钮使用主色，取消按钮保留描边。
- 保留已有专用数字输入、多行日志、导航与标签页样式，不新增未使用的滑块或单选控件。
- 最终共享控件由独立 styledcontrols 测试验证：4 项通过、0 失败、0 跳过；已检查 `.build/controlsqt610/remainingcontrols.png`。离屏字体路径有提示，显式加载的 Windows 字体显示正常。
- 本次已构建的 communicationlog、scdviewercontroller、networkdiagnostichelpers、iec104clientcontroller、iec104servercontroller 回归全部通过。最终确认按钮主色调整由独立控件测试覆盖。
- 工作区并行进行的 IEC104 点表导入改动曾导致缺少包含路径及 QML 资源别名，阻碍全套目标再次构建；未修改该改动，不能将以上结果视为最新全部工作区集成验证。
- 主程序未构建、未启动；Linux、高 DPI 和系统文件选择器未验证。


## 共享表单控件 — 2026-09-08

- 新增 AppCheckBox、AppSwitch、AppComboBox，复用 Qt Quick Controls 的交互语义，仅定制视觉部件。
- 统一蓝色选中态、浅色边框、小圆角、键盘焦点与禁用状态；复选框支持部分选中，下拉框保留 textRole/valueRole 与可编辑输入。
- 接入 IEC104 客户端/服务端、文件浏览/校验及网络页面；日志面板和网络页内已有专用样式不重置。
- 共享组件位于 src/qml/components，由应用与独立测试目标共同登记。
- 验证：applicationnavigation、iec104clientcontroller、iec104servercontroller、networkdiagnostichelpers、scdviewercontroller 均通过；文件模块首次 20 秒超时，完整单独运行 22 项通过，随后原 CTest 用例 18.06 秒通过，未改变超时和断言。
- 新增鼠标/空格切换、禁用、部分选中、角色模型选择、弹出/取消、空模型和可编辑输入测试；已检查 `.build/architecturetestsqt610/tests/styledcontrols.png`。
- 首页顶部卡片已移除。验证未构建或启动主程序；Linux 与高 DPI 尚未实测。


## 首页信息层级调整 — 2026-09-08

- 移除顶部品牌卡片和欢迎提示，首页直接展示工具入口。
- 首页卡片正文使用中性深灰，说明增至 13 px；IEC104 图标与导航一致。
- 工具入口按可用宽度切换为三列、两列或单列，保持原页面标识和导航。
- 移除写死的最近记录、工作目录和运行时长；历史服务尚未接入，展示明确空状态，不承诺恢复历史文件或连接。
- 明确 IEC61850 为界面预览，IEC103 和独立报文监视尚未接入；不改变入口行为。
- 独立 applicationnavigation 测试通过：页面装配、六个入口重复导航、1260/760/480 px 宽度下卡片水平边界；0 失败、0 跳过。
- 已检查 `.build/architecturetestsqt610/tests/home-{1260,760,480}.png`：三列、两列和单列排版正常。离屏环境字体与实际桌面可能不同，未验证完整主窗口和 DPI 缩放。
- 此记录取代下方旧首页的模拟数据与文字样式结论；主程序不构建、不启动。


## Network diagnostics revision — 2026-09-06

This revision supersedes the earlier three-column Ping workspace assessment below.
Reference: `images/network/networkdiagnosticsprototype.png`.
Verified with the independent Qt test target, not the application executable.

- Four panels implemented: settings/results above and logs/protocol presets below.
- Captured populated 1400×850 and 900×680 page areas in
  .build/networktests/networkdiagnostics.png and networkdiagnostics.png.small.png.
- Checked actual loopback result cells, dark log output, preset rows, inputs and
  reduced-width layout; smaller sizes use page/table scrolling.
- Tests use the application's Basic style and load the installed Windows text/icon
  fonts explicitly for the offscreen renderer.
- Resolved recursive layout warnings and cramped numeric fields. No QML binding
  or layout errors remain in the latest run; one offscreen font-directory warning
  remains despite explicitly loaded fonts and correctly rendered screenshots.
- Prototype adaptations: port explanations move to tooltips at narrow widths;
  network-source selection uses the actual address dropdown; log colors are neutral
  with explicit textual outcomes. No synthetic success data is shown.
- Linux rendering, arbitrary DPI settings and an eight-hour session were not tested.

Visual verification: passed for the two isolated test viewports above.

## Comparison target

- Source visual truth: external comparison raster used during the original review (not tracked).
- Source pixels: 1672 x 941 at the supplied raster density.
- Source state crops: home `(26,63,798,451)`, IEC104 `(849,63,798,451)`, IEC61850 `(26,550,798,366)`, file analysis `(849,550,798,366)`.
- Implementation screenshots:
  - `.build/qmlpreview/final-home.png`
  - `.build/qmlpreview/final-iec104.png`
  - `.build/qmlpreview/final-iec61850.png`
  - `.build/qmlpreview/final-fileanalysis.png`
- Implementation pixels and CSS-equivalent window size: 1280 x 720 at device scale factor 1.
- Normalization: top source crops were scaled to 1280 x 720. The two shorter lower source crops were scaled to 1280 x 587 and compared to the same visible implementation region.
- States: home dashboard; IEC104 connected / connection tab; IEC61850 model browser; SCD structure / packet monitor.

## Full-view comparison evidence

- `.build/qmlpreview/final-compare-home.png`
- `.build/qmlpreview/final-compare-iec104.png`
- `.build/qmlpreview/final-compare-iec61850.png`
- `.build/qmlpreview/final-compare-fileanalysis.png`

The four paired images place the source at left and the final QML rendering at right. These page-level pairs were used instead of the original four-up image so dense tables, headers, and tree rows remain readable.

## Focused region comparison evidence

The page-level pairs are also the focused comparisons: each isolates one source window and its corresponding rendered state. IEC104 focuses on form/table density, IEC61850 on the tree/property/report split, and file analysis on the tree/message/hex split. No smaller crop was required after the final pass because labels and row geometry are readable at original pair resolution.

## Findings

- Fonts and typography: passed. The implementation uses the platform UI font with matching blue hierarchy, compact 9–13 px data text, semibold page titles, and elision for dense cells. The source raster is slightly softer due to scaling; this is not implementation drift.
- Spacing and layout rhythm: passed. Sidebar, header, tab bar, cards, form/table split, tree/property split, radii, and one-pixel borders align with the source composition. Remaining shadow softness is P3 polish.
- Colors and visual tokens: passed. The blue-white surface system, pale blue selected rows, saturated primary actions, green connection/data state, and secondary slate text match the reference theme.
- Image quality and asset fidelity: passed. The home hero uses a project-local high-resolution line-art asset; the generated transparent pylon mark replaces the earlier lightning mark and remains sharp at both title-bar and hero sizes.
- Copy and app-specific content: passed. Page titles, tabs, connection fields, IEC data labels, report rows, SCD nodes, packet fields, and status text match the prototype's intent with current mock timestamps.
- Interaction affordances: passed for the requested UI layer. Navigation, page tabs, connection toggle, reset action, search fields, combo filters, switches, and primary buttons expose normal QML interaction states. No protocol operation is implemented in the UI.
- Responsive behavior: passed at the 1280 x 720 QA viewport and the 1440 x 900 design viewport. The navigation rail narrows at smaller desktop widths and data columns scale with the IEC104 panel.

## Comparison history

### Pass 1 — blocked

- P1: Home tool cards had missing role values and rendered blank labels/black color fallbacks. Fixed by using an explicit `ListModel` with required delegate roles.
- P1: IEC104 table rows had zero width because the Flickable content and Column width referenced each other. Fixed by binding the row Column directly to the Flickable viewport and deriving responsive column widths from the data panel.
- P1: IEC61850's top property region consumed the available height and pushed the Report list below the viewport. Fixed by applying a bounded 310 px top region and allowing the report panel to fill the remainder.
- P2: Inactive page-tab labels had insufficient contrast under the preview control style. Fixed with an explicit text content item using theme tokens.
- Post-fix evidence: `.build/qmlpreview/iec104-v2.png` and `.build/qmlpreview/iec61850-v2.png`.

### Pass 2 — blocked

- P2: The repository's lightning mark differed from the transmission-tower identity in the source. Fixed with a source-grounded transparent pylon asset at `src/resources/images/brandmark.png`.
- P2: The IEC104 parameter panel and the model/SCD tree panels were narrower than the reference proportions. Fixed by widening those regions while preserving the data workspace.
- Post-fix evidence: all four `.build/qmlpreview/final-*.png` screenshots and final paired comparisons.

### Final pass

No actionable P0, P1, or P2 visual differences remain for this first QML interface pass. Runtime stderr contains only the Qt `qmlscene` deprecation notice; no QML load, binding, or rendering errors were reported. `qmllint` completed successfully.

## Follow-up polish

- P3: Tune card shadow blur and vertical density after evaluating the interface on the target Windows display scaling.
- P3: Replace mock QML arrays with C++ `QAbstractItemModel` instances when protocol integration begins.

## Implementation checklist

- [x] Shared theme and reusable QML primitives
- [x] Frameless desktop shell and navigation
- [x] Home dashboard
- [x] IEC104 client workspace
- [x] IEC61850 model workspace
- [x] SCD / packet-monitor workspace
- [x] QML lint and runtime capture
- [x] Visual comparison iteration

## Network tools extension — 2026-09-06

### Comparison target

- Source visual truth: external comparison raster used during the original review (not tracked).
- Source pixels: 1586 x 992. The product workspace was isolated from the decorative brand banner for focused comparison.
- Implementation screenshots:
  - `.build/qmlpreview/networktools-final.png` — 1440 x 900 desktop state.
  - `.build/qmlpreview/networktools-minimum-final.png` — 1120 x 720 minimum-window state.
- Focused comparison: `.build/qmlpreview/networktools-final-compare.png`.
- Normalization: source workspace crop `(202,105,1364,835)` was scaled to 1263 x 832; implementation workspace crop `(177,46,1263,832)` remained at device scale factor 1.
- State: Network Tools / Ping selected, completed Ping output, populated interface and route tables, three summary records.

### Full-view and focused comparison evidence

The 1440 x 900 render verifies the complete application shell and the network workspace. The focused pair places the normalized source workspace at left and the QML implementation at right so form density, three-column proportions, tables, terminal, and summary cards remain readable. A separate 1120 x 720 capture verifies that reduced-height content becomes vertically scrollable instead of permanently hiding controls.

### Findings

- Fonts and typography: passed. Page hierarchy, compact data labels, semibold section titles, monospaced terminal output, wrapping, and table elision follow the reference and the existing application type scale.
- Spacing and layout rhythm: passed. Header, five equal tool tabs, 35/44/21 three-column workspace, paired left/center panels, summary rail, radii, and one-pixel borders match the source composition. Minimum-height overflow is accessible through the page scroll surface.
- Colors and visual tokens: passed. Existing blue-white theme tokens are reused for selected tabs, panels, tables, success/error states, muted text, and terminal contrast.
- Image quality and asset fidelity: passed. This screen has no custom raster imagery; standard interface symbols use the existing Segoe Fluent Icons-backed `AppIcon` component rather than approximated artwork.
- Copy and content: passed. Ping parameters, interface records, route rows, summary results, status text, and dates reproduce the source intent with current mock timestamps.
- Interactions: passed. The independent QML test exercised tool-tab selection, Ping start, Ping stop, and result clearing. Result: 5 passed, 0 failed, 0 skipped; log at `.build/qmlpreview/networktools-test-windows.txt`.
- Runtime diagnostics: passed for the isolated QML preview. There were no QML load, binding, or layout-recursion errors; stderr contained only the Qt `qmlscene` deprecation notice.

### Comparison history

- Pass 1 — blocked: terminal implicit width expanded the left column and pushed the interface/route column outside the viewport; two height bindings also caused recursive layout warnings. Fixed with bounded column ratios, fixed upper-panel heights, and constrained terminal content width.
- Pass 2 — blocked: Basic-style spin boxes and the adapter selector were visually heavier than the source, and 720 px height compressed lower content. Fixed with page-local outlined controls, a two-line header, and a normal-size/no-scroll plus reduced-size/vertical-scroll layout.
- Final pass: no actionable P0, P1, or P2 visual or interaction issues remain for the requested Network Tools UI layer.

### Follow-up polish

- P3: replace mock adapter, route, Ping, and TCP records with Controller/Model data when network functionality is implemented.
- P3: complete the TCP, adapter, ARP, and capture workspaces in later iterations; their tabs currently expose selected placeholder states.

final result: passed

---

# 附：协议独立程序与 IEC104 命令卡片界面核验

> 本章节原为仓库根目录 `design-qa.md`，2026-10-24 归档至本文档。归档时把开发机绝对路径改为仓库内相对路径，
> 未纳入仓库的外部视觉源与临时截图只保留文件名。

## Startup mode selector

- Source visual: 外部视觉源（未纳入仓库）`exec-e09bc5f0-af48-4ecc-ad25-f503788b123e.png`
- Startup implementation screenshot: `.build/designqa/mode-selector-startup-only.png`
- Active-mode implementation screenshot: `.build/designqa/active-mode-titlebar.png`
- Implementation dimensions: 1440 × 900
- Captured states: PowerComm104 startup with IEC 104 client selected; workspace after entering IEC 104 simulated server mode
- P1 issues: none.
- P2 issues: none.
- The latest user-directed refinement intentionally removes the title-bar application icon, title-bar mode-switch action, remembered-mode option, and deferred-selection action.
- The selector remains mandatory on every launch and exposes only the two mode cards and the selected mode's primary entry action.
- After entry, the title bar displays `PowerComm104 · 模拟服务端`; the mode selector cannot be reopened from the interface.
- Functional verification covers mandatory initial display, card selection, primary entry, current-mode title text, and absence of icon, switch, remember, and deferred-selection controls.

## Protocol application icons

- Approved source visual: 外部视觉源（未纳入仓库）`exec-6cbeea71-94cf-4bd4-9fe9-10038c578836.png`
- Source dimensions: 1486 × 1059
- Implemented vector sources: `src/resources/icons/powercomm104.svg`, `src/resources/icons/powercomm61850.svg`, and `src/resources/icons/powercommmodbus.svg`
- Qt-rendered implementation assets: three 1024 × 1024 transparent PNGs derived from the SVG sources
- Compiled executable captures: `.build/designqa/exe-powercomm104.png`, `.build/designqa/exe-powercomm61850.png`, and `.build/designqa/exe-powercommmodbus.png`
- Focused comparison size: 32 × 32, extracted from the three compiled Windows executables
- P1 issues: none.
- P2 issues: none.
- The implementation preserves the approved text-led identity, pale blue rounded field, navy protocol label, blue footer, and cyan status dot. Modbus uses the approved `MOD`/`BUS` two-line layout.
- The first 61850 render exposed a Qt SVG transform overlap; the final SVG isolates horizontal condensation from vertical positioning and was re-rendered before the ICO and executable checks.
- Each ICO contains 16, 20, 24, 32, 40, 48, 64, 128, and 256 pixel variants.

### Typography harmonization iteration

- Earlier finding: P2 — the 104 and 61850 numeral lines had noticeably different optical size and weight, so they did not read as one icon family.
- Fix: both numeral lines now use the same 390 px font size, weight, baseline, and letter spacing; only the five-digit 61850 line receives horizontal condensation to fit the shared frame.
- Post-fix evidence: the updated 1024 × 1024 Qt renders and the 32 × 32 icons extracted from `PowerComm104.exe` and `PowerComm61850.exe` were compared together with the approved source board.
- Final typography, spacing, colors, image sharpness/transparency, and protocol copy have no remaining P0/P1/P2 issues.

## Title-bar window controls

- Source visual truth: 外部视觉源（未纳入仓库）`exec-ccec496c-3645-46a0-b2c8-63f05a5d3e83.png`
- Source dimensions: 2172 × 724 generated component board; no CSS viewport or device density applies.
- Implementation screenshots: `.build/designqa/titlebar-controls-default.png` and `.build/designqa/titlebar-controls-default.png.closehover.png`
- Focused evidence: `.build/designqa/titlebar-controls-default.png.focused.png` and `.build/designqa/titlebar-controls-default.png.closehover.focused.png`
- Implementation viewport: 1440 × 900 logical and raster pixels at the test renderer's 1× density; focused title-bar comparison region is 180 × 46 pixels. No density normalization was required because the comparison judges proportions within each 40 × 32 control rather than absolute board scale.
- Captured states: PowerComm104 startup mode selector with default window controls, then close-button hover.
- Full-view comparison: the controls remain aligned to the existing 46 px title bar without changing the application hierarchy, title, mode selector, or usable content area.
- Focused comparison: default controls are borderless with calm slate-blue icons; hover introduces a 7 px rounded surface; close hover uses a coral-red fill and white icon. The 24 px drawing box produces the same optical icon-to-hit-area ratio as the selected concept while retaining 40 × 32 hit targets.
- Fonts and typography: unchanged and outside the icon-only source target; the existing title typography remains aligned and legible.
- Spacing and layout rhythm: icon centers, 40 × 32 hit targets, inter-control spacing, and title-bar vertical alignment are consistent. The generated board's presentation spacing is intentionally normalized to the application's existing title-bar layout.
- Colors and visual tokens: default slate-blue, pale blue hover, coral danger hover, and white danger foreground reproduce the selected direction with application theme-compatible values.
- Image quality and asset fidelity: controls render as resolution-independent Qt Quick paths based on the PointMatchGuide window-control assets; no raster placeholder or font glyph fallback is used.
- Copy and content: no title-bar copy changed.
- P0/P1/P2 findings: none remain.

### Comparison history

- Iteration 1 finding: P2 — the initial 16 px drawing box made the geometric paths appear too small inside the 40 × 32 controls, and hover tracking was not explicit in the shared button.
- Fix: increased window-control drawing boxes to 24 px, centered them independently of normal button padding, and enabled hover tracking explicitly.
- Post-fix evidence: the final default and close-hover focused captures show the intended icon proportions, borderless default state, pale-blue interaction treatment, and coral close affordance.

## IEC 104 command/feedback card

- Source visual truth: 已有网页原型（本地开发服务器已确认）
- Defect evidence: 外部缺陷截图（未纳入仓库）`codex-clipboard-4dd8f9c1-ae68-45de-89e9-358415e2a785.png`
- Normal-point regression evidence: 外部截图（未纳入仓库）`codex-clipboard-ba395f77-309c-4302-87b2-58a3139e69a2.png`
- Normal-point spacing evidence: 外部截图（未纳入仓库）`codex-clipboard-6431f29d-3b41-4706-ad68-10bfec60d33e.png`
- Implementation screenshot: `.build/conformance-command-grid.png`
- Focused comparison: `.build/conformance-command-grid-comparison.png`
- Normal-point implementation screenshot: `.build/conformance-normal-spaced.png`
- Normal-point focused comparison: `.build/conformance-normal-spacing-comparison.png`
- State: 浅色主题、Type 45 单点遥控、未开始监听
- Implementation viewport: 1360 × 860 CSS px，device scale factor 1
- Source evidence size: 1046 × 133 px；implementation full capture: 1360 × 860 px；focused implementation crop: 970 × 111 px
- Density normalization: 两侧均按 1× 像素密度检查；聚焦对照保留原始尺寸，未进行缩放插值

## Findings

- Earlier P1: 命令、反馈和初始值的标题与输入控件不在统一基线上。
  - Fix: 将三组字段重构到同一个三列网格，标题、输入和说明分别共享同一网格行。
  - Post-fix evidence: `conformance-command-grid.png` 中三组标题、输入控件和说明文字分别处于统一水平线。
- Earlier P2: “恢复默认地址”只恢复命令 IOA，按钮名称和作用域不一致。
  - Fix: 按钮改为“恢复默认”，同时恢复输入进制、命令 IOA、反馈 IOA和初始反馈值。
  - Post-fix evidence: 自动化测试覆盖遥控和遥调两种卡片的完整恢复行为。
- Earlier P1: 统一网格后普通遥信/遥测的 IOA 输入框横向铺满卡片，破坏原有紧凑比例。
  - Fix: 普通类型的 IOA 编辑器限制为 560 px，并保持左对齐；遥控/遥调仍使用自适应三列网格。
  - Post-fix evidence: `conformance-normal-spaced.png` 中普通点 IOA 编辑器与上方三个数据控件保持紧凑、均衡的宽度。
- Earlier P1: 普通点卡片没有独立内边距，右上角按钮贴住右边框，卡片上边框也贴住上一行控件。
  - Fix: 卡片与上一行保留 4 px 间隔，卡片内部顶部和左右内容使用 10 px 留白；按钮后使用固定占位保证右侧留白。
  - Post-fix evidence: `conformance-normal-spaced.png` 中按钮与右边框、上边框均清晰分离，左侧标题、输入和说明也保持相同内缩。

## Fidelity Surfaces

- Fonts and typography: 复用现有 Theme 字号与字重；标题层级和原型一致，无新增字体。
- Spacing and layout rhythm: 标题行、输入行和说明行分别对齐，卡片内间距一致，无横向溢出。
- Colors and visual tokens: 继续使用 Theme 的蓝色表面、边框和语义色。
- Image quality and assets: 本区域无图片资产或自定义图标。
- Copy and content: 按钮文案为“恢复默认”，IOA 和反馈说明保持业务语义一致。

## Comparison History

1. 首次截图发现标题行与输入行错位，且恢复按钮只覆盖命令地址。
2. 第一轮使用嵌套布局统一行高，仍存在不同布局容器间的基线偏移。
3. 第二轮改为单一三列网格，并将“恢复默认”独立放在卡片右上角。
4. 普通点回归截图暴露 IOA 输入框被拉满；为非命令类型恢复紧凑宽度，同时保留命令卡片布局。
5. 第二张普通点截图暴露按钮及卡片边框留白不足；改为显式外间隔和固定内边距。
6. 普通点与命令点分别截图复核，确认无剩余 P0/P1/P2 视觉问题；相关自动化测试全部通过。

Focused-region comparison was required because the relevant controls occupy a small portion of the full application window.

final result: passed
