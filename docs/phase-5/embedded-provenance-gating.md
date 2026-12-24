# Phase 5 Step 1: embedded provenance and production gating

## Implemented

- `provenance.hpp` defines the five evidence statuses and per-field source metadata.
- `Vehicle::evidence` stores game version, schema version, variant, record status and field sources with the vehicle itself. Existing `Field<T>` four-member aggregate initialization is preserved.
- `validate_vehicle_evidence` checks source completeness, ISO retrieval dates, duplicates, conflicting-source notes, confidence levels, canonical units for important numerical fields, and source coverage for every present vehicle field, including gear ratios and curve samples.
- Evidence-aware resolution uses embedded vehicle evidence when no explicit evidence is supplied. It fails closed for invalid/low-confidence evidence, blocks calculation assessments, clears recommendation hashes and returns deterministic issue codes.
- `ConfigurationSnapshot::production_ready` is false by default. The legacy two-argument resolver cannot set it true. Consumers MUST check `production_ready` before treating any result as a verified production recommendation; `Support::full` on the legacy path only means inputs appear complete under legacy rules.
- Synthetic tests cover embedded provenance, invalid units, deterministic errors, schema rejection and non-production readiness.

## Deliberate safety boundary

The checker always emits `independent_verification_pending`, even when source labels claim verified. A label, URL or synthetic fixture is not sufficient evidence of authenticity. Production eligibility remains blocked until independent evidence review and complete upgrade provenance checks are implemented. No real vehicle or calibration measurements were added.

## Known limitations

- The legacy two-argument resolver remains callable and can still report `Support::full`; it always reports `production_ready == false`. Existing consumers that ignore the new flag must be updated before shipping.
- Field provenance is stored in the enclosing `Vehicle::evidence.sources` keyed by field name rather than individually in `Field<T>` to preserve existing aggregate initialization.
- The integrity checker is not yet exhaustive for upgrade compatibility, all range semantics, supported game identifiers, or source authenticity.
- No iOS or Android build is claimed. Build/CTest/CI outcomes must be reported from actual executions, not from registration of targets.

**Step 1 remains incomplete.**
