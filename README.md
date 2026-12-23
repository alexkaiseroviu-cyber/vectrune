# Vectrune

Working name for a mobile-first Forza vehicle tuning and engineering platform. The name is not cleared for use (see `docs/naming-and-branding.md`).

Status: **core and data infrastructure exist; no verified game dataset or mobile app exists yet.** The C++17 core, C ABI, JSON schemas, and Python dataset tools are documented in `docs/phase-3/data-gap-report.md`.

## Layout
- `core/`: deterministic C++17 calculation, catalog, configuration, and validation modules.
- `data/`: JSON Schemas and clearly labeled synthetic fixtures.
- `tools/`: schema validation and versioned dataset import/export.
- `docs/roadmap.md`: phased development roadmap with exit criteria.
- `docs/naming-and-branding.md`: name candidates, search results, logo notes.
- `branding/`: logo SVG, PNG preview, and the generator script.

## Ground rules
- Forza and other game trademarks are not used in the product name or logo.
- Game values are verified in-game before they are encoded; estimates are labeled as estimates.
- No competitor source code, data, or proprietary formulas are copied.
