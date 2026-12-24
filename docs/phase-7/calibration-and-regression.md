# Phase 7 — Calibration, regression, and benchmark-driven optimization

## Calibration dataset

`tools/benchmark.py calibrate <paths> --out <file>` (and C++
`build_calibration_dataset`) produces a versioned `calibration_dataset`:

- Records are included only when `record_class` is `independently_verified`,
  `verification_status` is `independently_verified`, `provenance.second_check`
  is non-empty, the comparison is comparable, the decision is `improvement` or
  `regression`, practical significance is met, and the difference confidence
  interval is valid.
- Synthetic fixtures, community observations, unverified user submissions, and
  internal observations are always excluded with explicit reasons.
- Included records carry `benchmark_record_id`, `revision`, and SHA-256 content
  hash for traceability. `dataset_version` hashes included IDs, source content
  hashes, algorithm versions, and protocol versions.
- `release_eligible` is true only when the dataset is non-empty and every
  included record also passes high confidence, repeatable attempts, and second
  check gates.

With current checked-in data the dataset is empty (synthetic only). No claim is
made that calibration data exists.

## Engine calibration

- Existing algorithms are **not modified** because no real-game evidence exists.
  `heuristics-v2` outputs remain preserved and labelled estimated/low.
- C++ `CalibrationProfile` / `apply_calibration_profile` infrastructure exists
  for future verified adjustments:
  - requires independently verified evidence, verified_in_game status, second
    check, profile ID, base/calibrated algorithm versions, dataset version, and
    evidence benchmark IDs;
  - scoped to explicit vehicle IDs, game IDs, and upgrade sets (or an explicit
    all-upgrade-configurations flag) to prevent cross-vehicle/configuration
    leakage;
  - refuses missing parameters, unit mismatches, duplicate adjustments,
    non-finite results, and out-of-scope vehicles/upgrades;
  - preserves the base tune and records the new calibrated algorithm version
    and calculation version.
- Calibration can be applied only once a release-eligible dataset exists.

### Exact missing evidence before calibration

1. Verified FM2023 (or chosen pilot game) vehicle records: currently 0 verified;
   6 community-unverified pilot vehicles.
2. In-game verified tuning parameter ranges (pressure, spring, ARB, alignment,
   damping, aero, differential, brake) for the target vehicle/game.
3. Real benchmark sessions with recorded attempts for baseline and candidate
   tunes under matched vehicle/upgrade/environment conditions.
4. Independent second-check records required to promote benchmarks to
   `independently_verified`.
5. Upgrade effect data/quantification so candidate differences are not confounded
   by upgrade packages.
6. Repeatability data to revise provisional practical thresholds and CV limits.
7. Held-out benchmark records not used to fit a calibration profile for
   out-of-sample validation.

## Regression framework

- C++ `compare_tune_results` and Python `compare_tune_snapshots` compare tune
  parameters, support and confidence changes (corrected support ordering:
  full > partial > estimated > unsupported), missing-input changes, new
  constraint violations, and algorithm version changes.
- CLI: `python3 tools/benchmark.py regress --previous a.json --current b.json`
  returns a JSON report and exit code 1 when regression indicators are found.
- `--record <benchmark.json>` recomputes a stored record's analysis and compares
  it with a saved `analysis` block; notes state explicitly that this is not a
  fresh in-game run and tune/algorithm changes require manual re-testing.
- Historical benchmark records are never overwritten by tools; revisions and
  content hashes are preserved.

## Benchmark-driven optimization

`tools/benchmark_optimizer.py` implements:
- candidate generation over verified parameter ranges (one-parameter step
  perturbations by default; bounded by `max_candidates`);
- explicit constraint checks against range min/max/step and unit, with
  unverified ranges either blocking generation or marking candidates
  `tentative_unverified_range`;
- ranking only against matching empirical benchmark records (same objective
  metric and exact candidate parameter map);
- rejection on regression, incomparability, insufficient/inconclusive evidence,
  or unverified constraints;
- evidence-level classification: `mathematically_feasible`,
  `empirically_evaluated`, `independently_validated`, `release_eligible`;
- versioned strategy (`optimizer-v1`) and no fabricated performance score:
  unevaluated candidates are listed with `ranking_metric: null`.
No model-predicted lap-time or handling score is produced because no validated
mathematical model exists.
