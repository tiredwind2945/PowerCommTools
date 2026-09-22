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
