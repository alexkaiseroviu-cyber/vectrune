# Phase 3: Data Pilot and Baseline Model (P3 + P5)

Status: BLOCKED ON OWNER INPUT. Nothing in this phase has been executed.

Phase 3 cannot produce verified records without in-game observations. Everything below is either a template you fill in or work that depends on it.

## Owner actions (in order)
1. Pick the pilot game: Forza Motorsport 2023 (recommended, because its Data Out format is still unverified) or Forza Horizon 6 (documented Data Out).
2. Pick 5 pilot cars spanning drivetrains (at least one RWD, one FWD, one AWD) and classes. Record exact game version (build label) for each.
3. Probe slider ranges with `data-collection-template.csv`. Take a screenshot for every min and max reading.
4. For FH6: follow `fh6-data-out-capture-protocol.md` and send the captured packet file.
5. Second-check: a second person re-reads at least 2 values per car. Record the reviewer name and date in the sheet.

## Acceptance (from roadmap P3)
- 20 vehicle records with complete provenance (target). Pilot start: 5 cars.
- 5 records second-checked.
- Every range has a screenshot reference.

## Dependencies
- Phase 2 (done): schemas and validator. Records must pass `tools/validate_data.py` in dev mode, and must NOT be promoted to ship mode until verified.
- Vehicle data reuse permission (RK-02) if any third-party sheet is used.


## P5 skeleton: implemented ahead of the data pilot

Status: STRUCTURE ONLY. Implemented and tested, but every coefficient is a PLACEHOLDER.

- `vr_calibration_placeholder(discipline, ...)`: per-discipline placeholder biases. Provenance ESTIMATE, confidence LOW.
- `vr_baseline_tune_generate(build, calib, ...)`: outputs normalized axle shares and locks per control. Front share follows the static front-axle load fraction, trimmed by the calibration bias, clamped to [0.02, 0.98]. Front + rear shares sum to 1.
- Absolute game settings (PSI, degrees, lb/in, ...) are deliberately NOT produced. They are gated on the P3 data pilot, which supplies verified ranges and units per control.

Tests: 379 checks total (Release and ASan+UBSan), including every value carrying a reason, provenance, and confidence; pair sums; weight-distribution response; 500-run determinism.

## Defect found by the sanitizer build (fixed)

The ASan build failed the baseline determinism test while Release passed. Cause: `vr_value_result` has 8 bytes of trailing alignment padding that `vr_value_result_make` never wrote, so byte comparison of tunes compared garbage; ASan's stack fill made the garbage differ. Fix: `vr_value_result_make` and `vr_baseline_tune_generate` now zero the full record before writing fields. Lesson recorded: byte-level determinism claims require full-struct initialization, and sanitizer builds must run in CI.
