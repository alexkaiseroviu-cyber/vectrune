# 17 — Data Provenance Policy

Status: **proposed policy**, to be adopted at P2. Every vehicle, upgrade, range, rule, and calibration record must follow it.

## Required fields for every value

| Field | Meaning | Example |
|---|---|---|
| `value` | The value and unit | `front_weight_pct = 52.1` |
| `source_id` | Reference to a source entry (`references.md`) | `SRC-GAME-OBS-001` |
| `source_type` | One of the source types below | `in_game_observation` |
| `source_date` | Date the source was recorded (ISO 8601) | `2026-12-20` |
| `game_id` and `game_version` | Game and build label used | `FM2023`, build label as shown in game |
| `verification_status` | See status enum | `verified_in_game` |
| `confidence` | `high`, `medium`, `low` (see definitions) | `high` |
| `recorded_by` | Pseudonymous contributor ID or `team` | `team` |
| `second_check` | Reviewer ID and date, or null | `reviewer-02, 2026-12-22` |
| `revision` | Integer, increments on change | `3` |
| `notes` | Known limitations or conflicts | `Screenshot available; slider step 0.5` |

## Source types

| Type | Definition | Default confidence |
|---|---|---|
| `official_document` | Published by the game publisher (Forza Support, forza.net) | high for stated facts; the value may not cover all cars |
| `in_game_observation` | Recorded by a person from the game, with a screenshot or Data Out capture | high if second-checked; medium otherwise |
| `telemetry_capture` | Read from a Data Out capture with a stored fixture | high for the fields in the official format |
| `licensed_import` | From a third-party dataset with written permission | medium until spot-checked in-game |
| `community_submission` | Submitted by a user, not yet checked | low |
| `third_party_guide` | Value from a guide or tool | low; never used as a shipped value alone |
| `derived_estimate` | Computed by a formula from other values | low unless calibrated (see `calibration`) |
| `synthetic_test` | Invented values used only to exercise the validator. Never game data. | n/a; blocked from ship |
| `calibration` | Fitted from in-game test data, with the test IDs | medium; high only with repeated tests and reported fit |

## Verification status enum
- `verified_in_game`: observed in-game and screenshot or capture stored, second-checked.
- `verified_official`: stated in an official document.
- `observed_unchecked`: observed once, no second check yet.
- `licensed_unverified`: imported under permission, not spot-checked.
- `community_unverified`: community-sourced, not checked.
- `estimate`: derived or assumed; not a game value.
- `unknown`: no source. The field is null in the shipped package.

## Confidence definitions
- **High**: verified in-game with a stored artifact, second-checked, same game version.
- **Medium**: verified once, or an official statement that does not cover the specific car.
- **Low**: community, third-party, or estimated.

## Ship mode (implemented in `tools/validate_data.py --ship`)
- Only `verified_in_game` and `verified_official` statuses may carry a shipped value.
- `synthetic_test`, `third_party_guide`, `community_submission`, and `derived_estimate` source types are blocked.
- Any unresolved `conflict_with` entry blocks the build.
- Dev mode (default) accepts all statuses so that pipeline tests can run. It still enforces PROV-001/002/003 and the schema.

## Rules (enforced by the validator)
1. No shipped value without a `source_id`, `game_version`, and `verification_status` other than `unknown`.
2. `community_unverified`, `estimate`, and `third_party_guide` values cannot be shipped as game values. They can appear only as labeled suggestions.
3. A value that conflicts with another verified source is kept with both sources, and the conflict is listed in `notes`. The validator fails the build if a conflict is unresolved for a shipped record.
4. A game version change invalidates `in_game_observation` records for that game. They are re-checked or marked `stale`.
5. Estimates and calibrations never overwrite observed values.
6. Every record has a `revision`; changes are logged with the reason.
7. Permission-based imports keep the permission record reference in `references.md`.

## Attribution and takedown
- Each licensed source is credited in the app's About screen and in `references.md`.
- Any rights holder can request removal of a record. The removal is applied in the next data build and logged.

## Who decides
- The data owner (role to be assigned) approves changes to shipped records.
- The validator's rules cannot be overridden by a single person; a second check is required for `verified_in_game` status.
