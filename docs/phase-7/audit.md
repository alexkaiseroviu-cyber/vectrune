# Phase 7 — Repository audit (live state)

Date: 2026-12-24. Repository: `alexkaiseroviu-cyber/vectrune`.

## Branch, commit, and PR state before Phase 7 edits

| Item | Observed state |
|---|---|
| Default branch | `main` at `9a0db97` (6 bootstrap commits; stale README) |
| Previous PR branch | `vibe/verified-tuning-data-9d2fd0` at `96894ae` (24 commits ahead of main) |
| Newest development branch | `vibe/phase-6-core-engine` (local tracking `origin/vibe/phase-6-core-engine`), head `d77065c` ("Phase 6: structured core tuning engine layer") |
| Historical inspected commit | `1258f1bf3d3f4eac7a429b18f2afb9d06abe502b` — present in history, not head |
| Open PR #1 | Draft, `vibe/verified-tuning-data-9d2fd0` -> `main`, 24 commits, no reviewers; does not include Phase 6 commit `d77065c` |
| Open PR #2 | `runcloud/migrate-runners` -> `main` (CI runner migration), updated 2026-12-24 |
| Branch CI on `d77065c` | `data-validation` passed; `core-release` and `core-sanitizers` failed while compiling tests |

Phase 7 work started from `d77065c` on `vibe/phase-6-core-engine` because it
contains all prior branch work plus Phase 6. PR #1 was not merged or rebased.

## Phase 6 status: partially completed

Delivered on `d77065c`:
- `core/include/vectrune/tuning_engine.hpp`, `core/src/tuning_engine.cpp`.
- `DrivingDiscipline`, `TuneObjective`, `TuneParameter`, `TuneResult`,
  `ConstraintViolation`; `generate_tune`, `validate_tune`, serialization.
- Missing-input reporting and overall support/confidence aggregation.
- Unit test target `vr_tuning_tests`; C ABI version 1 unchanged.

Gaps found:
- **CI build failure:** `core/tests/test_tuning_engine.cpp` used `std::find`
  without `<algorithm>`, breaking both release and sanitizer jobs. Fixed in
  Phase 7 (commit `3449488`).
- No algorithm version string on `TuneResult` (only integer
  `calculation_version`). Added `algorithm_version = "heuristics-v2"` in Phase 7.
- `generate_tune` records `installed_upgrades` but does not apply their effects
  (catalog effects are incomplete).
- `validate_tune` only rejects non-finite values and pressures outside a
  heuristic 10–60 psi band; no game-verified tuning ranges exist.
- All outputs remain `Support::estimated` / `Confidence::low`.
- No real-game calibration or validation evidence exists.

## Architecture reviewed

- `core/` — C++17 engine: units (`units.cpp`), range (`range.cpp`), build
  validation (`build_validation.cpp`), value results (`value_result.cpp`),
  baselines (`baseline.cpp`), catalog resolution/configuration hashes
  (`catalog.cpp`), heuristic calculations (`calculations.cpp`), validation
  records/comparison (`validation.cpp`), tuning engine (`tuning_engine.cpp`),
  C ABI (`abi.cpp`, `vectrune.h`), plus Phase 7 `benchmark.cpp`.
- `data/` — JSON schemas for game, vehicle, upgrade, range, rule, validation
  session; 6-vehicle FM2023 community-unverified pilot; 681-vehicle app catalog;
  18 capture records/templates; validation template (awaiting session).
- `tools/` — dataset validation/manifest/completeness, FM23 import, capture
  proposal intake, validation-session gate, Data Out UDP capture.
- `app/` — React/Vite browser shell with engine bridge mirroring heuristics;
  local storage sessions; no native bindings.
- `.github/workflows/core.yml` — three jobs: data-validation (Python), release
  C++ tests, Debug ASan/UBSan C++ tests.

## Data provenance and readiness

- Verified vehicles: **0**. All six pilot vehicles are
  `community_unverified` with low confidence; ship mode rejects them.
- Upgrade effects catalog is not populated; heuristics do not consume upgrades.
- Game tuning parameter ranges are not verified; ship-mode data has none.
- Calculation readiness: all heuristic/data-limited/missing; none empirically
  evaluated, independently verified, or release eligible.

## Telemetry findings

- Official Forza Motorsport Data Out field order was verified from the Forza
  support article (FM2023 carries forward the FM7 Sled/Dash formats).
- **Existing parser bug:** `tools/capture_data_out.py` read the FM7/FM2023 Dash
  block with a 244-byte base (Horizon padding), which placed `Speed` at byte 256
  instead of 244 and shifted every Dash field by 12 bytes. For 311/331-byte FM
  packets it was reading tire temperatures as Speed/Power/etc.
- Existing parser also omitted Sled slip/suspension/rumble fields, did not
  preserve raw packets, did not validate values, did not handle uint32
  timestamp wrap/gaps, and derived no measurements.
- FH6/Horizon 324-byte layout remains community-documented and unverified here.

## Existing benchmark/validation tooling

- `ValidationRecord`/`compare_validation_records` in C++ validation module.
- `data/schema/validation-session.schema.json` and
  `tools/validate_validation_session.py` gate empirical session claims.
- No benchmark protocol library, benchmark record schema, repeatability
  statistics, calibration dataset, regression runner, or report generator
  existed before Phase 7.

## Bottlenecks identified

1. Zero verified vehicle/tuning-range data (critical path P3).
2. Zero real in-game sessions or telemetry captures (P5/P11 exit unmet).
3. Upgrade effects not applied by heuristics.
4. CI red on the newest branch (fixed in Phase 7).
5. No mobile/native build evidence (iOS and Android NOT VERIFIED).
6. PR #1 is draft and does not include Phase 6/7; branch topology needs a
   deliberate merge decision by the repository owner.
