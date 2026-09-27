# Design QA

## Comparison target

- Source visual truth A: `audit/01-prototype-catalog.png` — existing prototype visual language and surrounding layout.
- Source visual truth B: `audit/02-current-qml-catalog.png` — current QML business-category hierarchy and item counts.
- Implementation: `design-qa-implementation.png`.
- State: light theme, idle listener, `M_SP_NA_1` selected, signalling group expanded.
- Implementation viewport and pixels: 914 × 958 CSS px, 914 × 958 image pixels, device scale 1.
- Source A pixels: 914 × 958; compared 1:1 without density normalization.
- Source B pixels: 1360 × 860; used as an information-architecture reference rather than for pixel matching.

## Full-view comparison evidence

- The revised prototype preserves the original header, listening panel, two-column work area, IOA editor, progress stepper, and communication-log proportions.
- The catalog now matches the current QML's seven top-level groups and counts: 5, 4, 2, 1, 7, 4, and 8, totaling 31.
- The extra direction and process hierarchy from the old prototype is removed. Direction remains visible as compact leaf metadata.
- One group is expanded by default and all seven group headers remain visible without horizontal overflow at the comparison viewport.

## Focused region comparison evidence

The catalog columns are readable at native scale in all three full-view captures, so a separate crop was not required. The focused inspection covered group titles, descriptions, count badges, Type ID numbers, codes, names, direction tags, indentation, selection state, and the coverage footer.

## Required fidelity surfaces

- Fonts and typography: retained the existing Microsoft YaHei UI / Segoe UI stack, hierarchy, monospace Type ID codes, weights, truncation, and small-text rhythm.
- Spacing and layout rhythm: retained the 318 px catalog column, card radius, border treatment, row spacing, and selected-row geometry. The shallower hierarchy reduces indentation without changing the surrounding grid.
- Colors and visual tokens: reused existing theme variables for light and dark themes. Upload, download, and file tags use distinct semantic tones with no new global palette.
- Image quality and assets: no raster or custom visual assets were introduced. Existing Tabler icons remain unchanged and crisp.
- Copy and content: updated the directory to 31 covered items, matched current Type ID names and category counts, and changed the search prompt to include groups.

## Interaction verification

- Expand and collapse works independently for all seven groups.
- Search by group, name, numeric Type ID, or code filters and automatically expands the matching group.
- Selecting a monitoring Type ID updates the selected row and the right-side test item.
- Light and dark themes were visually checked.
- No visible Vite error overlay or broken rendered state was observed during the interaction pass.

## Comparison history

### Iteration 1

- Earlier P2: the prototype used `monitoring/control/file → branch → business group → item`, adding unnecessary depth for 31 items.
- Earlier P2: it showed stale `6 / 31` availability even though the current module covers all 31 catalog entries.
- Fix: replaced the hierarchy with seven direct business groups, added all 31 Type IDs, moved direction to leaf tags, and updated search and coverage copy.
- Post-fix evidence: `design-qa-implementation.png`; no actionable P0, P1, or P2 differences remain for the selected hybrid target.

## Follow-up polish

- P3: direction tags intentionally repeat on leaf rows. They can be removed later if field feedback shows experts infer direction reliably from the Type ID prefix.

## Production QML implementation QA

- Source visual truth: `design-qa-implementation.png`, 914 × 958 pixels at device scale 1.
- Implementation: `../../../src/modules/iec104/server/Iec104ServerConformancePage.qml` and `../../../src/modules/iec104/server/Iec104ConformanceDataEditor.qml`.
- Rendered evidence: `audit/10-production-prototype-order.png`, 1360 × 860 pixels at device scale 1.
- State: light theme, listener connected, `M_PS_NA_1` selected, signalling and measurement groups expanded by the UI test.
- Full-view comparison: the production page preserves its existing listener and communication-log layout while adopting the approved catalog header, seven direct business groups, two-line group descriptions, Type ID-first leaf rows, direction tags, and `31 / 31` coverage footer.
- Focused catalog comparison: hierarchy depth, labels, counts, selection treatment, direction colors, spacing rhythm, and footer affordance match the approved prototype intent. The production viewport shows fewer collapsed groups because the automated interaction intentionally leaves two groups expanded; vertical scrolling remains available and no content is horizontally clipped.
- Focused IOA comparison: the production editor now matches the prototype's bordered address card, 24-bit badge, hexadecimal/decimal segmented control, prefixed hexadecimal entry, dual-base readout, occupied-range summary, and restore action. The restore copy intentionally says “恢复默认地址” because production has type-specific defaults rather than a loaded laboratory requirement numbered 1001.
- Fonts and typography: existing QML theme fonts and sizes remain authoritative; weight and two-line hierarchy match the prototype without introducing a new type system.
- Spacing and layout rhythm: the production catalog keeps its 320 px pane and uses 48 px group rows and 42 px leaf rows, maintaining readable density at 1360 × 860.
- Colors and visual tokens: all surfaces, selection colors, borders, and semantic tags use existing `Theme` tokens and remain compatible with light and dark themes.
- Image quality and assets: no raster assets or new icons were added; existing vector icon rendering remains unchanged.
- Copy and content: all 31 existing Type IDs remain present under the approved seven business categories, with existing names and QML translation wrappers preserved.
- Interaction verification: the targeted `iec104servercontroller` test opened the page, verified all seven group headers, exercised expansion and search with representative Type IDs 1, 9, and 126, switched IOA between hexadecimal and decimal without changing its numeric value, restored the type default, rejected a continuous range beyond `0xFFFFFF`, and completed without failures or skipped cases. The same suite's catalog cases covered the system, parameter, and file-transfer definitions.
- Production iteration 2 addressed the user-reported P1 omission of the approved IOA editor. The replacement preserves protocol-facing numeric IOA values, adds visible validation, and disables configuration or submission actions while the address range is invalid. Post-fix evidence is `audit/04-production-ioa-implemented.png`.
- Production iteration 3 addressed the user-reported P2 typography mismatch below the IOA editor. The `SQ`, `测试值`, and `对象数` labels now use the 11 px theme small size. Post-fix evidence is `audit/05-production-compact-fields.png`.
- Production iteration 4 addressed the remaining P2 density mismatch in control values, quality options, and action buttons. Editor values, checkbox labels, and monitoring actions now consistently use the 11 px compact scale; relevant buttons also use the standard 34 px compact height. Post-fix evidence is `audit/06-production-compact-editor.png`.
- Production iteration 5 addressed the user-reported P2 width and ordering mismatch. `SQ`, `测试值`, and `对象数` now sit in a dedicated three-column grid before the IOA card; each input is capped at 180 px wide and 31 px high instead of expanding with the work area. Post-fix evidence is `audit/10-production-prototype-order.png`.
- Post-implementation review found no actionable P0, P1, or P2 visual differences in the catalog or IOA regions.

final result: passed

## PowerCommTest IEC 104 客户端界面原型

- 入口：`#/iec104/client`，由首页 IEC 104「客户端测试」卡片进入；服务端入口继续保留。
- 目录：31 个测试设计项，覆盖链路与传输、采集与监视方向、遥控与遥调、系统与公共 ASDU、参数/文件/互操作、异常与边界六类。目录项可搜索、展开、选中，并可下载 TSV 评审清单。
- 能力口径：4 个「引擎用例」对应当前客户端 TI=1/13 总召值核对与 TI=45/50 双步命令；其余项分别标记「基础动作」或「待接入」。该口径来自 PowerCommTest 当前消息契约与引擎实现，目录覆盖不代表规约符合性验证已完成。
- 主流程：编辑远端地址、端口、CA 和可选本地绑定地址；按用例查看前置条件、刺激、预期、证据与判定边界；对现有引擎用例预览 IOA、值和超时输入；通过步骤预演查看测试操作记录。预演和连接只改变浏览器状态，原型始终显示「未判定」，不生成真实 APDU 或测试证据。
- 客户端导航树沿用服务端目录的组标题、数量徽标、缩进树线、双行条目、选中态和页脚进度条；条目右侧按「用例 / 动作 / 待接入」标识当前能力。
- 独立通信事件卡片沿用服务端的事件与关联报文双栏。连接和步骤预演只产生明确标为「演示」的页面事件；报文栏保持 0 帧并提示等待引擎接入。通信事件可搜索、按分类筛选和选中查看关联状态，测试操作记录另列。
- 服务端布局复用：客户端改为同款顶部联系卡、左侧目录、右侧顶部测试进度及其下方操作卡、下方通栏通信日志；IOA 输入直接复用服务端编辑器。操作卡按前置条件、刺激、预期及证据展示规约测试设计项，窄视口下连接表单与操作表单自动重排。
- 进度条只描述页面演示流程（配置目标、演示连接、选择测试项、步骤预演、真实证据待核验），不暗示真实 TCP、STARTDT 或测试通过。浏览器在约 833 px 宽的实际窗口下检查了未连接、演示连接和步骤预演状态，无横向裁切。
- 进度卡片以 PowerCommTest 当前服务端安装版为准，位于右侧工作列顶部、高 64 px；测试操作卡紧随其下。左侧目录内容在卡片内部滚动，不会把顶部进度推到页面下方。先前按 PowerCommTools 旧网页原型放在右下方、高 96 px 的对齐记录已撤回。
- 浏览器检查：直达客户端路由、首页往返、演示连接、步骤预演、证据页、目录搜索、待接入项、深色主题、通信事件筛选与选中均可见且可操作。构建与 Sites worker 的 4 项测试通过；网页未与引擎联调。

## PowerCommTest 首页原型

- 视觉目标：`audit/powercommtest-home-design.png`，1487 × 1058 像素。
- 浏览器实现截图：`audit/powercommtest-home-browser.jpg`，1487 × 1058 像素；CSS 视口 1487 × 1058，设备像素比 1。
- 同屏对照：`audit/powercommtest-home-comparison.jpg`，左侧设计稿、右侧实现，均为 IEC 104 选中状态。
- 字体与排版：沿用微软雅黑 UI / Segoe UI 字体栈；标题、双角色卡片与状态标签的层级清晰。104 角色说明按两行排版，窄窗口改用简短文案，避免将“主站”“从站”拆开。
- 布局与间距：顶栏、277 px 侧栏、标题和双卡片的比例与设计稿接近；卡片顶端与底端在同尺寸截图中对齐。900 × 800 视口下两张卡片和主操作仍可见。
- 色彩与素材：沿用现有蓝白色调及 Tabler 图标；导航高亮、规划状态和已接入状态区分明确。图标形状与生成稿略有差异，但均为现有图标库的真实矢量资源。
- 文案与行为：只将 104 服务端标记为“已接入 · 部分用例”；其他五个入口仅显示规划状态。增加“网页界面原型、测试页为演示数据”的说明，避免模拟结果被误认为规约联调。
- 交互验证：切换 IEC 104、IEC 61850、CMS；104 服务端进入原测试页、返回首页；测试页直达地址刷新后仍可打开。浏览器错误与警告日志为空。
- 构建与检查：`npm run build` 通过；`npm run test:sites` 实际运行 4 项，全部通过；`git diff --check` 通过。
- 迭代记录：首次对照发现卡片整体下移约 12 px、角色说明在第二行断词；已缩小副标题下方间距并调整说明文案。复查截图未见 P0/P1/P2 级差异。

final result: passed
