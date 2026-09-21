# IEC104 服务端规约测试配合工具 · Design QA

- Source visual truth: `C:\Users\15717\.codex\generated_images\01a0c22f-e1bb-7870-b852-79e1c3ad12f2\exec-d1d7d6a0-3ae2-4a82-b4e5-ab5290494c4a.png`, plus the user's requested delta: remove the product sidebar and make the listening card expand while disconnected, auto-collapse after connection, and manually expandable.
- Implementation: `http://127.0.0.1:4173/`
- Implementation screenshot: captured from Codex in-app Browser tab 1; the browser backend did not expose a persistent filesystem path for the capture.
- Source pixels: 1487 × 1058.
- Browser capture pixels: 1018 × 958, device scale factor 1.
- State checked: initial disconnected/expanded; waiting; connected/auto-collapsed; connected/manually expanded; data sent/log-linked; light theme; dark theme; theme menu open.
- Primary interactions tested: start listening, automatic collapse after connection, expand details, collapse details, send test data, event-to-frame linkage, light/dark theme switching, theme persistence after reload.
- Browser console errors: none.

## Full-view comparison evidence

The standalone implementation preserves the selected mock's light blue-white palette, card radii, compact controls, two-column capability/upload composition, horizontal test progress, and split event/frame log. The former PowerCommTools navigation is intentionally removed. The resulting content uses the reclaimed width for the test workspace without introducing a replacement sidebar.

The connected compact state presents one green status line with the laboratory session and an explicit expand affordance. Expanding restores the original configuration-card footprint and exposes the stop-listening action. The main upload action remains the only filled primary button.

## Focused-region comparison evidence

- Listening region: verified expanded and compact captures; automatic state transition and the manual expand/collapse affordance are visible and keyboard-accessible buttons.
- Data upload region: verified Type ID, SQ, object count, COT, CA, IOA, state, QDS, and TEST controls retain the selected mock's hierarchy.
- Communication log: verified the existing two-pane pattern, selected event highlight, RX/TX badges, linked frame count, and post-send event insertion.
- Theme control: verified the rightmost 40 × 32 palette button, right-aligned 200 px menu, current-item checkmark, complete dark token coverage, and return to the light default state.

## Findings

- No actionable P0, P1, or P2 visual or interaction differences remain for the requested prototype scope.
- P3: at narrower desktop widths the log toolbar becomes dense before the 980 px minimum layout width; acceptable for this desktop-oriented review prototype.

## Comparison history

1. Initial browser pass showed the full listening configuration, disabled send action, empty communication log, and no console errors.
2. Connected pass confirmed automatic listening-card collapse, populated STARTDT events/frames, and the enabled send action.
3. Interaction pass confirmed manual expand/collapse and that sending M_SP_NA_1 advances progress and links the new event to its TX frame.
4. Theme pass confirmed the PowerComm104-style palette menu, light/dark switching, persisted selection, no clipped header control at the review viewport, and no browser console errors.

## Implementation checklist

- Standalone layout without product navigation: passed.
- Full disconnected listening configuration: passed.
- Automatic connected-state collapse: passed.
- Manual expand and collapse: passed.
- Data-send workflow and log linkage: passed.
- Light/dark theme switching and persistence: passed.
- Build and browser console checks: passed.

final result: passed
