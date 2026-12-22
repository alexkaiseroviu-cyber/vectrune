# Prompt for a UI design agent: interactive app prototype for Vectrune

You are a senior product designer and front-end engineer. Build an interactive, clickable prototype of a mobile tuning app for Forza racing games. The prototype is for design review and usability testing. It is not the production app.

## Deliverables
1. `prototype/index.html`: one self-contained HTML file (inline CSS and JavaScript, no build step, no network calls). It must work offline in a mobile-sized viewport (390 x 844) and scale to desktop with a phone frame.
2. `prototype/tokens.json`: design tokens (colors, type scale, spacing, radii, motion durations).
3. `prototype/SCREENS.md`: one section per screen with: purpose, components used, states (empty, loading, error, offline, success), and navigation targets.
4. `prototype/FLOWS.md`: the user flows listed below as numbered steps with the screen each step is on.
5. `prototype/ASSUMPTIONS.md`: every assumption you made, and every place where real game values would be needed later.

## Product context (read carefully)
- Vectrune helps players tune vehicles in Forza games. It generates a baseline tune from a vehicle build, lets the user adjust balance controls, and explains every value.
- Core differentiator: every value shows WHY it has that value (a reason) and WHERE the data came from (a provenance badge: verified in game / verified official / community / estimate / unknown). Design this as a first-class element, not an afterthought.
- Values are only trustworthy for a specific game, version, and car. The UI must always show the game and game version the tune is for.
- Unknown or unverified values are shown as "Unknown" or with a visible unverified badge. Never render a blank that looks like zero.
- The pilot data is not yet verified. Every number in the prototype is a PLACEHOLDER. Label every placeholder value visibly as "Placeholder" in a debug toggle, and include a banner on the first screen that says so.

## Hard constraints
- Do NOT copy the look, layout, copy, or naming of any existing commercial tuning app. Use the screenshots the owner provided only as a functional reference (which controls exist, what information is shown). Create an original visual identity.
- Do NOT use the names "ForzaTune" or "ForzaTune Pro" anywhere in the prototype. Use "Vectrune" and neutral labels.
- Do NOT use the Forza logo, car brand logos, or game artwork. Use neutral placeholder icons.
- Do NOT invent or imply real game values as correct. Placeholder numbers are fine if labeled.
- Accessibility: WCAG AA contrast, touch targets at least 44 x 44 px, labels on every control, keyboard navigation for desktop, Dynamic Type friendly (use relative units), reduced-motion support.

## Screens to build (all reachable and interactive)
1. **Onboarding / placeholder banner**: short, skippable. Explains that values are placeholders until verified.
2. **Garage (home)**: list of saved vehicles, each with game and game version badge, PI, and drivetrain. Empty state with a call to action. Search and filter by game.
3. **Vehicle picker**: choose a game first, then a vehicle. Show only vehicles that exist for the chosen game. Show a provenance badge on each vehicle record.
4. **Build input**: fields for vehicle (from picker), weight with unit toggle (kg/lb), front weight percentage with validation (must be between 0 and 100 exclusive), performance index (100 to 999, with a helper line saying the number follows the class letter, e.g. A700), drive type segmented control (FWD/AWD/RWD), installed suspension level (Stock/Sport/Race/Rally, as a menu), tire width front and rear entered separately, and an option to include gearing. Inline validation messages appear as the user types. CALCULATE is disabled until the form is valid and shows why.
5. **Tune type picker**: road/track, touge, drag, drift, rally, off-road, with a short description of each. Disciplines are shown only when supported for the chosen game (use placeholder support flags).
6. **Tune results**: sections for tire pressure (front/rear), camber, toe, caster, anti-roll bars, springs, ride height, damping, aero, brakes, differential, gearing. Each value row shows: the value, a unit, a range bar showing where it sits within its allowed range, a provenance badge, and an info button that opens the reason sheet. A floating action button opens customization.
7. **Reason sheet** (bottom sheet): opens from any value. Shows the reason text (placeholder), the rule IDs used, the data record IDs, the confidence level, and a "Copy to clipboard" action.
8. **Customize tune**: five balance controls: overall balance, turn entry balance, turn exit balance, ride stiffness, roll stiffness. Each has a slider, +/- step buttons, a numeric field that accepts typed input and validates against the range, and labels for the two ends (understeer/oversteer, softer/firmer). Show which underlying settings each control changes (for example, "changes: front and rear anti-roll bars, springs") as a line under the slider. Include "Reset this control" and "Reset all". Changes update the results live, with an undo stack of at least 20 steps.
9. **Handling diagnosis wizard**: step-by-step. Step 1: pick a symptom (understeer, oversteer, braking instability, slow response, twitchy or sliding). Step 2: pick the corner phase (entry, mid-corner, exit). Step 3: show ranked suggested changes, each with its reason and a "Apply" button that routes through the customize screen so the user sees the change. Include a "Test drive checklist" tab with checkable items.
10. **Test log**: record a test run: route, conditions, assists, notes, lap time (optional), and attach the tune version used. A simple list and a detail view.
11. **Tune library**: saved tunes grouped by vehicle. Actions: duplicate, rename, tag, delete (with confirmation), export, import. Show each tune's game version and data version.
12. **Compare**: pick two tunes, see a per-value diff table. Changed values highlighted, unchanged values dimmed. Filter to changed only.
13. **Import / export**: a sheet with a file preview. Show errors clearly when a file is from an unsupported version.
14. **Settings**: units (metric/imperial, PSI/bar, kg/lb), display precision, colour theme (light, dark, system), show provenance badges toggle, placeholder mode toggle, about and data sources (list placeholders).
15. **Error and offline states**: a screen or banner for "data package missing", "file invalid", and "no network (offline mode works)".

## Required states to demonstrate (each must be reachable from a visible control)
- Empty garage, no tunes saved, no test logs.
- Invalid build input (each validation message shown at least once).
- Out-of-range balance control value (with the range shown).
- Unknown value rendered as "Unknown" with the unverified badge.
- Loading state during calculation (a short simulated delay, which must be cancelable).
- Calculation error.
- Import error.

## Core user flows (must work end to end in the prototype)
- Flow A (first tune): onboarding → garage → vehicle picker → build input → tune type → calculate → tune results → open a reason sheet → save tune.
- Flow B (adjust): tune results → customize → change overall balance → see results change → undo → reset all → done.
- Flow C (diagnose): garage → tune → diagnosis wizard → pick understeer → entry phase → review suggestions → apply one → customize screen shows the change.
- Flow D (compare): library → select two tunes → compare → filter to changed values.
- Flow E (import error): library → import → choose a file with a bad version → see a clear error with a way out.

## Interaction and visual quality bar
- All controls respond to tap, click, and keyboard. Focus rings are visible.
- Sliders support drag, click on track, and arrow keys (step size set by the control's step).
- Transitions 150 to 250 ms, disabled under reduced motion.
- Dark theme first; light theme must also pass contrast checks.
- No layout shift when values change length (tabular numerals for numbers).
- Test on a 390 px wide viewport and a 1280 px wide viewport. Nothing overflows.

## Content rules
- Short labels. No marketing copy in the app screens.
- Reason text must be a sentence that names the game setting and the direction of change (for example, "Raising front anti-roll bars makes the car understeer more on corner entry"). Placeholder reason text must say "PLACEHOLDER REASON" in the debug view.
- Use a single unit system per screen and show the unit next to every number.

## Quality checks before you finish
- Open the HTML file and click through all five flows. List any flow that fails.
- Run a contrast check on every text/background pair in `tokens.json` and report the failing pairs.
- Confirm no competitor name or logo appears in any file.
- Confirm every number that could be mistaken for real game data is labeled PLACEHOLDER.

## Report back with
1. The file list.
2. Flows A to E: pass or fail, with the step that failed.
3. Contrast failures.
4. The assumptions list.
5. Anything you could not build, and why.
