# 04 — Forza Game Compatibility

Scope: Forza Motorsport (2023), Forza Horizon 6, Forza Horizon 5, Forza Horizon 4, Forza Motorsport 7.
Only FM2023 and FH6 were researched in depth in Phase 1. FH5, FH4, and FM7 are listed but **not researched** beyond telemetry format references.

## Verified official information (strongest evidence)
- **FH6 Data Out** is a fixed 324-byte UDP packet, one-way, sent at the game's frame rate, enabled in Settings > HUD and Gameplay [R7]. The official page says "avoid ports 5200 through 5300" [R7].
- Data is sent only while the player is driving. Not during menus, pauses, replays, or after a race [R7].
- FH6 has three fields not in FM: `CarGroup`, `SmashableVelDiff`, `SmashableMass`, inserted after `NumCylinders` [R7].
- FH6 Data Out carries `CarOrdinal`, `CarClass` (0–7), `CarPerformanceIndex` (100–999), `DrivetrainType` (0 FWD, 1 RWD, 2 AWD), `NumCylinders`, tire slip ratio/angle/combined slip, suspension travel, tire temperatures, power, torque, boost, lap times, and player inputs [R7].
- FH6 cars use **individually set-up Forza Aero** and cosmetic tire wear, per Forza's own announcements [R13].
- FM tuning categories (FM7 support article, which lists the same categories as FM2023 community guides): tires (pressure), gearing (Sport: final drive; Race: per gear), alignment (camber, toe, caster), anti-roll bars (front/rear), springs (front/rear stiffness, ride height), damping (rebound/bump), aero (front/rear downforce), brakes (balance, pressure) [R10].
- Tuning options unlock by installed part level: Sport (partial) or Race (full). Tire pressure needs no parts [R10]. FM upgrade levels: ARBs at Car Level 4; springs and dampers at Car Level 8 [R11].
- FM at release had **no drag or drift game modes**. Drag tires and drift suspension are upgrades usable in meetup lobbies [R14].

## Conflicting or unverified information
- **Data Out packet size for FH4/FH5.** Official FH6 doc gives 324 bytes [R7]. A third-party table lists 311 bytes for FH4+ "Car Dash" [R17]. A different third-party reference lists 324 for FH4/5/6 [R18]. Official FH4/FH5 documentation not retrieved. **Action:** verify with official docs and a captured packet before shipping any parser for those games.
- **Data Out size for FM2023.** Third-party sources give 331 bytes (Car Dash) [R18]. The official FM Data Out page was not retrieved (the extract returned the support homepage) [R8]. **Status: unverified.**
- **Data Out port.** The official FH6 page says to avoid 5200–5300 [R7]. Several third-party tools default to 5300 [R19], [R20]. This conflicts. **Action:** our app must not default to 5300; it must let the user choose a port and warn if it falls in the official avoid range.
- **"Forza Motorsport 8"** appears in third-party telemetry tables [R17]. Not confirmed as a distinct release or as a naming error for FM2023. **Action:** verify before listing.
- **FH6 tuning numbers.** Community guides list tire pressure in the range 1.0–3.8 bar [R21] and ranges such as 6–10 gears [R21]. These come from unofficial sources. The official-looking FH6 wiki states specific PSI and spring values are "TBD" [R15]. **Status: unverified.**
- **FM2023 numeric ranges.** Community tables list ARB range 1–65 and ride height 2–8 in, with explicit "estimated" flags [R22]. A forum thread cited in [R22] gives the same ARB range. No official per-parameter ranges were found. **Status: unverified.**

## Game compatibility matrix

Status key (shorthand for the tags in `01-product-vision.md`): **V** ≈ [VF]/[OG] (verified against an official source); **C** ≈ [CO] (community or third-party); **U** = unverified (no usable source yet); **—** = not researched. None of these is an [EX] or [CE] result. Notes: the official FH6 release notes [R38] list content and bug fixes only; they show no tuning changes.

| Game | Parameter | Available tuning controls | Upgrade requirement | Known differences | Verified information source | Confidence | Remaining research |
|---|---|---|---|---|---|---|---|
| FM2023 | Tire pressure | Pressure per tire | None | Pressure rises with heat [R10, FM7] | FM7 official support [R10] | C (FM7 doc; FM2023 not confirmed) | Confirm FM2023 official tuning page |
| FM2023 | Gearing | Sport: final drive; Race: per gear | Sport or Race transmission | Per-gear only with race transmission [R10] | FM7 official [R10] | C | Confirm FM2023 behavior |
| FM2023 | Alignment | Camber, toe, caster | Sport (partial) / Race (full) | Affects turn-in and stability [R10] | FM7 official [R10] | C | Confirm ranges and units |
| FM2023 | Anti-roll bars | Front and rear stiffness | Car Level 4 upgrade [R11] | Higher = stiffer [R10] | FM official [R11], [R10] | V (existence), U (range) | Measure numeric range in-game |
| FM2023 | Springs / ride height | Front/rear stiffness, ride height | Car Level 8 [R11] | Ride height must be level front/rear [R27] | FM official [R11], [R10] | V (existence), U (range) | Measure range; test level check |
| FM2023 | Dampers | Front/rear rebound and bump | Car Level 8 [R11] | Adjustment order (community method) [R27] | FM official [R11] | V (existence), C (method) | Verify adjustment order |
| FM2023 | Aero | Front/rear downforce | Aero parts | Downforce reduces top speed [R10] | FM7 official [R10] | C | Confirm FM2023 |
| FM2023 | Brakes | Balance, pressure | Race brakes (assumed) | Used for weight transfer [R10] | FM7 official [R10] | C | Confirm upgrade gating |
| FM2023 | Differential | Accel/decel lock | Race diff (assumed) | Entry and exit behavior [R27] | Community [R27] | C | Confirm FM2023 |
| FM2023 | Drag/drift | Drag tires, drift suspension as upgrades | Upgrade only | No drag/drift modes at release [R14] | Forza news [R14] | V | Track later changes |
| FM2023 | Data Out | Car Dash format required | Enable in HUD/Gameplay | Packet size unverified (331 in third-party) [R18] | Official FM page not retrieved [R8] | U | Fetch official doc; capture packet |
| FH6 | Tire pressure | Front/rear pressure | None listed by community | Lower = more contact patch [R15] | Community [R15] | C | Confirm in-game; find official ranges |
| FH6 | Tire compound | Race soft/medium, drag, all-terrain, semi-slick | Race tires | Compound matters more than pressure [R15] | Community [R15] | C | Confirm compound list |
| FH6 | Gearing | Final drive; individual gears (6–10 speeds) | Sport or Race transmission | Final drive first [R16] | Community [R16], [R21] | C | Confirm speed counts |
| FH6 | Alignment | Camber, toe, caster | Race Springs & Dampers [R16] | — | Community [R16] | C | Confirm |
| FH6 | Springs / ride height / damping | Spring rate, ride height, damping | Race Springs & Dampers; Rally/Off-road where supported [R16] | Rally/off-road ranges differ | Community [R16] | C | Confirm ranges |
| FH6 | Anti-roll bars | Per-axle stiffness | Race ARB [R16] | — | Community [R16] | C | Confirm |
| FH6 | Brakes | Balance, pressure | Race brakes [R16] | — | Community [R16] | C | Confirm |
| FH6 | Differential | Accel/decel bias; front/rear sections only on FWD/RWD (no center diff) | Race diff [R16] | AWD: front and rear sections [R21] | Community [R16], [R21] | C | Confirm AWD center behavior |
| FH6 | Aero | Individually set front/rear aero per car | Adjustable aero upgrades | Per-car aero is official [R13] | Forza news [R13] | V (per-car aero), C (controls) | Confirm controls |
| FH6 | Tire wear | Cosmetic | — | Official says cosmetic [R13] | Forza news [R13] | V | Confirm no physics effect |
| FH6 | Data Out | Fixed 324-byte packet, one-way UDP | Enable Data Out | Port 5300 conflict (see above) | Official [R7] | V | Capture live packet |
| FH6 | Drag tire physics | Changed in a June update, per a third-party guide [R35] | — | Existing tunes keep PI but lose corner grip [R35] | Third-party [R35] | U | Verify in-game |
| FH5 | All | — | — | — | — | — | Research in Phase 3 |
| FH4 | All | — | — | — | — | — | Research in Phase 3 |
| FM7 | All | Sled 232 bytes; Dash 311 bytes (third-party) [R18] | — | — | Third-party [R18] | U | Research |

## Inaccessible or hard-to-verify mechanics
- Physics internals (tire model, damping curves, aero curves) are not published by Turn 10 or Playground. Any model of them is an estimate.
- Exact numeric ranges and step sizes per parameter per car. Not in official sources.
- Whether a given game build changed a value without notice. Requires version tagging on every record.

## Empirical verification methods
1. **Range probing**: in the game, step a slider through its full range and record the displayed value, using screenshots and a step log.
2. **Round-trip check**: enter a value in the app's output, apply it in-game, screenshot the menu, and compare.
3. **Data Out capture**: record a session with Data Out enabled. Verify the packet size, field offsets, and `CarOrdinal` against known cars.
4. **Behavior test**: change one setting, repeat a fixed route, and log the effect. See `08-optimization-and-validation.md`.
