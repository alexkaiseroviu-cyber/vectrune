# Repository state reconciliation — 2026-12-24

Live inspection of `alexkaiseroviu-cyber/vectrune` before Phase 7 edits:

- `main` = `9a0db97` (bootstrap only; stale status text).
- `vibe/verified-tuning-data-9d2fd0` = `96894ae`; open draft PR #1 into `main`.
- `vibe/phase-6-core-engine` = `d77065c`; newest development branch and the
  head used for Phase 7. It includes all earlier work plus the Phase 6 tuning
  engine layer.
- `runcloud/migrate-runners` = `c20de95`; open PR #2 into `main`.
- CI on `d77065c`: `data-validation` passed; `core-release` and
  `core-sanitizers` failed compiling `core/tests/test_tuning_engine.cpp`.

Phase 7 work is on `vibe/phase-6-core-engine`. PR #1 was not merged or
modified. At the time of writing:

- 0 verified vehicles; 6 community-unverified FM2023 pilot vehicles.
- 0 real-game benchmark records; 1 synthetic fixture and 7 protocols.
- 0 live Data Out captures; parser verified with synthetic packets.
- No engine calibration applied; all heuristics remain `heuristics-v2`.
- iOS/Android builds NOT VERIFIED.
- CI status is the latest run on this branch (see PR/checks page); implementation
  commits are `3449488` (C++ benchmark core + Phase 6 compile fix), `57c7509`
  (telemetry + Python tooling/protocols/schemas/fixture), `e31e997` (CI fixes
  and Phase 7 documentation).
