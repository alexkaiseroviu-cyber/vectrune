# Phase 3 engineering report

## Delivered

1. Typed vehicle, upgrade, and tuning-parameter catalogs in the C++17 core.
2. Game-scoped compatibility, dependency, conflict, unlock, and parameter-availability validation.
3. Derived configuration snapshots with original/derived specifications, missing data, unknown upgrade effects, support classifications, and deterministic configuration hashes.
4. Extended JSON Schemas and cross-record reference validation.
5. Deterministic dataset manifests, import/export, and field-level completeness reports in `tools/dataset.py`.
6. Gated physics estimates for static axle loads, static brake bias, and redline gear speeds with idealized acceleration.
7. Typed real-game validation records, canonical serialization, tune/measurement comparison, and calibration record validation.
8. Expanded C++ and Python tests, CI coverage for the new Python suite, and technical documentation.

The existing C ABI and baseline tune behavior were preserved. No disconnected application or replacement engine was introduced.

## Actual verification results

Executed in the sandbox on the task branch:

| Check | Result |
|---|---|
| Release CMake build | Pass |
| Release CTest: `core_tests`, `abi_c11`, `catalog_tests` | 3/3 pass |
| `vr_core_tests` | 379 passed, 0 failed |
| `vr_catalog_tests` | 111 passed, 0 failed |
| C11 ABI test | Pass, 0 failures |
| Debug ASan+UBSan build and CTest | 3/3 pass |
| Python `unittest` discovery | 17 passed |
| `python3 tools/validate_data.py data/fixtures/valid` | 0 errors |
| Dataset manifest and completeness report commands | Pass |
| `git diff --check` | Pass |

The repository's GitHub Actions workflow has been updated but has not run remotely yet. No test result is inferred from the workflow file alone.

## Data and validation limitations

- All checked-in fixtures are synthetic and blocked by ship mode. There are no verified FM2023 or FH6 vehicle/upgrade records.
- No real-game lap times, acceleration, braking, handling, or stability results were supplied or fabricated.
- No universal tuning rules were learned from a single test.
- FH6 mechanics and parameter limits remain unpopulated until verified.
- The new C++ modules are not exposed through the version-1 C ABI and have not been built for iOS or Android. Mobile compatibility is **not verified**.
- Physics outputs are estimates. They are not proof of in-game tune quality.

## Remaining unsupported or partial calculations

Until verified inputs are supplied, gearing remains unavailable when curves, redline coverage, ratios, final drive, tire diameter, or mass are missing. Tire, spring, damping, alignment, anti-roll-bar, aero, brake, and differential calculations remain partial or unsupported when their required configuration fields are missing. Unknown upgrade effects are listed explicitly and can make derived values unknown rather than silently verified.

## Recommended Phase 4 plan

1. Acquire a small FM2023 pilot set with official or second-checked in-game provenance.
2. Import those records through `tools/dataset.py` and require a clean dev report before ship-mode review.
3. Capture actual parameter ranges, upgrade dependencies, and unlock behavior for the pilot vehicles.
4. Run the validation protocol with baseline, generated, and manual tunes; store repeatable measurements and discrepancies.
5. Add mobile bindings for the new C++ modules and run simulator/device builds before making platform claims.
6. Only then consider calibrated absolute tuning recommendations or optimization.
