# Vectrune — Repository State Reconciliation

Date: 2026-12-23  
Method: live GitHub inspection (branches, commits, PR #1, CI) plus local working tree. Commit messages were not trusted alone.

## 1. Main branch

- Ref: `main`
- Commit: `9a0db97` — “prototype: design-agent deliverable + 2 fixes, browser review”
- README on main still says: “Status: planning. No engine, app, or data exists yet.”
- That README is **stale**. Main already contains Phase 1 docs, Phase 2 schemas, a C++17 core skeleton, a structure-only P5 baseline ABI, and a browser prototype.

## 2. Implementation branch

- Ref: `vibe/verified-tuning-data-9d2fd0`
- Commit: `04821fc` — “Improve UI accessibility (React app)”
- Ahead of main by 13 commits; main is a direct ancestor (clean fast-forward possible).
- Reported Phase 5 commit `34587c6` exists on this branch (“Add mobile tuning workspace UI”).
- Phase 5 dataset commit is `58cc194` (“Phase 5: community-reported FM2023 pilot dataset and importer”).

## 3. Pull request

- PR #1: https://github.com/alexkaiseroviu-cyber/vectrune/pull/1
- State: open, draft
- Base: `main` @ `9a0db97`
- Head: `vibe/verified-tuning-data-9d2fd0` @ `04821fc`
- Mergeable: clean
- CI (latest): `core-release` success, `core-sanitizers` success, `data-validation` success
- Not merged. Do not merge automatically.

## 4. Verified implementation (on the vibe branch)

| Area | Evidence | Status |
|---|---|---|
| C++17 engine + C ABI v1 | `core/`, `vectrune.h`, tests | Present |
| Catalog, configuration, validation records | `catalog.cpp`, `validation.hpp` | Present |
| Experimental heuristics | `calculations.cpp` (tire, spring, ARB, alignment, damping, aero, diff) | Present, labeled estimated / low |
| JSON schema + provenance validator | `data/schema/`, `tools/validate_data.py` | Present |
| Pilot dataset | `data/pilot/fm23-community/` — 6 vehicles | Present, all `community_unverified` |
| Importer | `tools/import_fm23_pilot.py` | Present |
| UDP capture | `tools/capture_data_out.py` | Present, no live captures |
| Browser mobile shell | `app/index.html` + React `app/src/` | Present, not a native app |
| Platform notes | `docs/phase-6/platform-readiness.md` | Present; native builds NOT VERIFIED |
| Product mandate + ADR 0003 | `docs/product/`, `docs/adr/0003-*.md` | Present |

## 5. Missing relative to roadmap exit criteria

- P0: name clearance not complete.
- P1: research docs exist; full evidence-class tagging and reviewed decisions are incomplete.
- P3: exit requires 20 verified vehicles with second-person sample. Have 6 community-unverified records. **Not met.**
- P4: skeleton and determinism exist; range tests do not cover every pilot-game parameter. Partial.
- P5: structure-only baseline on main; experimental heuristics on branch. No in-game screenshot confirmation. **Not met.**
- P6: browser shell exists. Simulator and physical-device runs are **NOT VERIFIED**.
- P7–P15: not started.

## 6. Branch divergence

- `git rev-list --left-right --count main...HEAD` → `0 13`
- No conflicting parallel implementation on main. The vibe branch is a strict superset of main.

## 7. Conflicting documents

- `main:README.md` claims planning-only / no engine. False for both main (skeleton exists) and the vibe branch.
- Branch `README.md` (updated in `a46f2d0`) is accurate for the vibe branch.
- Roadmap status line is closer to reality but still predates the pilot and heuristics.

## 8. Authoritative development path

- Treat `vibe/verified-tuning-data-9d2fd0` as the authoritative implementation branch.
- Do not restart. Do not duplicate the engine or the pilot.
- Do not merge PR #1 until a human decides; it is mergeable and CI-green.
- Critical path blocker is **P3 verified data**. P5 and P7 cannot honestly exit without it.
- Parallel useful work: harden the browser shell, keep capture tooling ready, and second-check pilot fields when real Data Out / garage notes exist.

## Recommended next phase

**P3 data pilot (verification track), with P6 shell kept current.**

Rationale: the engine, schema, experimental heuristics, and a 6-vehicle community pilot already exist. The roadmap exit for a trustworthy baseline requires verified (or at least second-checked) vehicle data. Continuing to add unverified calculations would not advance the critical path.
