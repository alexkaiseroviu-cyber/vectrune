# Prototype review: vectrune-prototype.zip

Reviewed in a real browser (Chromium, driven via CDP), served over local HTTP, after two fixes (below). The prototype was NOT reviewed as-shipped: it was unrenderable on arrival.

## Verdict
Usable for design review after fixes. Two defects found: one fatal (whole app blank), one broken feature (Duplicate). Both fixed and re-verified.

## Defects found

### 1. FATAL: the entire app rendered nothing (fixed)
`node --check` on the extracted script: `SyntaxError: Identifier 'undo' has already been declared`. `undo` was declared as a variable (`let ... undo=[]`) and again as a function (`function undo(){...}`), so the single `<script>` block failed to parse and no screen rendered at all: no onboarding, no garage, nothing.
Fix: variable renamed to `undoStack`, function renamed to `undoStep`, all references updated. `node --check` passes now.

### 2. Duplicate button threw ReferenceError (fixed)
The library card's Duplicate handler referenced the render-time loop variable `t` from inside an onclick attribute string, which evaluates in global scope where `t` is undefined. Confirmed live: clicking Duplicate pushed `Uncaught ReferenceError: t is not defined` and added no tune.
Fix: bake the card index into the handler (`tunes.push({...tunes[${i}]})`). Verified: two tunes after one click, no errors.

## Deviations from the design-agent prompt
- CALCULATE stays enabled while the build input is invalid. The prompt required it disabled with a reason. (Inline validation messages themselves work and show correct range text.)
- The compare screen's "Changed only" checkbox hides only rows containing the text "UNCHANGED"; in the demo every row differs, so the filter is a no-op. Acceptable as a demo, not a real filter.
- tokens.json contains no light-theme palette; only the dark set exists. Contrast was verified for the dark set only.

## What passed (verified in the live page)
- Flow A: onboarding → garage (empty state + CTA) → picker (game first) → build input → discipline → cancelable simulated calculation → results → reason sheet → save → library. All steps reachable and working.
- Build validation: weight 6000 → inline message "Weight must be 1000–5000 kg"; 1500 → "Build valid".
- Placeholder discipline: every value shows "ESTIMATE · PLACEHOLDER"; Unknown values (Aero, Gearing) render as "Unknown" with an "UNKNOWN · UNVERIFIED" badge, not as a blank or zero.
- Reason sheet: reason text, rule ID, data record, confidence, provenance, copy, close.
- Flow B: 3 slider changes → "Undo history: 3/20"; Undo → 2; Reset all → zeros; Done → results.
- Flow C: symptom → phase → suggestion with reason → Apply routes to Customize.
- Flow E: import shows preview with "Format version: 999 · unsupported" and an explicit import error, with a way back.
- Settings: theme switch works (light/dark), placeholder-mode toggle works, data-package-missing state exists (as a demo alert).
- Contrast (WCAG AA, computed from tokens.json): text/panel 16.6, muted/panel 8.6, accent/panel 8.7, error/panel 8.0 — all pass for normal text.
- No competitor names or logos anywhere ("Forza Motorsport (2023)" appears only as a game title in the picker — nominative use).
- Console: no errors after the fixes.

## Not verified (be honest)
- No manual visual pass on a physical phone; all checks were programmatic DOM/text checks plus computed tokens.
- No keyboard-only pass (tab order, focus rings).
- Export download and import error were observed as UI states only; the JSON export was not round-tripped.
- Undo history cap (20) was not exercised at the cap boundary.
- Touch target sizes were not measured.