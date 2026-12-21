# 15 — Phase 2 Implementation Specification

Phase 2 = roadmap **P2 (data schema and provenance)** and **P4 (engine core skeleton)**. It starts only after the Phase 1 completion report is accepted.

## Goal
A C++17 engine core that loads a versioned data package, validates it against a schema and provenance rules, validates user input against game rules and ranges, converts units, and returns deterministic, explainable output. It contains no baseline tuning formulas yet (those are P5).

## Entry criteria
- Phase 1 documents reviewed; `14-phase-1-completion-report.md` lists open items with owners.
- Name clearance is at least started (P0).
- Data permission status for any third-party import is recorded (RK-02).

## Deliverables (in order)

### D1. Repository layout (day 1)
```
vectrune/
  core/                 C++17 engine (CMake)
    include/vectrune/   public C ABI headers
    src/                implementation
    tests/              unit and golden tests
  data/
    schema/             JSON Schema files (draft 2020-12)
    fixtures/           sample and invalid records
    packages/           versioned data packages (none shipped in Phase 2)
  tools/                validators and build scripts (Python)
  docs/                 phase-1, adr, roadmap
```

### D2. JSON Schemas
- `game.schema.json`, `vehicle.schema.json`, `upgrade.schema.json`, `range.schema.json`, `rule.schema.json`, `provenance.schema.json`.
- Provenance is required on every value (see `17-data-provenance-policy.md`).
- Each schema has a `schema_version`.

### D3. Validator (tools)
- Validates schema and provenance rules from `17`.
- Fails on: missing provenance, unresolved conflict on a shipped record, unknown status enum, duplicate IDs, negative mass, range min ≥ max, step ≤ 0.
- Outputs a machine-readable report and exits non-zero on failure.

### D4. Core: units
- Length (in, mm, m), mass (lb, kg), pressure (PSI, bar, kPa), speed (mph, km/h, m/s), torque (lb-ft, N·m), power (hp, kW, W).
- Conversions as exact formulas with documented constants.
- Round-trip test within stated precision.

### D5. Core: validation
- Input build validation: drivetrain and upgrade combinations, class and PI consistency, tire sizes per axle.
- Range validation: each value within its verified range and step.
- Errors return rule IDs, not free text.

### D6. Core: explainable result type
- A `ValueResult` record: value, unit, setting name, reason text ID, rule IDs, data record IDs, provenance status, confidence.
- Reason text is looked up by ID from a localized table; the core never builds prose from numbers.

### D7. C ABI facade
- Opaque handles, explicit ownership, error codes, versioned header (`vectrune_abi_version`).
- No exceptions cross the ABI.

### D8. Determinism and golden tests
- Golden files for units, validation results, and the result record.
- Repeatability test: 1,000 runs produce identical bytes.
- Sanitizer build (ASan, UBSan) in CI.

### D9. CI
- Build and test on macOS (Apple Silicon) and Linux.
- Schema and fixture validation on every push.
- Coverage report (informational in P2; threshold set in P4 review).

## Acceptance tests (must all pass)
1. `validate_data` on the fixture set: all valid fixtures pass; all invalid fixtures fail with the expected rule ID.
2. Unit tests: units round-trip within stated precision for every supported unit pair.
3. Range tests: every boundary value (min, max, min-step, max+step) returns the expected accept or reject.
4. ABI test: a C program compiled against the header calls each function and receives expected error codes.
5. Determinism test: identical input bytes across 1,000 runs produce identical output bytes.
6. Sanitizer run: no reports.
7. Schema check: every fixture conforms to its declared `schema_version`.

## Out of scope for Phase 2
- Baseline tune formulas (P5).
- Any game-specific number not verified in P3.
- UI, storage on device (P6, P8).
- Telemetry parsing (P12), except a placeholder header reserved in the ABI.

## Risks specific to Phase 2
- ABI churn: freeze the ABI version before P6 starts.
- Premature optimization: keep the core simple; measure in P4 benchmark.
- Schema drift: schema version changes require a migration note.

## Definition of done
- All acceptance tests pass in CI on a clean checkout.
- `docs/adr/0001-core-language.md` (to be created in Phase 2) records the C++ decision with the measured build and test times.
- The data schema and provenance policy are referenced by the validator and by the docs.
- A Phase 2 completion note lists any failed or deferred items with owners.

## Estimated effort (relative)
M to L. Two engineers in parallel: one on schema and validator, one on the core and ABI.
