# Design QA

## Comparison target

- Source visual truth: `C:\Users\wangjun\Downloads\ChatGPT Image 2026年9月5日 20_37_10.png`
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

final result: passed
