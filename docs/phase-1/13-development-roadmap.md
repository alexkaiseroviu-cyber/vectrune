# 13 — Development Roadmap (Phase 1 view)

The authoritative roadmap is `docs/roadmap.md` at the repository root. This document shows how Phase 1 feeds it, and how the Phase 1 brief's "Phase 2" maps onto the roadmap numbering.

## Numbering note
The Phase 1 brief uses "Phase 1" for research and "Phase 2" for implementation. The roadmap uses P0–P15. This file defines the mapping:

| Brief phase | Roadmap phases | Content |
|---|---|---|
| Phase 1 | P0, P1 | Foundation, naming, research and specification (this folder) |
| Phase 2 | P2, P4 | Data schema with provenance, and the deterministic engine skeleton (see `15-phase-2-specification.md`) |
| Phase 3 | P3, P5 | Data pilot (20 verified cars) and the baseline tune model |
| Phase 4 | P6, P7 | iOS shell, garage, and tune generator |
| Phase 5 | P8, P9 | Tune editor, library, export, disciplines, gearing |
| Phase 6 | P10, P11 | Diagnosis and the validation lab / benchmark |
| Phase 7 | P12, P13, P14 | Telemetry import, optimization (conditional), assistant |
| Phase 8 | P15 | Beta and release |

## Phase dependency diagram

```mermaid
flowchart TD
  P0[P0 Foundation and name clearance] --> P1[P1 Research and specification]
  P1 --> P2[P2 Data schema and provenance]
  P1 --> P4[P4 Engine core skeleton]
  P2 --> P3[P3 Data pilot]
  P3 --> P5[P5 Baseline model v1]
  P4 --> P5
  P2 --> P6[P6 Mobile shell and garage]
  P5 --> P7[P7 Tune generator]
  P6 --> P7
  P7 --> P8[P8 Editor, library, export]
  P8 --> P9[P9 Disciplines and gearing]
  P5 --> P10[P10 Diagnosis]
  P9 --> P10
  P7 --> P11[P11 Validation lab and benchmark]
  P10 --> P11
  P11 --> P12[P12 Telemetry import]
  P11 --> P13[P13 Optimization - conditional]
  P11 --> P14[P14 Assistant]
  P12 --> P15[P15 Beta and release]
  P13 --> P15
  P14 --> P15
```

Critical path: P0 → P1 → P2 → P3 → P5 → P7 → P11 → P15.

## Status update
- Phase 2 (P2, P4) local scope complete: see `docs/phase-2/completion-report.md`. Started before Phase 1 entry items 1–3 closed, at the owner's direction.

## Phase 1 exit criteria (summary)
Met or not is stated in `14-phase-1-completion-report.md`.

## Measurable exit criteria by roadmap phase (from `docs/roadmap.md`)
See `docs/roadmap.md` for full text. Summary:
- P2: schema validates sample records; invalid fixtures rejected; no record without provenance.
- P3: 20 records with complete provenance; 5-record second check.
- P4: unit tests pass; range tests cover pilot game; byte-identical output across runs and platforms.
- P5: 20 pilot tunes; 5 applied in-game with screenshot confirmation; every value has a reason.
- P6: runs on simulator and one device; loads pilot data offline; 30-minute crash-free session.
- P7: 5 testers complete the flow; app values match engine output exactly.
- P8: 100-tune round-trip identical; migration tests pass.
- P9: range tests per preset; gearing stays in verified range.
- P10: diagnosis rules tested; recommended change tested in-game with recorded result.
- P11: protocol run at least 3 times per arm; results published with methodology.
- P12: one recorded session reproduces lap time and channels, or the phase is cancelled and recorded.
- P13: beats baseline with confidence interval excluding zero, or stays off.
- P14: adversarial set: no numeric values the engine did not return.
- P15: TestFlight beta with a fixed group; targets met; store review passed.

## Feature prioritization
See `03-product-requirements.md` (feature prioritization matrix) and `02-competitive-analysis.md` (feature comparison matrix).

## Game support
See `04-forza-game-compatibility.md`.
