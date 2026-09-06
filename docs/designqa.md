# Design QA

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
