# Design QA：文件模型浏览

## 验收上下文

- 视觉真值：
  - SCD：`D:/Code/powercommtools/docs/design/文件解析模块_原型设计’.png`
  - RCD：`C:/Users/wangjun/.codex/generated_images/01a07645-b54f-7b81-8f61-09f0daaff77c/exec-e62eda63-9293-41b7-9b2a-dae22614d40b.png`
  - 主站点表：`C:/Users/wangjun/.codex/generated_images/01a07645-b54f-7b81-8f61-09f0daaff77c/exec-ef0292b1-c526-48a0-a591-009f17525b8f.png`
  - CIM/E：`C:/Users/wangjun/.codex/generated_images/01a07645-b54f-7b81-8f61-09f0daaff77c/exec-0e7bccca-7479-4b34-9113-df267a62b493.png`
- 实现入口：`src/modules/fileanalysis/FileAnalysisPage.qml`
- 实现截图：`.build/codex-scd/tests/visualqa/*-implementation.png`
- 全页并排证据：`.build/codex-scd/tests/visualqa/*-comparison.png`
- 右侧详情与标签局部证据：`.build/codex-scd/tests/visualqa/*-focused.png`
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

- 视觉真值：`C:/Users/15717/.codex/generated_images/01a088bd-828e-7951-b87b-be5dc690eb01/exec-a560e6fa-afb1-4d14-97ff-afde5ab57192.png`。
- 实现入口：`src/modules/modbus/ModbusRtuPage.qml`。
- 实现截图：`D:/Code/powercommtools/.build/architecturetestsqt610/tests/modbus-rtu-prototype.png`。
- 全页并排证据：`D:/Code/powercommtools/.build/architecturetestsqt610/tests/modbus-rtu-design-comparison.png`。
- 工作区局部证据：`D:/Code/powercommtools/.build/architecturetestsqt610/tests/modbus-rtu-design-comparison-focus.png`。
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

- 交互参考：`C:/Users/wangjun/AppData/Local/Temp/codex-clipboard-e0643bd5-3d06-45f7-80f3-9634ead90b5f.png`。
- 正式实现：`D:/Code/powercommtools/.build/iec61850-network-tests/iec61850-workspace.png`。
- 表格区域并排对照：`D:/Code/powercommtools/.build/iec61850-network-tests/iec61850-server-header-filter-comparison.png`。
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

- 调整前：`C:/Users/wangjun/AppData/Local/Temp/codex-clipboard-680e17a7-5c26-4843-854e-b3c2bd4b94ec.png`。
- 调整后：`D:/Code/powercommtools/.build/iec61850-network-tests/iec61850-workspace.png`。
- 同区域并排对照：`D:/Code/powercommtools/.build/iec61850-network-tests/iec61850-server-borderless-header-comparison.png`。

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

- 客户端目标结构：`C:/Users/wangjun/AppData/Local/Temp/codex-clipboard-8ca47893-52a9-4801-bcd7-5b57ec36c2b9.png`。
- 服务端调整前：`C:/Users/wangjun/AppData/Local/Temp/codex-clipboard-ab28ba23-a741-4476-8bd4-cd566d442672.png`。
- 服务端调整后：`D:/Code/powercommtools/.build/iec61850-network-tests/iec61850-workspace.png`。
- 客户端目标与服务端实现并排对照：`D:/Code/powercommtools/.build/iec61850-network-tests/iec61850-server-client-tab-layout-comparison.png`。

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

- 参考原型：`D:/Code/powercommtools/.build/iec61850-network-tests/tests/iec61850-client-prototype.png`。
- 正式实现：`D:/Code/powercommtools/.build/iec61850-network-tests/tests/iec61850-client-page.png`。
- 全页面对照：`D:/Code/powercommtools/.build/iec61850-network-tests/tests/iec61850-client-final-compare.png`。
- 表格聚焦对照：`D:/Code/powercommtools/.build/iec61850-network-tests/tests/iec61850-client-table-compare.png`。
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

- 视觉真值：`D:/Code/powercommtools/.build/iec61850-network-tests/tests/iec61850-client-prototype.png`，1360 × 930 px。
- 正式实现：`D:/Code/powercommtools/.build/iec61850-network-tests/tests/iec61850-client-page.png`，1360 × 930 px。
- 全页并排证据：`D:/Code/powercommtools/.build/iec61850-network-tests/tests/iec61850-client-final-compare.png`，2720 × 930 px。
- 点表重点证据：`D:/Code/powercommtools/.build/iec61850-network-tests/tests/iec61850-client-table-compare.png`，1524 × 488 px。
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

- 原型：[选定第 3 图](docs/images/communicationlogreference.png)，1774 × 887。
- 实现：[展开](docs/images/communicationloglinked.png)，1440 × 720；[紧凑](docs/images/communicationlogcompact.png)，1100 × 260。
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

- Source visual truth: `D:/Code/powercommtools/.build/iec61850-network-tests/tests/iec61850-workspace.png`
- Implementation screenshot: `D:/Code/powercommtools/.build/iec61850-network-tests/tests/iec61850-client-prototype.png`
- Combined comparison: `D:/Code/powercommtools/.build/iec61850-network-tests/tests/iec61850-client-design-compare.png`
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

- 调整前：`D:/Code/powercommtools/.build/iec61850-network-tests/tests/iec61850-client-page-before-tree-font.png`。
- 调整后：`D:/Code/powercommtools/.build/iec61850-network-tests/tests/iec61850-client-page.png`。
- 同状态对照：`D:/Code/powercommtools/.build/iec61850-network-tests/tests/iec61850-client-tree-font-compare.png`。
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

- 调整前：`D:/Code/powercommtools/.build/iec61850-network-tests/tests/iec61850-client-fullmodel-before-font.png`。
- 调整后：`D:/Code/powercommtools/.build/iec61850-network-tests/tests/iec61850-client-fullmodel.png`。
- 同状态对照：`D:/Code/powercommtools/.build/iec61850-network-tests/tests/iec61850-client-fullmodel-font-compare.png`。
- 两侧均为 1360 × 930、密度 1、PL2201 完整模型弹窗打开状态。

## 核验结论

- 完整模型节点文字由 12 px 调整为 13 px，搜索框和说明文字调整为 12 px，节点行高由 30 px 调整为 34 px。
- 弹窗由 520 × 610 调整为 620 × 660，为放大后的长对象名称提供足够空间；当前可见节点没有裁切或重叠。
- 调整通过 `MockTree` 的独立字号和行高属性完成，左侧 IED 列表继续保持已经审核的 12 px / 30 px，不受弹窗配置影响。
- 字体层级、间距、颜色、现有图标和业务文案均保持原设计语言，未发现新的 P0、P1 或 P2 问题。

final result: passed

---

# IEC 61850 客户端与服务端顶部信息区精简 Design QA

日期：2026-09-09

## 视觉证据

- 服务端：`D:/Code/powercommtools/.build/iec61850-network-tests/iec61850-workspace.png`。
- 客户端：`D:/Code/powercommtools/.build/iec61850-network-tests/iec61850-client-page.png`。
- 两个页面均使用 1360 × 930、密度 1 的 Qt Quick 原生离屏窗口渲染。

## 核验结论

- 客户端和服务端顶部的大型图标、模块标题和副标题区域均已移除，连接配置卡片成为页面首个内容区。
- 服务端运行状态胶囊已移入服务配置卡片，客户端连接状态胶囊已移入连接配置卡片，原有状态颜色、状态文案及业务绑定保持不变。
- 两端的地址、端口、模型加载、统计信息和启动/连接按钮均无裁切、遮挡或错位。
- 未发现新的 P0、P1 或 P2 问题。

final result: passed
