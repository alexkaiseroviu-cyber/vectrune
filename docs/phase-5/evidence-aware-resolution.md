# Evidence-aware configuration resolution

## API

The existing `Engine::resolve_configuration(vehicle_id, upgrades)` is retained for legacy structural/upgrade resolution. Its `Support::full` is **not** production verification.

The new C++17 overload `Engine::resolve_configuration(vehicle_id, upgrades, evidence)` invokes existing resolution and `validate_catalog_integrity` against the supplied catalog evidence. The engine does not synthesize missing provenance.

## Fail-closed behavior

- Hard integrity errors set `snapshot.valid = false`.
- Low-confidence evidence, incomplete inputs, and unresolved upgrade effects force `snapshot.support = Support::unsupported` and all calculation assessments to unsupported.
- Deterministic structured issue strings use `integrity:<severity>:<code>:<path>`; capability failures use `capability:<code>`.
- Blocked recommendations have an empty configuration hash. No verified tune is emitted.
- Issues are sorted and deduplicated.
- Existing structural resolution and C ABI declarations are unchanged.

## Current limitations

The evidence checker intentionally reports `field_coverage_not_established` until complete field-level provenance coverage is implemented. Thus the new overload cannot yet authorize production calculations, even for a record with a `verified` label. This is intentional fail-closed behavior, not an empirical validation result.

The legacy two-argument overload remains available for compatibility and is **not** evidence-gated. Callers requiring production confidence must use the evidence-aware overload and check both `valid` and `support`. Future mobile integrations must not mistake the legacy API for verified readiness.

The six CTest targets are registered, including synthetic-only validated-resolution tests. No local build, test or CI execution has been verified; no passing-test claim is made. No real vehicle or calibration data was created.
