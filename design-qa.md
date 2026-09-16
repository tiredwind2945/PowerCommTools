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

final result: passed
