# Vectrune Development Roadmap

Status: **P3 verified-data exit is not met (0 verified). P5 calculation readiness is documented; no calculation is release eligible. Phase 6 core tuning engine architecture advanced with structured TuneResult, discipline objectives, explicit missing-input reporting, and constraint validation. Phase 7 benchmark, telemetry, calibration-dataset, reporting, regression, and empirical optimization infrastructure is implemented; 0 real-game benchmark records and 0 real telemetry captures exist, so P11 exit criteria remain unmet. All outputs remain heuristic/estimated. See docs/phase-6/engineering-status.md and docs/phase-7/engineering-status.md.**
Sizes (S/M/L) are relative effort, not calendar dates. Dates should be set only after Phase 1 evidence is in.

## Principles
- Each phase ends with a measurable exit criterion. A phase is not done because files exist.
- Game-specific behavior is verified in-game before it is encoded. Nothing is treated as a verified game value until it is tested.
- One game and one discipline first. Breadth comes after the pilot works end to end.
- No superiority claim is published until the benchmark in Phase 11 has run and been reported.

## Phase dependency graph

```mermaid
flowchart TD
  P0[P0 Foundation and name clearance] --> P1[P1 Research and specification]
  P1 --> P2[P2 Data schema and provenance]
  P1 --> P4[P4 Engine core skeleton]
  P2 --> P3[P3 Data pilot: 20 verified vehicles]
  P3 --> P5[P5 Baseline tune model v1]
  P4 --> P5
  P2 --> P6[P6 Mobile shell and garage]
  P5 --> P7[P7 Tune generator and explanations]
  P6 --> P7
  P7 --> P8[P8 Tune editor, library, export]
  P8 --> P9[P9 Disciplines and gearing]
  P5 --> P10[P10 Handling diagnosis]
  P9 --> P10
  P7 --> P11[P11 Validation lab and benchmark]
  P10 --> P11
  P11 --> P12[P12 Telemetry import]
  P11 --> P13[P13 Optimization search]
  P11 --> P14[P14 AI assistant over validated APIs]
  P12 --> P15[P15 Beta and release]
  P13 --> P15
  P14 --> P15
```

Critical path: P0 → P1 → P2 → P3 → P5 → P7 → P11 → P15.
Parallel after P1: data (P2–P3), engine (P4), and app shell (P6).

## Phases

### P0 — Foundation and name clearance (S)
- Goal: repository, naming, and working rules in place.
- Deliverables: repo with README, license decision, contribution rules, name clearance memo (see `naming-and-branding.md`).
- Exit: full trademark, app-store, and domain search completed and recorded; counsel review requested. Name cleared or replaced.

### P1 — Research and specification (M)
- Goal: evidence-based product, game, and architecture decisions.
- Deliverables: the Phase 1 documents set (competitor feature matrix, Forza game compatibility matrix, vehicle data research, engine architecture, mobile stack evaluation, validation and benchmark protocols, risk register).
- Exit: every claim tagged with an evidence class (verified fact, official, documented engineering, community, experimental, estimate, assumption, hypothesis). Mobile stack chosen with written tradeoffs. Reviewed once.

### P2 — Data schema and provenance (S)
- Goal: a vehicle, upgrade, and tune data model that enforces provenance.
- Deliverables: JSON Schema for vehicle, upgrade, and tune records; provenance fields (source, source date, game version, verification status, confidence, revision, notes, limitations); validator and tests.
- Exit: schema validates the sample records; deliberately invalid fixtures are rejected by tests; no record can be saved without provenance.

### P3 — Data pilot (M)
- Goal: a small, fully verified dataset.
- Deliverables: 20 vehicles in one game (candidate: Forza Motorsport 2023; a community spreadsheet exists for it, but its data quality is not yet verified) with stock values, upgrade availability, and tuning ranges, each recorded by in-game observation or a permitted source.
- Exit: 20 records, each with complete provenance, with a second person confirming a random sample of 5 against the game.

### P4 — Engine core skeleton (M)
- Goal: deterministic, testable calculation foundation.
- Deliverables: units module, parameter range validation, deterministic output, explainable result structure. Implementation language follows the P1 decision.
- Exit: unit tests pass; range tests cover every parameter in the pilot game; identical input produces byte-identical output across repeated runs and across the target platforms.

### P5 — Baseline tune model v1 (M)
- Goal: a first baseline tune for road/track in the pilot game.
- Deliverables: documented rule-based formulas with per-parameter reasoning, calibrated only where P3 data supports it.
- Exit: tunes generated for the 20 pilot vehicles; 5 of them applied in-game with values confirmed by screenshot; every output value carries a reason string. No claim of optimality.

### P6 — Mobile shell and garage (M)
- Goal: the app launches, stores a garage, and selects vehicles, offline.
- Deliverables: iOS app shell (stack per P1), garage, vehicle picker reading the local data package, build inputs.
- Exit: runs on simulator and one physical device; loads the pilot dataset with no network; crash-free in a 30-minute scripted session.

### P7 — Tune generator and explanations (M)
- Goal: a user generates and copies a tune end-to-end.
- Deliverables: generator screen, explanation view, copy-to-game output.
- Exit: 5 testers complete the flow unaided; task success and time recorded; generated values match the engine output exactly (automated check).

### P8 — Tune editor, library, export/import (M)
- Goal: tunes can be saved, edited, versioned, and moved between devices.
- Deliverables: editor with diff view, library with search and tags, versioned export/import format (documented and open).
- Exit: export→import round-trip is identical for 100 random tunes; a migration test covers each format version; data survives relaunch.

### P9 — Disciplines and gearing (M)
- Goal: drift, drag, rally, and off-road presets; gearing calculator.
- Deliverables: one preset set per discipline (each verified in-game for its game), gearing calculator constrained to game-allowed ranges.
- Exit: every preset has a range test and at least 3 in-game checks; gearing outputs never leave the verified ranges.

### P10 — Handling diagnosis (M)
- Goal: symptom-driven adjustments with reasoning.
- Deliverables: symptom taxonomy (entry understeer, exit oversteer, wheelspin, brake instability, etc.), ranked adjustments, explanation text.
- Exit: diagnosis rules covered by tests; on pilot cars, the recommended change is tested in-game with the P11 protocol and the result recorded, whether it helped or not.

### P11 — Validation lab and benchmark (L)
- Goal: a repeatable way to measure tunes, and the first fair comparison against ForzaTune Pro.
- Deliverables: test-route protocol, lap and handling logging sheet, benchmark harness, matched-condition comparison (same car, game version, upgrades, tires, track, conditions), uncertainty reporting.
- Exit: the protocol has run at least 3 times per arm with reported variance; results are published with methodology, whether they favor Vectrune or not.
- Current state (Phase 7 branch): protocol definitions (7 disciplines), benchmark/telemetry/calibration/reporting/regression tooling, and a synthetic fixture exist. **Exit not met:** 0 real-game benchmark runs, 0 live telemetry captures, 0 verified vehicles.

### P12 — Telemetry import (M, conditional)
- Goal: import recorded session data where the game and platform support it.
- Deliverables: importer for a supported method (only if P1 confirms one for the pilot game), mapping to the lap log.
- Exit: one recorded session imports and reproduces its lap time and key channels; if no supported method exists, the phase is cancelled and this is recorded.

### P13 — Optimization search (L, conditional)
- Goal: constraint-based search over tune parameters for stated objectives.
- Deliverables: search engine with bounds from the data layer, objectives defined from P11 metrics.
- Exit: on the pilot set, the optimizer beats the P5 baseline on the chosen objective with confidence intervals excluding zero in-game. If not, the feature stays off.

### P14 — AI assistant over validated APIs (M)
- Goal: a natural-language interface that never invents numbers.
- Deliverables: assistant that calls engine APIs and explains returned results.
- Exit: adversarial test set (at least 50 prompts asking for untested numbers) shows the assistant returns only engine-sourced values or refuses.

### P15 — Beta and release (L)
- Goal: a controlled public beta.
- Deliverables: accessibility pass, privacy policy, store metadata, TestFlight beta, crash reporting, support channel.
- Exit: TestFlight beta with a fixed tester group; crash-free session rate and task-completion targets set in P1 are met; store review passed.

## Game expansion (after P15)
Each additional game (Forza Horizon 5, Forza Horizon 6, Forza Motorsport 7, and others) is a separate track: compatibility matrix entry, data pilot, range tests, and in-game verification. None is assumed to share tuning ranges or physics with another game.

## Risks that can block phases
- Data availability for the pilot game (P3). Mitigation: choose the pilot game only after P1 evidence.
- Telemetry access may not exist (P12). Mitigation: conditional phase.
- Trademark conflict on the name (P0). Mitigation: clearance before spend.
- Terms-of-service constraints on game data and reverse engineering. Mitigation: only permitted sources and in-game observation.
