# Phase 3 progress report

Date: 2026-12-23  
Branch: `vibe/verified-tuning-data-9d2fd0`  
Starting HEAD inspected: `bc99434`  
Status: **NOT COMPLETE**

## Audit summary

- Authoritative branch is `vibe/verified-tuning-data-9d2fd0`.
- PR #1 remains an open draft. CI on the previous head was green.
- Engine, C ABI, catalog, heuristics, importer, and 6-vehicle community pilot exist.
- Main README still says planning-only; that is stale.
- No in-game session is available here. No field can be promoted.

## Exit criteria

| Criterion | Status |
|---|---|
| Pilot game selected with evidence | Met — FM2023 |
| Repeatable provenance-enforced pipeline | Met for import and validation |
| 20 verified vehicles | Not met — 6 community_unverified |
| Second person confirms 5 | Not met — sample listed, pending |
| No synthetic/unverified data treated as ship-ready | Met — ship mode rejects the pilot |
| Calculation readiness grounded in real fields | Met — matrix written |
| Ship-mode gating | Met |
| Tests and builds pass | See verification section |
| Docs match reality | This report |

## Blocker

Direct in-game verification is unavailable in this environment. Inventing verified values is forbidden. Phase 3 cannot be closed until captures and a second-person sample exist.

## Next actionable step

Capture the six existing cars (Data Out + garage) and drop notes into `data/capture/`. Then second-check fields and only then add the remaining 14 candidates.

## Capture intake (added ed462ee follow-up)

- `tools/propose_from_capture.py` reads a Data Out CSV and writes a proposal.
- Proposals set `promotion_allowed: false` and `decision: pending_review`.
- They do not modify vehicle JSON and do not set verified status.
- `data/capture/*.pending.json` marks the six pilot cars as awaiting capture.

Still blocked on a real game session.

## Capture records (2cc5457 follow-up)

- Six structured records in `data/capture/records/`. All `awaiting_capture`.
- `tools/validate_capture_record.py` rejects incomplete records and any record without a confirmed second check.
- Operator sheet: `docs/phase-3/capture-operator-sheet.md`.
- Still blocked on a real game session. Zero verified vehicles.

## Candidate alignment (7293601 follow-up)

- Capture templates expanded for catalog-matched candidates.
- Candidate list corrected to cars that exist in FM23Data.
- Civic Si and Fiesta ST are not in the community catalog and were not invented.
- Verified vehicles: 0. Exit criterion not met.
