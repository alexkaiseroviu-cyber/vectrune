# Assumptions and real-data dependencies

- All vehicle records, tune numbers, supported-discipline flags, setting ranges, reason text, rule IDs, confidence scores, data record IDs, game version, and data version are illustrative placeholders.
- The demo vehicle list is a small static list; it is not an authoritative catalog and is not filtered by actual game availability.
- Build ranges (weight 1000–5000 kg; PI 100–999; tire widths 100–500) are prototype validation bounds, not game restrictions.
- Front weight percent accepts 1–99; exact boundary semantics are enforced.
- Suspension selector represents installed suspension level, not verified component compatibility.
- Balance control mappings are generic placeholder mappings; no real tuning engine runs.
- Tune calculation uses a simulated delay and does not generate validated values. Dedicated calculation-error state is not fully wired.
- Test logs and tune library are in-memory only and reset on reload; import error is simulated; export emits a local JSON download.
- Compare is a visual placeholder and does not compute true tune-to-tune deltas.
- Theme options are a demo; system theme behavior is not implemented.
- No network, external dependencies, backend, game artwork, game/car logos, or competitor names are included.
- Real app must bind every result to exact game, game version, car, build/upgrades, data package version, provenance, and confidence.
