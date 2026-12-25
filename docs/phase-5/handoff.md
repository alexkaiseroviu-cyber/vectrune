# Phase 5 Handoff

## Completed
- Audited repository at ed0c7e8 (Phase 4 heuristics, validation records, CMake mobile options, data-acquisition notes present).
- Investigated public sources. Only AmiralPatate/FM23Data provides usable computer-readable FM2023 vehicle specs.
- Implemented `tools/import_fm23_pilot.py` and generated `data/pilot/fm23-community/` (6 vehicles + game record).
- All pilot records carry field-level provenance: `community_submission` / `community_unverified` / low confidence.
- Dataset validates (0 schema errors) and has a deterministic manifest.
- No verified records, no real-game measurements, no fabricated values.

## Not completed / blocked
- Zero verified FM2023 or FH6 records (requires in-game second check).
- Zero real-game validation records (requires gameplay sessions / Data Out captures).
- Heuristic calibration not performed (no target measurements).
- iOS and Android builds: NOT VERIFIED (environment lacks Apple Clang toolchain and Android NDK).
- C ABI remains unchanged and previously verified on desktop.

## Next
Capture Data Out + manual specification checks for the 6 pilot vehicles, then promote only second-checked fields.
