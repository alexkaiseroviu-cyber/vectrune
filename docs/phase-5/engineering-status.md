# Engineering status matrix

Date: 2026-12-23. Branch: `vibe/verified-tuning-data-9d2fd0`.
Unit tests do not equal validation.

| Subsystem | Status | Evidence |
|---|---|---|
| Vehicle data | Awaiting real-game validation | 6 community_unverified pilot records. 0 verified. 18 empty capture templates. |
| Upgrade data | Partially implemented | Schema and catalog compatibility exist. No filled upgrade catalog. |
| Vehicle physics inputs | Data-limited | Pilot has identity, PI, drivetrain, weight, power. No front %, curves, or ranges. |
| Baseline tuning | Implemented but experimental | ABI baseline returns estimates. Coefficients are placeholders. |
| Tune generation | Implemented but experimental | Browser bridge mirrors heuristics. Not release eligible. |
| Tires | Heuristic | Weight-gated. No measured pressures. |
| Gearing | Missing | Unsupported. No ratios or tire diameter. |
| Alignment | Heuristic | Camber only. No toe, caster, or ranges. |
| Anti-roll bars | Heuristic | Abstract 1–65. Not a game limit. |
| Springs | Heuristic | Mass-scaled. No spring range. |
| Damping | Heuristic | Abstract. No damper range. |
| Aero | Heuristic | 50/50 split. Sources conflict. |
| Brakes | Data-limited | Static bias estimate. No brake system data. |
| Differential | Heuristic | Objective-biased lock. No lock range. |
| Driving disciplines | Partially implemented | Objectives exist. Oval, rally, rallycross, off-road flagged unavailable in the UI. |
| Game adapters | Partially implemented | FM2023 community catalog. FH6 not imported. |
| Data import/export | Implemented | Dataset tools, schema validation, ship-mode rejection. |
| C ABI | Implemented | Version 1. No size handshake. C11 test exists. |
| UI integration | Partially implemented | Browser shell calls the heuristic bridge, not the native core. |
| Mobile readiness | Missing | No verified iOS or Android build. |
| Testing | Partially implemented | Core, catalog, heuristic, ABI, Python dataset tests. No in-game validation tests. |
| Empirical validation | Awaiting external evidence | `ValidationRecord` exists. No filled sessions. |

Verified vehicles: 0. Independent second-person sample: pending.
