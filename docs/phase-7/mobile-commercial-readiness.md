# Phase 7 — Mobile and commercial readiness review

No app code or networking was added in Phase 7. This is an evaluation of how
the benchmark/calibration layer fits the eventual iOS and Android application,
consistent with `docs/phase-6/platform-readiness.md` and ADR 0004.

## Integration

- The C++ core (including benchmark/calibration/regression APIs) compiles as a
  static library through existing CMake options (`VR_IOS`, `VR_ANDROID`). The
  version-1 C ABI is unchanged; a thin Swift/ObjC++ or JNI bridge can call it
  without exposing C++ types across the boundary.
- Benchmark parsing/statistics can run in the core (C++) or in the app from
  local JSON; no server is required.
- Native iOS/Android builds remain **NOT VERIFIED**; no toolchain was run.

## Data synchronization and local storage

- Benchmarks, calibration datasets, protocols, and reports are portable JSON
  (schemas in `data/schema/`), suitable for app-private local storage
  (`Application Support` on iOS, `filesDir` on Android) as decided in ADR 0004.
- No network or cloud dependency is required for core tuning or benchmarking.
- If sync is added later, records must retain revision history, content hashes,
  and provenance; conflict resolution must never silently overwrite a verified
  record or merge `synthetic_fixture` into calibration evidence.

## Tune export and result visualization

- Tune snapshots use stable parameter IDs, values, units, support, confidence,
  algorithm version, dataset version, and hashes, enabling export/import and
  diff views.
- Reports distinguish measured attempts from model estimates and include an
  explicit synthetic banner. UI charts must preserve that distinction: no
  percentages when baseline mean is zero, no single-run superiority claims, and
  show confidence intervals and attempt counts alongside differences.
- Telemetry summaries must show unavailable signals and unit-status warnings
  (especially community-documented Speed/Distance/lap-time units) rather than
  hiding missing data.

## Calibration version management

- Calibration datasets carry `dataset_version`, algorithm versions, protocol
  versions, included/excluded IDs, and source hashes.
- Calibration profiles are scoped to vehicle/game/upgrade sets and carry base
  vs calibrated algorithm versions; the app must be able to select/show the
  algorithm version that produced a tune and refuse to apply profiles to
  out-of-scope configurations.
- Release-eligible status is a gate requiring independent verification; the app
  must not present an internal or synthetic record as release-level calibration.

## Privacy and user-submitted test data

- No telemetry is collected from users. Any future upload must be opt-in with a
  clear consent screen and privacy policy stating: what is collected (benchmark
  records, telemetry fields, vehicle/tune metadata), whether driver identifiers
  are pseudonymous, retention, export/deletion, and whether data is used for
  calibration or commercial analytics.
- User submissions enter as `unverified_user_submission` with
  `verification_status: unverified_submission` and never auto-promote to
  calibrated or verified data.
- Core tuning must remain usable without an account or online connection.

## Performance

- Benchmarks are small JSON documents; statistics are O(n log n) in attempt
  count with bounded input sizes. No heavy runtime dependency is introduced.
- Raw telemetry capture can be large (60 packets/s); on-device storage should
  retain summaries and optionally raw captures with size limits. No on-device
  capture implementation exists yet.

## Commercial licensing and game data rights

- Forza Data Out documentation is public; packet layouts are parsed from
  documented field order. No competitor code or proprietary formulas were
  copied.
- Telemetry capture and benchmark evidence are for the team's own testing on
  owned game copies; user-submitted data collection needs terms-of-service and
  privacy review before shipping.
- Game trademarks remain excluded from the product name/logo; naming clearance
  remains a P0 open item (`docs/naming-and-branding.md`).
- No superiority claim versus competitors should be published until controlled
  comparative benchmarks exist; none exist yet.

## Remaining app work

- Native iOS/Android build and bridge verification (unverified).
- Benchmark/telemetry screens, local storage, export, consent flow, and
  calibration-version UI are future roadmap work, not delivered here.
