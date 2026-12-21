# 05 — Vehicle and Upgrade Data Research

## Summary
No vehicle data was imported in Phase 1. This document establishes what sources exist, what each can supply, what rights questions remain, and how data will enter the system with provenance.

## Source inventory

| Source | Provides | Status | Notes |
|---|---|---|---|
| Forza Data Out (in-game) | `CarOrdinal`, `CarClass`, `CarPerformanceIndex`, `DrivetrainType`, `NumCylinders`, power, torque, tire data, speed | Available for FH6 (official) [R7]; FM2023 and FH4/5 unverified | Only for the user's own game session. Best source for identity and PI. |
| In-game menus (manual observation) | Stock values, upgrade availability, slider ranges | Available to anyone with the game | Slow; needs a recording protocol and screenshots. |
| ManteoMax spreadsheets | Car list with PI, class, weight, front weight %, track width, tire sizes, engine data, aspiration, drive | Publicly viewable Google Sheets for FM, FH6, FH4, FM7, FM5, FH2 [R23] | Reuse rights not stated beyond "free to view and download." **Permission required before any import.** Good fields list, which is useful for schema design. |
| Forza Support articles | Tuning categories, upgrade levels | Official [R9]–[R11] | No per-car numbers. |
| Community guides | Tuning approaches, rule-of-thumb values | Community [R21], [R22], [R26]–[R31] | Not data. Useful as hypotheses. |
| ForzaTune Pro | Its data and formulas | **Not usable** | Proprietary. Do not scrape, copy, or depend on it. |
| Telemetry tools (fh6-tuner, ForzaTuningAdvisor) | Packet format references | Third-party, open source (MIT) [R19], [R20] | Use as format references only, and verify against the official doc. Do not copy code without license review. |

## Field inventory (what a vehicle record must hold)

Fields are grouped and marked by the source that can supply them. "Unknown" means not yet confirmed as available in a permitted source.

| Field | Example source | Provenance status |
|---|---|---|
| Game-specific identifier (`CarOrdinal`) | Data Out (FH6 documented) | Observable |
| Make, model, year, country | ManteoMax (permission needed) or in-game | Observable |
| Class (D–X) and PI | Data Out (`CarClass`, `CarPerformanceIndex`) or in-game | Observable |
| Drivetrain (FWD/RWD/AWD) | Data Out (`DrivetrainType`) | Observable |
| Cylinders, engine layout | Data Out (`NumCylinders`) and ManteoMax | Partially observable |
| Power, torque | Data Out (live, per run) and in-game | Observable; state of tune matters |
| Weight, front weight distribution | ManteoMax (permission needed); in-game menu (to be confirmed) | Needs confirmation |
| Wheelbase, track width | ManteoMax; in-game (unknown) | Needs confirmation |
| Tire sizes (front and rear) | ManteoMax; in-game | Observable; front/rear can differ |
| Upgrade availability per part | In-game menu | Observable |
| Tuning control ranges | In-game slider step-through | Observable by probing |
| Game version when recorded | Game build label | Must be recorded manually |

## Collection methods, ranked by reliability
1. **Probing in-game** with screenshots: highest confidence; slow.
2. **Data Out capture** for identity, PI, class, and drivetrain: high confidence for FH6 (official format), unverified for others.
3. **Permissioned spreadsheet import**: fast; provenance is "third-party, permission granted, date X."
4. **Community submissions**: lowest confidence; always quarantined until a second observer confirms.

## Scale strategy (no per-car hardcoding)
- Each car is a data record, not code. Rules operate on fields (drivetrain, class, weight distribution), not on car names.
- Upgrade rules are defined per game as a table (which parts unlock which controls). Cars inherit rules by class and drivetrain, with explicit per-car overrides only where verified.
- Ranges are stored per game and per control, not per car, unless a car is verified to differ. Each override carries its own provenance.
- Imports are batch jobs with a validator. Records failing schema or provenance checks are rejected, not silently fixed.

## Rights and terms checklist (must be completed before any import)
- [ ] Written permission from ManteoMax (or a license that allows reuse).
- [ ] Review of Forza's terms of service for data derived from its games.
- [ ] Confirmation that no ForzaTune Pro data is used.
- [ ] Attribution plan for each source.

## Open questions
- Which fields are visible in the FM2023 and FH6 menus, and which need Data Out to read?
- Does each game's Data Out expose `CarOrdinal` consistently across builds? (unverified)
- How do we handle shared and imported tunes, which are locked to their creator in FH6 [R20]?
