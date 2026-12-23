# Vectrune mobile workspace

Self-contained mobile UI for the Vectrune tuning workspace.

## What it does
- Fixed header, game selector, vehicle sheet, objective grid, horizontal category nav, contained panel scroll, fixed Generate action, bottom nav.
- Loads the 6 community-reported FM2023 pilot vehicles only. FH6 is disabled.
- Generate Tune mirrors the experimental heuristics in `core/src/calculations.cpp`. All outputs are estimated / low confidence. Missing inputs stay unsupported.
- No fabricated vehicles or verified ranges.

## Run
Open `index.html` in a browser, or:
```
python3 -m http.server 5173
```
Then visit the served `app/` path.

## Engine
Native path remains the C++17 core and version-1 C ABI. This browser layer does not replace it. iOS/Android builds are not verified here.
