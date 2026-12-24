# Phase 7 — Engineering status

Date: 2026-12-24. Branch: `vibe/phase-6-core-engine`.

## Implemented in Phase 7

| Area | Status | Evidence |
|---|---|---|
| C++ benchmark core | Implemented | `core/include/vectrune/benchmark.hpp`, `core/src/benchmark.cpp`, `vr_benchmark_tests` |
| Benchmark protocols | Implemented (procedure-only) | 7 JSON protocols under `data/benchmarks/protocols/` |
| Benchmark record schema/validation | Implemented | `benchmark-record.schema.json`, `tools/benchmark_core.py`, `tools/benchmark.py validate` |
| Baseline/candidate comparison | Implemented | equivalent-configuration checks, shared environment, attempt-level stats |
| Repeatability/statistics | Implemented | mean/median/sample stddev/range/CV, IQR outliers, one-sample t CI, Welch difference CI, repeatability classes, practical thresholds |
| Telemetry parser | Implemented and corrected | `tools/telemetry.py`, official field order, 232/311/331/324 layouts, validation, raw capture, timestamp handling |
| Telemetry session analysis | Implemented | derived metrics with availability/source/unit-status, incomplete-session flags |
| Calibration dataset gating | Implemented | independent-only inclusion, source hashes, versioning, release-eligibility gate |
| Calibration profile infrastructure | Implemented | scoped vehicle/game/upgrade application, refuses unverified evidence |
| Tune regression framework | Implemented | C++ and Python parameter/support/confidence/violation/algorithm checks |
| Benchmark reports | Implemented | JSON and Markdown, synthetic banner, measured-vs-model separation |
| Benchmark-driven optimization | Implemented (empirical only) | constraint candidate generation and empirical ranking; no fabricated scores |
| C ABI | Unchanged version 1 | Existing C11 test preserved |
| CI | Verified passing | All 3 jobs passed on `844fbe0`: Release 6/6 CTest, ASan/UBSan 6/6 CTest, 92 Python tests (1 skipped), benchmark validation/report/calibration |

## Not implemented / not claimed

- **0 real-game benchmark records.** `data/benchmarks/records/` is empty.
- **0 real telemetry captures.** Parser correctness is verified by synthetic
  packet fixtures; FM2023 331-byte size and Horizon 324 layout need live capture.
- **0 verified vehicles.** Six pilot vehicles remain community-unverified.
- **Engine calibration not performed.** Heuristic algorithms unchanged
  (`heuristics-v2`); calibration awaits independently verified evidence.
- **No model-predicted performance scores.** Optimization uses empirical records
  only.
- **iOS/Android builds not executed.** NOT VERIFIED.
- **No in-app benchmark/telemetry UI.** Browser shell remains a heuristic mirror.
- **No engine calibration applied; no release-eligible calibration data.**

## Synthetic vs real evidence

- Synthetic software fixtures: `data/benchmarks/synthetic/benchmark_synthetic_accel.json`,
  telemetry test packets in `tools/tests/test_telemetry.py`, range fixtures in
  tests. All are explicitly labelled synthetic and excluded from calibration.
- Real-game benchmarks: **0**.
- Real-game telemetry sessions: **0**.

## Remaining blockers

1. Capture live FM2023 Data Out packets to confirm 331-byte layout and
   community-documented units (Speed, DistanceTraveled, lap time, acceleration).
2. Perform controlled in-game sessions with the implemented protocols to create
   real benchmark records; second-check to reach `independently_verified`.
3. Verify vehicle/tuning ranges in-game.
4. Quantify upgrade effects and apply them in the engine.
5. Decide PR #1 topology (it is draft and behind Phase 6/7 work); do not merge
   automatically.

Full 28-point delivery report: `docs/phase-7/final-implementation-report.md`.
