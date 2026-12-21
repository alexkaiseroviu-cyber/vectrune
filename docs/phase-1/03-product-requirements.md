# 03 — Product Requirements

Priority: **P1** = needed for the first usable release (after data pilot); **P2** = needed for a complete v1; **P3** = later or conditional. Priorities match `docs/roadmap.md`.

## Functional requirements

| ID | Requirement | Priority | Acceptance criterion | Roadmap phase |
|---|---|---|---|---|
| FR-01 | Select a game and a vehicle from the local data package | P1 | Vehicle picker lists only vehicles with a verified record for the selected game | P6 |
| FR-02 | Enter build details: upgrades per part, drivetrain, tires per axle, class, PI | P1 | Invalid combinations are rejected with the rule that failed | P6 |
| FR-03 | Show which tuning controls are unlocked by the current build, and why others are locked | P1 | Each locked control cites the upgrade needed | P6 |
| FR-04 | Generate a baseline tune for road/track in the pilot game | P1 | Output passes range checks; every value has a reason and a source class | P5, P7 |
| FR-05 | Show balance controls (entry, exit, overall, ride, roll) and the underlying settings each one changes | P1 | Moving a balance control shows exactly which settings change and by how much | P7 |
| FR-06 | Edit any tune value within the verified range, with validation on every change | P1 | Out-of-range input is blocked with the verified range shown | P8 |
| FR-07 | Save, search, tag, and version tunes | P1 | Saved tune survives app restart and device restore from export | P8 |
| FR-08 | Export and import tunes in an open, documented, versioned format | P1 | Round-trip is identical for 100 random tunes | P8 |
| FR-09 | Compare two tunes side by side with a per-value diff | P2 | Diff matches the stored values exactly | P8 |
| FR-10 | Discipline presets: road/track, drift, drag, rally, off-road, touge, time attack | P2 | Each preset has a range test and in-game checks for its game | P9 |
| FR-11 | Gearing calculator with separate front and rear tire sizes and a validated power band | P2 | Gear outputs stay within verified ranges; front and rear sizes are independent | P9 |
| FR-12 | Symptom-based diagnosis (entry/mid/exit understeer and oversteer, wheelspin, braking instability) | P2 | Each symptom maps to ranked changes with reasoning; tested in-game on pilot cars | P10 |
| FR-13 | Import Data Out telemetry for a recorded session (FH6 documented format) | P2 | One recorded session imports and reproduces lap time and key channels | P12 |
| FR-14 | Log test runs against a tune (route, conditions, assists, notes) | P2 | Every test run stores the tune version and assist settings | P11 |
| FR-15 | Benchmark mode: compare two tunes under a fixed protocol | P2 | Report includes repeats, variance, and the protocol used | P11 |
| FR-16 | Constraint-based optimization | P3 | Enabled only for objectives validated in-game | P13 |
| FR-17 | Assistant answers questions using engine outputs and documentation | P3 | Adversarial test set: no numeric value that the engine did not return | P14 |
| FR-18 | Show data provenance and confidence for any value on screen | P1 | Tapping a value shows source, game version, verification status, and confidence | P2, P6 |
| FR-19 | Units setting (metric/imperial, PSI/bar) with conversion tests | P1 | Conversions round-trip within stated precision | P4 |
| FR-20 | Works offline for all core calculations | P1 | Airplane-mode test passes for generate, edit, save, export | P6 |

## Non-functional requirements

| ID | Requirement | Acceptance criterion |
|---|---|---|
| NFR-01 | Determinism | Identical input and data version produce byte-identical output on every supported platform (P4 test) |
| NFR-02 | Explainability | 100% of output values carry a reason and a source class (automated check) |
| NFR-03 | Data integrity | Schema validation and provenance checks run on every data build; a failed record blocks the build |
| NFR-04 | Performance | Baseline tune generation completes in under 100 ms on the target device (measured in P4 benchmark) |
| NFR-05 | Reliability | Crash-free session rate target set at P15 (proposed: ≥99.5%); measured in beta |
| NFR-06 | Accessibility | Dynamic type, VoiceOver labels on every control, contrast checks (WCAG AA as the goal) |
| NFR-07 | Privacy | No account required for core use; telemetry data stays on device unless the user exports it; privacy policy published before beta |
| NFR-08 | Licensing | No third-party data used without a recorded permission or license; attribution shown |
| NFR-09 | Maintainability | Engine modules have unit tests; coverage tracked; no module depends on UI code |
| NFR-10 | Versioning | Every tune and data record carries a schema version; migrations tested |

## Out of scope (explicit)
- Reading game memory, modifying game files, or automating game input.
- Copying ForzaTune Pro data or formulas.
- Publishing in-game share codes without verifying the car, class, and tune.
- Claiming superiority over any product without published benchmark results.

## Feature prioritization matrix

| Feature | Value to user | Evidence of need | Complexity | Validation difficulty | Priority |
|---|---|---|---|---|---|
| Baseline generation with reasons | High | Users value quick base tunes [R2], [R6] | M | H | P1 |
| Per-value provenance | High (trust) | Competitor gap (no provenance in public listings) [R2] | M | L | P1 |
| Balance controls with underlying settings | High | Competitor offers sliders [R2] | M | M | P1 |
| Versioned storage and export | High | Reported data loss [R4] | M | L | P1 |
| Gearing with separate tire sizes | High for advanced users | Reported gap [R3] | M | M | P2 |
| Discipline presets | Medium | Competitor offers [R2] | M | H | P2 |
| Symptom diagnosis | High | Not found in competitor listings | M | H | P2 |
| Telemetry import (FH6) | Medium–High | Telemetry tools exist [R19], [R20] | M | M | P2 |
| Benchmark mode | High (credibility) | Required by our strategy | M | M | P2 |
| Optimization search | Medium | Not documented for competitor | H | H | P3 |
| Assistant | Medium | Trend; no evidence of demand | M | M | P3 |
