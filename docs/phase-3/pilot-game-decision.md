# Phase 3 — Pilot game decision

Date: 2026-12-23  
Evidence class: documented engineering + community source

## Decision

Forza Motorsport (2023) remains the pilot game.

## Evidence

| Factor | FM2023 | FH6 |
|---|---|---|
| Existing computer-readable public catalog | Yes — AmiralPatate/FM23Data `modelexport.csv` (community) | No stable verified catalog confirmed in this repo |
| Existing pilot records | 6 vehicles, community_unverified | None |
| Data Out documentation | Official support article; localhost supported | Horizon layout differs; not the pilot |
| Capture tooling | `tools/capture_data_out.py` targets Motorsport Dash sizes | Would need a different layout |
| Ability to verify in this environment | No live game session available | Same |

## Uncertainty

- FM23Data values may be off by one due to unit rounding (author note).
- Car class index table is not second-checked.
- No official vehicle specification database was located.
- FH6 is a product target, not the data pilot. Its tuning ranges and physics are not assumed to match FM2023.

## Limitations

Selecting FM2023 does not verify any field. It only chooses where verification work is spent.
