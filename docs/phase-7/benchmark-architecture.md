# Phase 7 — Benchmark architecture

This layer is independent of the UI. It is implemented in the C++ core
(`core/include/vectrune/benchmark.hpp`, `core/src/benchmark.cpp`) and in
standard-library Python tools (`tools/benchmark_core.py`, `tools/benchmark.py`,
`tools/benchmark_optimizer.py`, `tools/telemetry.py`).

## Data flow

1. **Protocol** (`data/benchmarks/protocols/*.json`, `benchmark_protocol`)
   defines a repeatable procedure, primary/secondary metrics, measurement
   sources, controls, validity rules, minimum attempts, and limitations.
   Protocols have `status: procedure_only_untested` and cannot contain results.
2. **Benchmark record** (`benchmark_record`) is the evidence record: game and
   version, vehicle and upgrade configuration, baseline/candidate tune
   snapshots, shared environment, driver, measurement source, individual
   attempts (including excluded attempts), provenance, record class, revision,
   limitations, and threshold.
3. **Analysis** (`compare_record` / C++ `compare_benchmark_record`) validates
   the record, checks configuration comparability, computes per-arm statistics
   with outlier identification, confidence intervals, repeatability, practical
   significance, and a decision. `link-check` validates telemetry-session
   linkage for telemetry-derived metrics.
4. **Report** (`make_report`, `render_markdown`, C++ `serialize_benchmark_report`)
   contains every required field and clearly labels synthetic fixtures versus
   recorded observations.
5. **Calibration dataset** (`build_calibration_dataset`) includes only
   independently verified eligible records, preserves source hashes/revisions,
   and reports release eligibility separately.
6. **Regression** (`compare_tune_results`, `compare_tune_snapshots`,
   `check_stored_analysis`) detects parameter/support/confidence/violation
   changes and stored-analysis drift. Recomputing stored evidence is explicitly
   not a fresh in-game run.
7. **Optimization** (`tools/benchmark_optimizer.py`) generates candidates only
   within parameter ranges and ranks only from matching empirical benchmark
   records; no performance score is fabricated.

## Record classes and verification separation

| record_class | source_type | verification_status | Calibration eligible? |
|---|---|---|---|
| `synthetic_fixture` | `synthetic_test` | `synthetic_test` | never |
| `community_observation` | `community_submission` | `community_unverified` / `observed_unchecked` | no |
| `unverified_user_submission` | `user_submission` | `unverified_submission` / `unknown` | no |
| `internal_observation` | `internal_test` | `observed_unchecked` / `second_checked` | only after independent verification |
| `independently_verified` | `independent_verification` | `independently_verified` | yes, if eligible |

An independently verified record requires a non-empty
`provenance.second_check`. The validator rejects mismatched class/source/status
combinations.

## Comparability and repeatability

- Baseline and candidate must share vehicle ID, game, installed upgrade set,
  and vehicle configuration hash. Tunes may differ; differing algorithm or
  dataset versions are noted.
- The record schema has one shared environment (track/route, weather, surface,
  assists, controller, driver, measurement source, procedure version), so
  matched-condition comparisons are enforced by construction. Uncontrolled
  variables must be recorded in `limitations`.
- This does not compare different upgrade packages and attribute differences to
  tuning.

## Statistics (same formulas in C++ and Python)

- Valid attempt: `valid == true` and primary metric present and finite.
- Mean, median, sample standard deviation (`n - 1`), min, max, range,
  coefficient of variation (`stddev / |mean|`).
- Outliers: Tukey IQR fences on linear-interpolated quartiles, only flagged for
  `n >= 4`; exclusion is opt-in via policy.
- Mean CI: one-sample t interval (90/95/99% critical-value tables, df 1–30 and
  normal approximation above 30). Assumes approximately independent runs.
- Difference CI: Welch–Satterthwaite t approximation. Zero observed variance
  produces a zero-width interval with an explicit note that measurement
  resolution uncertainty is not included.
- Repeatability classes: `insufficient_samples`, `high_variability`,
  `moderate_variability`, `repeatable`, `not_applicable`. Default CV cutoffs
  (1.5% repeatable, 4% moderate) are configurable provisional defaults, not
  validated universal limits.
- Decision order: `not_comparable` → `insufficient_data` → high variability
  `inconclusive` → invalid CI `insufficient_data` → missing threshold
  `inconclusive` → |delta| below threshold `no_practical_difference` → CI
  includes zero `inconclusive` → direction-aware `improvement`/`regression`.
- Practical significance requires a configured threshold and an effect at or
  above it; statistical significance alone is insufficient.
- Confidence: synthetic is always low; internal/independent can reach
  medium/high; high requires repeatable arms, valid CI, practical significance,
  and sufficient attempts. Evidence levels are `mathematically_feasible`,
  `model_predicted` (reserved; not produced without a validated model),
  `empirically_evaluated`, `independently_validated`, `release_eligible`.

## Identifiers, hashes, and versions

- Benchmark record IDs are explicit and preserved across revisions; revision
  history is supported in records. C++ can derive a deterministic ID with
  FNV-1a 64 for in-memory records.
- Python uses SHA-256 over canonical JSON for content hashes and calibration
  dataset versions; C++ calibration dataset versions use FNV-1a 64 from the
  canonical inclusion text. Both are deterministic; file integrity uses SHA-256.
- Reports bind benchmark ID, protocol version, tune hashes, algorithm versions,
  dataset versions, and procedure version. Historical records are never
  rewritten by tooling; revision history and source hashes preserve lineage.

## Limitations

- No mathematical model predicts game lap time or handling; optimization cannot
  assign model-predicted scores.
- Statistics assume independence; session order, tire wear, fuel, and learning
  effects are not modeled.
- Practical thresholds in protocols are provisional defaults and need revision
  from measured repeatability.
- No real benchmark record exists yet; everything checked in is a labelled
  synthetic fixture or a protocol definition.
