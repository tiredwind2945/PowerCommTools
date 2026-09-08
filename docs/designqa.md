# Design QA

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
