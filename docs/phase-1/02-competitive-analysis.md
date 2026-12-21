# 02 — Competitive Analysis: ForzaTune Pro

Evidence tags are defined in `01-product-vision.md`. Sources are listed in `references.md` as `[R#]`.

## Method and limits
- The app itself was **not** run. No device, account, or purchase was used. Capabilities come from the developer's listings, the developer's website, store version histories, and user reviews.
- Developer claims are **[OG]/developer claim**, not verified capability. Reviews are anecdotal and are labeled as such.
- Third-party aggregators of reviews ([R4], [R5]) are weak evidence. They are used only to identify recurring themes, not facts.
- Evidence tags: a developer claim corresponds to [OG]-type statements (company-written, unverified here); a user report corresponds to [CO]. Neither is a verified capability ([VF]).
- Third-party tuning sites such as Apex Tune Hub [R34] exist in the same space. They were not assessed in depth.
- Store prices and vehicle counts differ across storefronts and dates. They are recorded as observed, not reconciled.

## What the public record says ForzaTune Pro does

| Area | Public claim | Source(s) | Evidence class |
|---|---|---|---|
| Games | Forza Horizon 6, Forza Motorsport (2023), Forza Horizon 5, Forza Horizon 4, Forza Motorsport 7, most FH3/FM6 cars | [R2], [R3] | Developer claim |
| Vehicle count | "1,540+" (Play), "1,550+" (App Store), "1,200+" (third-party mirror, older) | [R2], [R3], [R12] | Developer claim; counts disagree |
| Inputs | Copy several car details from the game (weight, distribution, PI, drive type, upgrades, suspension type) | [R1], [R3] | Developer claim |
| Tune types | Road/track, drift, drag, rally/snow, off-road, touge, time attack, highway | [R2], [R3] | Developer claim |
| Balance controls | Overall balance, turn-entry balance, turn-exit balance, ride stiffness, roll stiffness | [R2], [R3] | Developer claim |
| Gearing | Gearing calculator (Pro); match ratios to engine swaps and power upgrades | [R2], [R3] | Developer claim |
| Storage | Save, edit, search, export, import; no account required | [R2], [R3] | Developer claim |
| Track tuning | "Track-specific tunes for Motorsport" | [R1] | Developer claim; depth unknown |
| Tire model | "More advanced tire pressure model" (FH5 update) | [R2] version history | Developer claim |
| Formula basis | "Formulas based on years of expert tuner feedback"; model built from inputs and vehicle/track type | [R3], [R5] | Developer claim; method not published |
| Pricing | One-time purchase, $5.99 USD (website); App Store prices differ by storefront (£5.99, €6.99, AU$9.99 observed) | [R1], [R2] | Observed; inconsistent |
| Updates | "Free monthly updates" for new cars and tracks | [R2], [R3] | Developer claim |

## What user reviews report (anecdotal, mixed)

| Theme | Reported by | Evidence class |
|---|---|---|
| Good base tunes and a useful learning tool for beginners | [R2], [R6] | User opinion (mostly positive) |
| Tunes not always accurate; need manual fine-tuning | [R4] (aggregated), [R6] | Community observation |
| Gearing issues; single tire size input only (front and rear tire sizes can't differ) | [R3] review (Sept 2026), [R2] review | Community observation (one or two reviewers) |
| Power-band input difficult for some cars (example given: a single-gear EV) | [R2] review | Community observation |
| Suspension settings not always possible in-game for some cars | [R4] (aggregated) | Community observation |
| Saved tunes disappeared after device change | [R4] (aggregated) | Community observation; needs check |
| Tuning values not matching in-game settings | [R4] (aggregated) | Community observation; needs check |
| iPhone build cannot enter decimals (reported) | [R2] review | Community observation; may be fixed |
| Mid/rear-engine cars with ≤43% front weight bounce under acceleration | [R2] review | Community observation; attributed by reviewer to the game's physics |
| Some users report tunes are slower than the game default; others report improvement | [R6] Reddit thread | Conflicting community reports; no controlled test found |
| Price and subscription complaints | [R5] (aggregated) | Community observation; conflicts with "one-time purchase" |

## Gap analysis: what we can credibly beat
Each item is a hypothesis until tested. None is a verified advantage.

1. **Explainability** (UH): ForzaTune Pro's sliders are described as "balance" and "stiffness" controls. The public record does not show per-setting reasoning. Test: P7 usability study.
2. **Gearing inputs** (CO): reviewers report single-tire-size input and power-band problems. Our model should accept separate front and rear tire sizes and validated power bands.
3. **Data provenance** (UH): no public statement of per-vehicle source or confidence. We can publish it.
4. **Reliable storage and migration** (CO): reported lost tunes. Versioned export and migration tests (P8) address this directly.
5. **Telemetry-linked validation** (EA): no ForzaTune Pro telemetry feature was found. Telemetry tools exist from other developers ([R19], [R20], [R32], [R33]), so this is a crowded space; our advantage would come from linking telemetry to a specific tune change, which is not confirmed to exist in any product.
6. **Transparency about accuracy** (EA): publish test methodology and results, including negative results.

## Where we are not yet able to compete
- Vehicle count. Counts are developer claims; we have no verified figure.
- Brand, distribution, and install base. ForzaTune Pro has large review counts (App Store 368 ratings; Play 1.5K reviews, per [R2], [R3], [R4]). We start from zero.
- Update cadence. Monthly updates are claimed; we have not measured theirs.

## Feature comparison matrix

Columns follow the Phase 1 brief. "ForzaTune Pro capability" uses: **Claimed** (developer claim), **Reported** (user report), **Absent** (not found in any public source — which is not proof of absence), **Unknown**.

| Feature | ForzaTune Pro capability | Evidence | Our planned capability | Competitive opportunity | Implementation complexity | Validation difficulty | Priority |
|---|---|---|---|---|---|---|---|
| Vehicle database | Claimed 1,540–1,550+ cars | [R2], [R3] | Per-game, provenance-backed records; start with 20 verified cars (P3) | Verified accuracy over count | L | L | P1 |
| Supported games | Claimed FH6, FM2023, FH5, FH4, FM7 | [R2], [R3] | FM2023 first, then FH6, then FH5 | Clear per-game matrix | M | M | P1 |
| Vehicle input | Manual copy of car details | [R1], [R3] | Optional auto-fill from Data Out (FH6 documented [R7]) with user confirmation | Fewer entry errors | M | M | P1 |
| Upgrade modeling | Claimed; tuning unlocked by parts | [R2], [R11] | Per-part availability with reason shown when a control is locked | Explains locked controls | H | H | P1 |
| Tune generation | Claimed baseline from formulas | [R3] | Rule-based baseline with per-value reasoning | Explainable output | M | H | P1 |
| Tires (pressure, compound) | Pressure model updated (FH5) | [R2] | Pressure and compound per axle | Per-axle control | M | H | P2 |
| Gearing | Calculator (Pro); power-band input; single tire size reported | [R2], [R3], [R4] | Separate front/rear tire sizes; validated power band; per-gear for race transmissions | Fixes reported gaps | M | M | P1 |
| Alignment | Claimed | [R2] | Camber, toe, caster per axle | Parity | M | M | P2 |
| Anti-roll bars | Claimed | [R2] | Per-axle stiffness with reasoning | Parity + explanation | M | M | P1 |
| Springs and ride height | Claimed | [R2] | Per-axle rate and height; level-height check | Parity | M | M | P1 |
| Dampers | Partially described ("ride stiffness") | [R1] | Per-axle rebound and bump | Finer control | M | H | P2 |
| Aero | Claimed, but one reviewer says aero is missing | [R2] vs [R4] | Per-axle downforce, FH6 per-car aero | Conflict to resolve in P1 research | M | M | P2 |
| Brakes | Claimed | [R2] | Balance and pressure | Parity | M | M | P2 |
| Differential | Claimed | [R2] | Accel and decel; AWD center where supported | Parity | M | M | P2 |
| Discipline presets | Road/track, drift, drag, rally, off-road, touge, time attack | [R2], [R3] | Same set, verified per game before release | Verified presets | M | H | P2 |
| Track-specific tuning | "Track-specific tunes" for Motorsport | [R1] | Track data (surface, corner types) | Depth to be tested | H | H | P3 |
| Balance sliders | Overall, entry, exit, ride, roll | [R2] | Same sliders, each showing the underlying settings it changes | Transparency | M | M | P1 |
| Tune storage | Save, search, export, import | [R2], [R4] | Versioned, open export format, migration tests | Reliability | M | L | P1 |
| Telemetry import | Not found in public listings (Absent) | — | FH6 Data Out import (P12) | Link telemetry to tune changes | M | M | P2 |
| Optimization | Unknown | — | Constrained search, only after in-game validation | Conditional | L | H | P3 |
| Symptom diagnosis | Unknown (education via slider text) | [R2] | Symptom → ranked changes with reasons | Diagnosis | M | H | P2 |
| Platforms | iPhone, iPad, Mac (macOS 11+, M1), Android | [R2], [R3] | iOS first; Android later | Platform parity later | M | L | P2 |
| Offline use | Unknown | — | Offline core calculations | Unknown benefit | L | L | P1 |
| Price model | One-time $5.99 (site); subscription complaints | [R1], [R5] | Undecided; must not be stated until decided | — | — | — | — |

## Strongest differentiation paths (ranked by engineering leverage)
1. Explanations tied to specific game settings and to measured effects (requires P5, P10, P11).
2. Per-game, provenance-backed data with visible confidence (requires P2, P3).
3. Correct gearing inputs for separate front and rear tires, and validated power bands (P9).
4. Reliable storage and migration (P8).
5. Published benchmark methodology, including negative results (P11).

Each path is a hypothesis to be tested in Phase 3 onward. None is claimed as achieved.
