# Design QA Archive

**English** · [简体中文（完整归档）](designqa.zh-CN.md)

This is an English record of the archived design reviews, their test evidence, and the limits of each result. The full Chinese review notes are available above. Build screenshots and external reference images cited in the record are not necessarily tracked in the repository. “Passed” applies to the stated review and test conditions, not to current behavior on every platform or to field commissioning.

## File analysis: SCD, RCD, master point tables and CIM/E

**Result: passed; no open P0/P1/P2 findings.** The reference for SCD is `docs/design/fileanalysisprototype.png`; the RCD, master point table and CIM/E references were external. The implementation is `src/modules/fileanalysis/FileAnalysisPage.qml`. Both sides were compared at 1600 × 1000 logical and raster pixels (1×), with the first category and first record selected. References contained hundreds of sample rows; the implementation rendered 1–3 repeatable records read by the corresponding PowerCommCore parsers. The review compares layout and control states, not data density.

- Evidence: `.build/<preset>/tests/fileanalysis/visualqa/*-implementation.png`, `*-comparison.png`, and `*-focused.png`.
- Typography: Microsoft YaHei, 13–14 px body/table/detail labels, 17–22 px titles. Long names use middle or end elision as appropriate.
- Structure: top actions, left navigation, central data, right details; no persistent overflow. Existing Theme tokens, Tabler paths and Windows icon resources were used. Results come from Core rather than fabricated point records.
- The remaining P3 is unverified readability at high-volume density. Run large-table scrolling and long-text elision checks once a suitable engineering sample is available.

| Pass | Finding and disposition |
| --- | --- |
| 1 | P2: labels too small in SCD links/file information and new details views; inoperative More Filters. Raised to 13–14 px, widened the SCD rail, enlarged the links card, bound status filtering to the controller and added Reset Filters. |
| 2 | Final paired/focused evidence verified hierarchy, theme and details readability. Tested status filters, reset, search, categories, row selection, and RCD/CIM/E source toggles. |
| 3 | P2: detail rails too wide, SCD text small, center split fixed, validation fallback icon unclear. Set structured rails to 280 px default/minimum, SCD table text to 13 px, introduced a vertical SplitView, and used the standard warning icon. New captures and real horizontal/vertical drags verified the changes. |
| 4 | P2: columns not manually resizable; status-bar Close overflowed. Enabled column resizing in RCD, CIM/E and the master point table; added stable header drag separators in SCD; centered the 28 px Close control. Mouse dragging and screenshots verified both paths. |
| 5 | P3: navigation opened wider than necessary. Structured pages now start at 220 px and the SCD tree at 240 px, still resizable. Tests assert initial dimensions and horizontal dragging. |
| 6 | P3: weak title hierarchy. Added a pale-blue file analysis header, larger icon/title, format badges and vertically aligned actions; other pages retained compact headers. |
| 7 | P2: validation only showed a summary, and placeholder tabs implied unsupported actions. Replaced them with the validation side pane: counts, rule, affected object, recommended fix, severity/keyword filters and navigation to the affected row/tree node. Evidence: `validation-implementation.png`; tested duplicate RCD IOA, missing SCD AccessPoint and reveal/navigation behavior. |
| 8 | P1: opening a file lost the previous browsing context. Added independent tabs; reuse an empty tab or select an existing tab for the same path, preserve model/filter/selection/validation state, close or cycle with Ctrl+T/Ctrl+W/Ctrl+Tab. Close on the status bar only dismisses it. Evidence: `multi-document-tabs.png`; tested empty-tab reuse, dual open, path deduplication, switching and last-tab reset. |
| 9 | P3: duplicate field mapping rail and no quick way to widen the table. Removed the duplicate mapping pane; all four formats now expose a detail-rail toggle next to Reset Filters. |

Checklist passed: extension routing; background Core parsing for RCD, CIM/E and XLS/XLSX; navigation, filtering, selection and resizing; RCD/CIM/E Detail/Source switching; native offscreen rendering at 1600 × 1000 without runtime warnings; and full/focused visual comparisons.

## Modbus RTU diagnostics prototype (2026-09-10)

**Result: passed; no open P0/P1/P2.** Compared `src/modules/modbus/ModbusRtuPage.qml` with an external reference measured at 1487 × 1058, fitted without crop to the 1440 × 1024 native 1× viewport. Tested the no-serial state, Read Three-Phase Voltage, address 40003, polling enabled and three deterministic request/response pairs.

- Captures: `.build/architecturetestsqt610/tests/modbus-rtu-prototype.png`, `modbus-rtu-design-comparison.png` and `modbus-rtu-design-comparison-focus.png`.
- Verified YaHei hierarchy and elision, three-column proportions and persistent actions, themed status/selection/disabled cues with textual labels, existing Tabler/Segoe icons, and the semantics of requests, register values, polling and frames. Searched/selected requests, checked prompts and disabled Send when disconnected, logged requests, and exercised connect/disconnect without QML load errors.
- P3 differences are intentional: table rows use the existing 36 px Theme token, and serial settings stay locked while connected. An extra artificial “serial connected” event initially made the count 7 instead of 6; removing it restored the reference's six events and six frame entries.

QML cache compilation (`powercommtools`, `applicationnavigationtest`) and `applicationnavigationtest modbusRtuPrototypeLayout` passed. The application navigation and language CTests each passed 1/1, with no failures or skips and 1,525 completed translations per catalog at the time. Commands recorded:

```sh
ctest --test-dir .build/architecturetestsqt610 -C Debug -R '^applicationnavigation$' --output-on-failure
cmake --build .build/architecturetestsqt610 --target powercommtools --config Debug -j 6
ctest --test-dir .build/languagetestsqt610 -C Debug -R '^languageservice$' --output-on-failure
```

## IEC 61850 server tables and client/server alignment

**Results: all three reviews passed; no new P0/P1/P2.** The server capture is `.build/iec61850-network-tests/iec61850-workspace.png`; external comparisons were not committed.

| Review | Verified result | Focused evidence (under `.build/iec61850-network-tests/`) |
| --- | --- | --- |
| Column filters (2026-09-08) | Removed the universal server search; independently filter name, reference, FC, type, value, quality, update time and attributes below the matching headers. Filters combine with AND and ignore case. Value includes units; attributes match displayed labels. Indication, measurement, control and setpoint tabs share the two-layer header without changing tab or simulation edits. | `iec61850-server-header-filter-comparison.png` |
| Borderless headers (2026-09-09) | Server category tabs retain pale selection/blue underline without individual borders. Eight filters use light fills and explicit hover/focus feedback; alignment and hit areas remain intact. Other pages are unchanged. | `iec61850-server-borderless-header-comparison.png` |
| Consistent category layout (2026-09-09) | Both roles separate tabs from the card with 7 px spacing. Server card header shows IED, category and visible count; table remains in the card and simulation status remains in the footer. The server intentionally retains column filters instead of the client search/CDC controls. | `iec61850-server-client-tab-layout-comparison.png` |

## IEC 61850 client production page (2026-09-08)

**Result: passed; no open P0/P1/P2.** Reference and implementation are 1360 × 930 native Qt Quick at 1×, connected to the first IED with Indications selected. The prototype shows four fixed examples; the real test client used a local libiec61850 server and twelve signaling points in the SCL model. The count difference is expected.

- Evidence under `.build/iec61850-network-tests/tests/`: `iec61850-client-prototype.png`, `iec61850-client-page.png`, `iec61850-client-final-compare.png` (2720 × 930) and `iec61850-client-table-compare.png` (1524 × 488).
- Verified the one-row connection bar, group → IED navigation, independent full LD/LN/DO/DA model dialog, main table, point details, two-pane communication log, and scrollbar behavior without squeezing the actions. Columns: Description, Object Reference, FC, CDC, Value, Quality and Updated Time.
- SCL supplies description/CDC/basic type; MMS supplies value and quality. Online browsing without a model uses `—` for unknown metadata instead of inventing descriptions. Four point categories and report subscriptions follow the current IED. Real local protocol activity verified selection, confirm/control, setpoint and report paths, not mock operations.
- First capture had blank IED leaves (P1): a prototype array delegate did not match the production controller's named fields. Corrected `depth/label/expanded/icon`; retest showed PL2201, PT2201 and BCU2201 with addresses.
- Verified the retained theme and layout hierarchy: no substitute icons/imagery, elision and scrolling for dense cells, semantic color plus text for states.
- `iec61850clientcontroller`: 4 passed, 0 failed, 0 skipped (invalid endpoint, real local TCP/COTP/ACSE/MMS association, online model browsing, point categories, read, metadata fallback).
- `applicationnavigation`: 7 passed, 0 failed, 0 skipped (SCL description, three IEDs, category tabs, full model, local client/server, read, command/setpoint confirmation entry, report list and capture). No runtime QML warnings.
- P3 still out of scope: high DPI, Linux text rasterization and very large real station models; results cover the tested Windows viewport, not field scale.

## Communication Log Panel, third design review (2026-09-08)

**Result: passed for structure, styling and behavior; not a pixel match.** This review withdraws the earlier pass that only established paired event/frame linkage. Compare [the selected reference](images/communicationlog/reference.png) (1774 × 887) with [the expanded panel](images/communicationlog/linked.png) (1440 × 720) and [compact panel](images/communicationlog/compact.png) (1100 × 260). Expanded comparison scales the reference by approximately 0.8117 at 1×; the compact layout is independent. The state shows eight events, penultimate event selected, three related frames, third frame selected, and Summary open. Fixture counts and timestamps do not demonstrate field communication.

- P1 fixes: one communication-object selector, search and export; low-frequency actions under More. Typography 24/16/15 px for expanded title/section/body. Left and right detail offsets ≈504/382 px; header tiers 60/58/56/36 px, rows 37 px. Details use label/value groups and Summary, Raw Frame and Context tabs.
- P2 fixes: visible linked-filter token with clear action and View All Frames preserved. Widened columns and detail content so the selected event explanation is no longer cut off.
- Verified four columns per side, reusable themed assets, readable color/text, YaHei and Consolas, and realistic labels generated by adapters. The display reads Live Display rather than claiming acquisition is connected; Pause affects only display. Narrow mode keeps the event/frame switch; compact mode keeps approximately three rows and moves detail to a dialog.
- Built only `communicationlogtest`, `iec104servertest` and `applicationnavigationtest`, not the main app. `communicationlog`: 11 passed, including synchronized filtering, reset, linkage, missing relation, selection/clear, session/protocol separation, pause, repeated dialog toggles, wide/narrow/compact states and export. `iec104servercontroller` and `applicationnavigation` also ran and passed. No QML runtime warnings; a default Qt font-path notice remained with fonts loaded explicitly.
- P3/out of scope: minor font-rendering variation, Linux, high DPI and screen readers. No new protocol integration or parsing was introduced.

## IEC 61850 Client Prototype

**Comparison target**

- Source visual truth: `.build/iec61850-network-tests/tests/iec61850-workspace.png`
- Implementation screenshot: `.build/iec61850-network-tests/tests/iec61850-client-prototype.png`
- Combined comparison: `.build/iec61850-network-tests/tests/iec61850-client-design-compare.png`
- Viewport and pixels: source and implementation are both 1360 × 930 px at a 1360 × 930 Qt Quick window; density normalization was not required.
- State: source shows the IEC 61850 server with the Indications category selected; implementation shows the client connected to an IED with the Indications category selected. The feature content differs intentionally, so the comparison treats the source as the visual-system and four-remote information-architecture truth rather than requiring identical rows.

**Full-view comparison evidence**

- The implementation preserves the source hierarchy: page header, one-row primary toolbar, left navigation rail, dominant data workspace, right contextual detail, and a bottom communication-log region.
- Panel radii, one-pixel blue-gray borders, restrained shadows, light-blue selection, blue primary action, green connection state, and compact table density map to the existing Theme tokens and shared controls.
- The client now mirrors the source's four-remote hierarchy with Indications, Measurements, Controls and Setpoints tabs, while keeping report subscription as a fifth peer entry and preserving the point-details rail.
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
5. The workspace was reorganized into Indications, Measurements, Controls, Setpoints and Report Subscription. Read-only categories have separate ST/MX datasets, binary control retains SBO confirmation, and remote adjustment now has range validation, setpoint confirmation and readback. Post-fix captures show all five states without overflow.
6. Product review identified the deep protocol tree as unnecessary detail in the default task flow (P1 information-architecture issue).
7. The left navigation was reduced to remote group → IED leaves. IED selection now switches all four-remote/report content, while the former LD/LN/DO/DA hierarchy is available through a focused View Full Model dialog. Post-fix IED1 and IED2 captures show the simpler hierarchy and correct context switching without layout drift.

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

## IEC 61850 Client Typography and Shared Toolbar

Each review passed with no new P0/P1/P2 issue. The native test viewport was 1360 × 930 at 1×.

| Review | Verified result | Evidence |
| --- | --- | --- |
| IED tree (2026-09-08) | PL2201 Indications selected and connected. Tree 10 → 12 px, rows 26 → 30 px, all three IEDs visible. Search, title, status and table typography unchanged; no clipping/overlap. | Under `.build/iec61850-network-tests/tests/`: `iec61850-client-page-before-tree-font.png`, `iec61850-client-page.png`, `iec61850-client-tree-font-compare.png`. |
| Full model (2026-09-08) | PL2201 dialog open. Nodes 12 → 13 px, rows 30 → 34 px, search/support text 12 px. Dialog 520 × 610 → 620 × 660. Separate settings on `Iec61850NavigationTree` preserve the main tree's approved 12 px / 30 px. No clipping/overlap. | Under the same test folder: `iec61850-client-fullmodel-before-font.png`, `iec61850-client-fullmodel.png`, `iec61850-client-fullmodel-font-compare.png`. |
| Shared top area (2026-09-09) | Removed the large hero/module heading on both roles. Moved status pills into service/connection cards without modifying status bindings or semantic colors. Checked address/port, model loading, counters and connection/start controls for clipping, obstruction and alignment. | Under `.build/iec61850-network-tests/`: `iec61850-workspace.png`, `iec61850-client-page.png`. |

## Shared Control and Home Refinements (2026-09-08)

- **Native controls:** `AppTextField`, `AppToolButton`, `AppScrollBar`, `AppMenu`, `AppMenuItem` and `AppDialog` retained Qt behavior while unifying focus, disabled state, color and radius. Local overrides and native file selection retained. Buttons adopt primary confirm and outlined cancel. Specialized numeric, log, navigation and tab controls kept; no unused slider/radio control added. `styledcontrols` passed 4/4 (no failures/skips); inspected `.build/controlsqt610/remainingcontrols.png`. Communication log, SCD viewer, network helper and IEC104 client/server regressions passed. An unrelated concurrent IEC104 import include/QML-resource issue later blocked rerunning all build targets; this pass does not certify that merged work. Main app, Linux, high DPI and native chooser were not verified.
- **Shared form controls:** `AppCheckBox`, `AppSwitch` and `AppComboBox` preserve Qt Quick behavior plus unified selection, keyboard focus, disabled colors, partial-check states and editable/role-based combinations. Applied to IEC104, file analysis and network without removing specialized overrides. Tests covered mouse/Space, disabled/partial check, role selection, popup/cancel, empty model and editing; evidence at `.build/architecturetestsqt610/tests/styledcontrols.png`. Navigation, IEC104 client/server, network helpers and SCD passed. File module initially timed out at 20s; standalone completed all 22 checks and the unmodified CTest subsequently passed in 18.06s. Main app, Linux and high DPI not tested.
- **Home hierarchy:** remove hero/welcome above the tool cards; neutral 13 px descriptions, aligned IEC104 icon, and three/two/one column layouts. Removed hardcoded recent activity/workdir/runtime; at this historical stage, history had an empty state and IEC61850/103/frame monitor capabilities were incomplete. Independent navigation passed repeated use of six entries and card bounds at 1260/760/480 px (no failures/skips); `.build/architecturetestsqt610/tests/home-{1260,760,480}.png`. This replaced the old home mock data evaluation; no main app or DPI retest.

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

## Appendix: Standalone Protocol Tools and IEC 104 Command Card

Archived from the former root `design-qa.md` on 2026-10-24. External visual evidence is retained by filename only.

## Startup mode selector

- Source visual: external reference (not tracked), `exec-e09bc5f0-af48-4ecc-ad25-f503788b123e.png`
- Startup implementation screenshot: `.build/designqa/mode-selector-startup-only.png`
- Active-mode implementation screenshot: `.build/designqa/active-mode-titlebar.png`
- Implementation dimensions: 1440 × 900
- Captured states: PowerComm104 startup with IEC 104 client selected; workspace after entering IEC 104 simulated server mode
- P1 issues: none.
- P2 issues: none.
- The latest user-directed refinement intentionally removes the title-bar application icon, title-bar mode-switch action, remembered-mode option, and deferred-selection action.
- The selector remains mandatory on every launch and exposes only the two mode cards and the selected mode's primary entry action.
- After entry, the title bar displays `PowerComm104 · Server Simulator`; the mode selector cannot be reopened from the interface.
- Functional verification covers mandatory initial display, card selection, primary entry, current-mode title text, and absence of icon, switch, remember, and deferred-selection controls.

## Protocol application icons

- Approved source visual: external reference (not tracked), `exec-6cbeea71-94cf-4bd4-9fe9-10038c578836.png`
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

- Source visual truth: external reference (not tracked), `exec-ccec496c-3645-46a0-b2c8-63f05a5d3e83.png`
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

## IEC 104 Command/Feedback Card

**Result: passed after focused and ordinary-point comparisons.** The source was an existing local web prototype. External defect captures were not committed; original filenames: `codex-clipboard-4dd8f9c1-ae68-45de-89e9-358415e2a785.png`, `codex-clipboard-ba395f77-309c-4302-87b2-58a3139e69a2.png` and `codex-clipboard-6431f29d-3b41-4706-ad68-10bfec60d33e.png`.

- Evidence: `.build/conformance-command-grid.png`, `.build/conformance-command-grid-comparison.png`, `.build/conformance-normal-spaced.png` and `.build/conformance-normal-spacing-comparison.png`.
- Light theme, Type 45 single command, listener stopped; source 1046 × 133, implementation 1360 × 860 and focused crop 970 × 111 at 1×. Focused crops keep original size without interpolation.
- P1: command, feedback and initial value did not align. Nested layouts still missed the baseline. A single adaptive three-column grid aligned the headings, inputs and descriptions.
- P2: Restore Default Address only reset command IOA. Restore Defaults also resets input radix, feedback IOA and initial feedback value. Automated tests cover the complete reset for control and setpoint.
- P1: ordinary indication/measurement IOA grew across the card after grid unification. Capped it at 560 px aligned left while retaining the adaptive grid for command/setpoint cards.
- P1: reset action and top edge were too tight in the ordinary-point card. Added 4 px separation above, 10 px internal top/side padding and a fixed trailing spacer. The normal-point screenshot verifies the balanced fields and action padding.
- Typography and semantic colors retain Theme tokens; no new images, icons or fonts. Both targeted screenshots and corresponding automated checks passed; no remaining P0/P1/P2 issues in the reviewed scope.
