# Phase 5 Step 1: source-confirmed defect priorities

Starting branch: `vibe/verified-tuning-data-9d2fd0` at `96894ae96a0dbf1964be091a6c61f9f4fd16498d`.

## P0
1. `core/src/catalog.cpp`: `field_known` accepts non-unknown unverified fields; `assess` can label calculations full without checking traceable evidence. Keep legacy support distinct from production readiness.
2. `apply_additive_effect` overwrites the base field's verification and confidence with the effect's, potentially increasing trust.
3. `resolve_configuration` sets `valid` after upgrade compatibility checks without validating vehicle data completeness; distinguish configuration validity from production eligibility.
4. Performance index effect uses `std::lround` then `int` conversion without a safe range check.

## P1
5. `core/include/vectrune/catalog.hpp` fields lack source identity, retrieval date, source reference and verification method.
6. `Engine::validate_configuration` does not reject duplicate vehicle identifiers.
7. The existing verification taxonomy does not explicitly represent conflicting/corroborated/unsupported evidence.

## P2
8. Add deterministic integrity tests, calibration evidence validation and CI coverage without replacing C++17 or the C ABI.

## Verification status
The CMake file declares four CTest executables. Actual build, test and CI outcomes have not been verified. The source fixtures in `core/tests/test_catalog.cpp` are synthetic, not evidence of production vehicle accuracy.

This file documents defects only. It does not claim that the fixes are implemented or tested.
