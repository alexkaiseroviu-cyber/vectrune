# Vectrune

Deterministic C++17 tuning engine for Forza Motorsport (2023) and Forza Horizon 6, exposed through a version-1 C ABI.

Vectrune is a commercial product in development whose goal is to become the category-leading Forza tuning calculator. Authoritative implementation lives on `vibe/verified-tuning-data-9d2fd0` (see `docs/state/reconciliation-2026-12-23.md`). The branch contains the C++17 engine and version-1 C ABI, a 6-vehicle community-unverified FM2023 pilot, experimental heuristics labeled as estimates, a browser mobile shell, and data-capture tooling. `main` README is stale. No native iOS or Android builds have been verified, and no in-game validation sessions have been recorded. Critical-path blocker: P3 verified data.

## Prerequisites

- CMake 3.16+
- C++17 compiler (GCC, Clang, or Apple Clang)
- Python 3.9+ (dataset tools)
- Optional: Ninja

## Build and run

```bash
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build
ctest --test-dir build
```

Debug + sanitizers:

```bash
cmake -S . -B build-asan -DCMAKE_BUILD_TYPE=Debug -DVR_SANITIZE=ON
cmake --build build-asan
ctest --test-dir build-asan
```

Dataset validation:

```bash
python3 tools/validate_data.py
```

UDP capture (Forza Data Out):

```bash
python3 tools/capture_data_out.py --port 5300 --out data/capture/session.csv
```

Browser UI (self-contained):

```bash
# open app/index.html in a browser
```

No environment variables are required for the core library. The capture script uses only command-line flags.

## Main modules

- **core** — C++17 engine (units, ranges, catalog, experimental calculations, validation records) with version-1 C ABI
- **data** — JSON schema, pilot FM2023 community dataset (6 vehicles, community_unverified), manifests
- **tools** — dataset import/validation and Forza Data Out UDP capture
- **app** — self-contained browser mobile UI shell
- **docs** — product mandate, ADRs, phase notes, platform readiness, telemetry sensors

## Testing

```bash
ctest --test-dir build --output-on-failure
python3 tools/validate_data.py
```

The C++ tests cover units, ranges, catalog resolution, and the C ABI. Dataset tests enforce schema and provenance. No in-game accuracy tests exist yet.

## Contributing

- Do not fabricate vehicle specifications or upgrade effects.
- Preserve provenance, verification status, and confidence on every value.
- Label experimental heuristics as estimates.
- Keep the C ABI version 1 stable unless a deliberate bump is documented.
- Add or update an ADR for architectural decisions.
- Run the C++ tests and `tools/validate_data.py` before pushing.

## License

License not yet specified in the repository.
