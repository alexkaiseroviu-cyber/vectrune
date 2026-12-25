# ADR 0002: Catalog, configuration, and validation modules

Status: Accepted for the Phase 3 data-driven infrastructure increment.

## Context

The Phase 2 core has deterministic units, range, build, and baseline APIs, but no typed vehicle/upgrade catalog or real-game validation model. The requested data-driven behavior must be added without replacing the working C ABI or inventing game values.

## Decision

- Add C++17 modules `catalog`, `calculations`, and `validation` to `vectrune_core`.
- Keep `core/include/vectrune/vectrune.h` and `VR_ABI_VERSION 1` unchanged.
- Use provenance-bearing `Field<T>` values and explicit `Verification`, `Confidence`, `Support`, and `Compatibility` states.
- Resolve configurations deterministically and hash canonical snapshots with FNV-1a.
- Keep JSON dataset import/export in the existing Python tooling, with schema and provenance validation before manifest generation.
- Label physics-based outputs as estimates until in-game calibration records support them.

## Alternatives considered

- Replacing the C ABI with a new interface: rejected because it would break existing consumers without a mobile migration.
- Adding a third-party JSON library to the core: rejected for this increment; the existing Python validator remains the JSON boundary.
- Treating community or real-world specifications as verified game data: rejected by the provenance policy.

## Consequences

- Existing C11 consumers remain source-compatible.
- New C++ consumers can use typed catalogs, but mobile bindings for these modules are not yet implemented or tested.
- Unknown upgrade effects and missing inputs remain visible in snapshots and calculation assessments.
- Dataset manifests are content-addressed; explicit dataset versions are preserved on import.
