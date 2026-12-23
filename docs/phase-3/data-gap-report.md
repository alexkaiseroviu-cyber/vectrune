# Phase 3 data gap report

## Repository audit

The selected repository is `alexkaiseroviu-cyber/vectrune`. Its actual implementation is a C++17 core with a version-1 C ABI and a Python JSON Schema validator. It does **not** contain the TypeScript engine or the reported 57-test suite described in the request. The existing C ABI was left unchanged; new C++17 modules were added alongside it.

The audit found the following implementation before this change:

- Units, range checks, basic build validation, explainable values, placeholder baseline tune generation, and deterministic tests.
- JSON Schemas for games, vehicles, upgrades, ranges, and rules.
- Python schema/provenance validation and synthetic valid/invalid fixtures.
- No vehicle catalog importer, upgrade-effect resolver, configuration snapshot, real-game test record, calibration comparison, dataset manifest, or mobile build.

## Missing data and infrastructure

| Area | Missing or incomplete before this change | Current treatment |
|---|---|---|
| Vehicle identity | Only basic identity, class, PI, and drivetrain were required | Existing identity retained; revision and game scope retained |
| Engine | No torque, displacement, aspiration, redline, power curve, or torque curve | Optional provenance-bearing cells and curve records added; missing values remain missing |
| Dimensions | No wheelbase, track, tire diameter, or final drive | Optional cells added; calculations report them as missing when absent |
| Tires | No sizes, compounds, or verified tire behavior | Size/compound fields added; no temperature or slip model is claimed |
| Transmission | No gear count, individual ratios, gearbox, or final drive | Gear count and ratio collections added; gearing is gated on all ratios |
| Chassis | No differential, suspension, brake, or aero configuration | Configuration fields added; unsupported calculations are identified |
| Upgrades | No compatibility, dependencies, conflicts, unlock requirements, or effects | Upgrade records now carry these fields; unknown effects are explicit |
| Tuning parameters | No vehicle applicability, required upgrades, default, or unknown-range representation | Parameter catalog metadata added; unknown ranges are not treated as numeric ranges |
| Configuration | No validated derived vehicle state or deterministic configuration identity | `Engine::resolve_configuration` produces a snapshot and FNV-1a hash |
| Validation | No repeatable in-game test record or comparison model | Typed validation and calibration records added; no results are fabricated |
| Dataset delivery | No versioned manifest or import/export | `tools/dataset.py` provides deterministic manifests and round-trip import/export |
| Mobile | No iOS/Android runtime or build evidence | No compatibility claim is made; C ABI remains unchanged |

## Data provenance status

There are no verified Forza Motorsport 2023 or Forza Horizon 6 vehicle records in this repository. Existing fixtures use `SYNTH_TEST` and `synthetic_test` provenance and are explicitly not game data. No community or real-world specification has been promoted to an in-game value.

The implementation therefore provides acquisition and validation infrastructure, not a verified vehicle database. Official documentation, second-checked in-game observations, telemetry captures, and permitted imports must supply records before ship mode can accept them. Forza Horizon 6 mechanics and limits are not invented; its catalog architecture is available but its data remains unpopulated.

## Calculation support classifications

Each calculation assessment is one of:

- **full**: all required inputs are present and verified;
- **partial**: some required inputs are missing;
- **estimated**: inputs are present but include estimates or unverified observations;
- **unsupported**: required inputs are absent or cannot be resolved.

The new physics functions return static axle loads, a static brake-bias ratio, and gear-speed tables only when their inputs are complete. Their outputs are labeled as physics estimates, not verified in-game behavior. No tire-temperature, slip, lap-time, or handling-performance claim is made without calibration evidence.

## Validation and calibration contract

A validation record identifies the game, vehicle, upgrades, engine version, dataset version, objective, environment, tune, source, revision, and verification status. Baseline and generated measurements must be finite and uniquely named. Comparison reports parameter differences, configuration differences, measurable deltas, and unresolved discrepancies. A single test does not create a universal tuning rule.

## Remaining owner inputs

1. Supply verified vehicle and upgrade records with source attribution and revision history.
2. Capture actual FM2023/FH6 tuning ranges and upgrade unlock behavior.
3. Supply repeatable in-game baseline/generated/manual test records.
4. Run the iOS and Android integration builds before claiming mobile compatibility.
