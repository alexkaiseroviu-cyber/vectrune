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
