# Phase 2 Completion Report

Scope per `docs/phase-1/15-phase-2-specification.md`: roadmap P2 (data schema and provenance) and P4 (engine core skeleton).

## Status: COMPLETE FOR LOCAL SCOPE, WITH ONE NOT-RUN ITEM

Local acceptance tests pass in this environment. The CI workflow is written but has not run, because the repository has no remote. Phase 1 entry criteria were not all met when Phase 2 started (see caveats).

## Entry gate caveat
`docs/phase-1/14-phase-1-completion-report.md` said Phase 2 should wait for three items: (1) a live FH6 Data Out capture, (2) the official FM2023 Data Out page, (3) name clearance. You asked for Phase 2 to proceed while you handled your part. Status of the three:
1. Live capture: **not done** (needs the game and your machine). Parser work is not in this phase.
2. Official FM2023 page: **not retrieved**. The URL redirects to the support homepage in this environment.
3. Name clearance: **not done**. The code uses the working name "vectrune" only as a namespace. Nothing user-facing is named.

## Acceptance tests (from `15-phase-2-specification.md`)

| # | Test | Result |
|---|---|---|
| 1 | Validator: valid fixtures pass; each invalid fixture fails with its expected rule | **Pass** (`test_manifest_expectations_hold`, 7 fixtures) |
| 2 | Units round-trip within stated precision for all same-dimension pairs | **Pass** (6 groups, all pairs) |
| 3 | Range boundary tests (min, max, off-grid, bad definitions) | **Pass** |
| 4 | ABI test compiled as C11 against the header | **Pass** (`vr_abi_test`) |
| 5 | Determinism: 1,000 runs produce identical bytes | **Pass** (FNV-1a over raw output bytes, 10,240 values per run) |
| 6 | Sanitizer run (ASan, UBSan) with no reports | **Pass**, and the sanitizer was confirmed active with a canary (deliberate heap overflow detected) |
| 7 | Every fixture conforms to its declared schema_version | **Pass** (dev-mode validator, 0 schema errors on valid fixtures) |

Totals: 9 Python validator tests pass. 212 C++ checks pass in Release and in the sanitizer build. The C11 ABI test passes.

## Deliverables
- `data/schema/*.schema.json`: game, vehicle, upgrade, range, rule (JSON Schema 2020-12, `schema_version` 1).
- `tools/validate_data.py`: schema and provenance validator with dev and ship modes. Rule IDs documented in the file.
- `tools/tests/test_validate_data.py`: 9 tests.
- `data/fixtures/valid/` (synthetic, labeled) and `data/fixtures/invalid/` with `MANIFEST.json`.
- `core/include/vectrune/vectrune.h`: C ABI v1.
- `core/src/`: units, range checks, build validation, explanation record, ABI info.
- `core/tests/`: dependency-free test runner, golden conversions, C11 ABI test.
- `CMakeLists.txt`: Release build, `VR_SANITIZE` option.
- `.github/workflows/core.yml`: CI for validation, Release tests, sanitizer tests. **Not run.**
- `docs/adr/0001-core-language.md`: decision and measured local build times.
- `docs/phase-1/17-data-provenance-policy.md`: updated with the `synthetic_test` type and ship-mode rules.

## Important: the fixtures are synthetic
All records in `data/fixtures/` are invented to exercise the validator. They carry `synthetic_test` provenance and `SYNTH_TEST` as the game ID. They are not game data and must not be used as such. Ship mode rejects them. The golden conversions are checked by hand from SI definitions, not from game data.

## Deviations from the Phase 2 spec
- The spec asked for `game`, `vehicle`, `upgrade`, `range`, `rule`, and `provenance` schemas. Provenance is defined inside each schema (`$defs`), not as a separate file. Reason: avoids cross-file `$ref` resolution in the validator.
- The spec mentions Catch2 or GoogleTest. No framework was added: the environment has neither, and the tests fit in a small in-repo runner (ADR 0001).
- The spec's "CI on a clean checkout" cannot be shown here. The workflow file exists but has not run.
- ABI functions return `VR_ERR_NO_EXPLANATION` when reason ID or provenance is missing. This is stricter than the spec's wording, and it enforces NFR-02 in the core.

## Not in Phase 2 (deferred as the spec says)
- Baseline tune formulas (P5).
- Any game-specific number (P3).
- UI and on-device storage (P6, P8).
- Telemetry parsing (P12). The header has no telemetry entry points.

## Open items
- Run `.github/workflows/core.yml` on a real remote.
- Adopt a test framework only if the test count justifies it.
- Mobile build timing (P6 spike), recorded in ADR 0002 when made.
- Phase 1 items 1–3 above, owned by you or pending.
