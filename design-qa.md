# Design QA

## Startup mode selector

- Source visual: `C:\Users\15717\.codex\generated_images\01a0a7a9-342d-7a72-bd72-24e5c36513fe\exec-e09bc5f0-af48-4ecc-ad25-f503788b123e.png`
- Startup implementation screenshot: `D:\Code\powercommtools\.build\designqa\mode-selector-startup-only.png`
- Active-mode implementation screenshot: `D:\Code\powercommtools\.build\designqa\active-mode-titlebar.png`
- Implementation dimensions: 1440 × 900
- Captured states: PowerComm104 startup with IEC 104 client selected; workspace after entering IEC 104 simulated server mode
- P1 issues: none.
- P2 issues: none.
- The latest user-directed refinement intentionally removes the title-bar application icon, title-bar mode-switch action, remembered-mode option, and deferred-selection action.
- The selector remains mandatory on every launch and exposes only the two mode cards and the selected mode's primary entry action.
- After entry, the title bar displays `PowerComm104 · 模拟服务端`; the mode selector cannot be reopened from the interface.
- Functional verification covers mandatory initial display, card selection, primary entry, current-mode title text, and absence of icon, switch, remember, and deferred-selection controls.

## Protocol application icons

- Approved source visual: `C:\Users\15717\.codex\generated_images\01a0a7a9-342d-7a72-bd72-24e5c36513fe\exec-6cbeea71-94cf-4bd4-9fe9-10038c578836.png`
- Source dimensions: 1486 × 1059
- Implemented vector sources: `src/resources/icons/powercomm104.svg`, `src/resources/icons/powercomm61850.svg`, and `src/resources/icons/powercommmodbus.svg`
- Qt-rendered implementation assets: three 1024 × 1024 transparent PNGs derived from the SVG sources
- Compiled executable captures: `D:\Code\powercommtools\.build\designqa\exe-powercomm104.png`, `D:\Code\powercommtools\.build\designqa\exe-powercomm61850.png`, and `D:\Code\powercommtools\.build\designqa\exe-powercommmodbus.png`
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

- Source visual truth: `C:\Users\15717\.codex\generated_images\01a0a8df-c208-7d83-935c-555405977b12\exec-ccec496c-3645-46a0-b2c8-63f05a5d3e83.png`
- Source dimensions: 2172 × 724 generated component board; no CSS viewport or device density applies.
- Implementation screenshots: `D:\Code\powercommtools\.build\designqa\titlebar-controls-default.png` and `D:\Code\powercommtools\.build\designqa\titlebar-controls-default.png.closehover.png`
- Focused evidence: `D:\Code\powercommtools\.build\designqa\titlebar-controls-default.png.focused.png` and `D:\Code\powercommtools\.build\designqa\titlebar-controls-default.png.closehover.focused.png`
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

- Source visual truth: `http://127.0.0.1:5173/`（已确认的原型）
- Defect evidence: `C:/Users/15717/AppData/Local/Temp/codex-clipboard-4dd8f9c1-ae68-45de-89e9-358415e2a785.png`
- Normal-point regression evidence: `C:/Users/15717/AppData/Local/Temp/codex-clipboard-ba395f77-309c-4302-87b2-58a3139e69a2.png`
- Normal-point spacing evidence: `C:/Users/15717/AppData/Local/Temp/codex-clipboard-6431f29d-3b41-4706-ad68-10bfec60d33e.png`
- Implementation screenshot: `D:/Code/powercommtools/.build/conformance-command-grid.png`
- Focused comparison: `D:/Code/powercommtools/.build/conformance-command-grid-comparison.png`
- Normal-point implementation screenshot: `D:/Code/powercommtools/.build/conformance-normal-spaced.png`
- Normal-point focused comparison: `D:/Code/powercommtools/.build/conformance-normal-spacing-comparison.png`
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
