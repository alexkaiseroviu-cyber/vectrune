# Phase 5: confidence propagation and numeric safety

Implemented on `vibe/verified-tuning-data-9d2fd0` in `core/src/catalog.cpp`.

## Confidence handling

- Upgrade additive effects preserve the weaker confidence of base and effect.
- The derived legacy verification classification cannot become verified when either contributor is unverified.
- Drivetrain replacements also preserve the weaker verification and confidence.
- A missing or non-finite effect marks the derived field unknown rather than treating it as verified.
- Legacy `Support::full` is still NOT evidence of field-level provenance or production readiness.

## Numeric handling

- Numeric `Field<double>` values must be finite to be considered known.
- Additive effects reject non-finite sums and non-positive derived mass/power/torque, retain the last numeric value, and mark its status unknown.
- Performance-index effects round in `long double`, range-check against `int` bounds before conversion, and reject invalid effects without mutating the index.
- Rejected PI effects appear in `unknown_upgrade_effects` and `missing_required_data`.

## Regression coverage

`core/tests/test_integrity.cpp` adds synthetic tests for low-confidence base/effect propagation, drivetrain replacement, extreme performance-index adjustment and floating-point overflow. No synthetic values represent production vehicle data.

## Outstanding verification and limitations

- GitHub commits are confirmed, but a local repository checkout was blocked by sandbox policy. Build, CTest and CI results are not verified. No test-pass claim is made.
- `core/src/catalog.cpp` still uses legacy verification classifications and does not consume the separate provenance-integrity API. Production eligibility remains gated elsewhere and is not established by `Support::full`.
- These changes intentionally preserve the public C header and exported function signatures; binary ABI tests have not been executed.
- The general data-integrity and calibration acceptance criteria of Phase 5 Step 1 remain incomplete.
