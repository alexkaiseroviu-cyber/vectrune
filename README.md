# Vectrune

Deterministic C++17 tuning engine for Forza Motorsport (2023) and Forza Horizon 6, exposed through a version-1 C ABI.

Vectrune is a commercial product in development whose goal is to become the category-leading Forza tuning calculator. Authoritative implementation lives on `vibe/phase-6-core-engine` (Phase 7 benchmark/telemetry work; PR #1 is a draft on the older `vibe/verified-tuning-data-9d2fd0` branch and does not include these commits). The branch contains the C++17 engine and version-1 C ABI, a 6-vehicle community-unverified FM2023 pilot, experimental heuristics labeled as estimates, a browser mobile shell, corrected Data Out telemetry parsing, and benchmark/calibration/regression tooling. `main` README is stale. No native iOS or Android builds have been verified; there are 0 verified vehicle records, 0 real-game benchmark records, and 0 live telemetry captures. Critical-path blocker: P3 verified data.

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
python3 tools/capture_data_out.py --port 5300 --out data/capture/session.csv \
  --raw-out data/capture/session.raw
python3 tools/telemetry.py summarize data/capture/session.raw --out data/capture/session-summary.json
```

Benchmark validation, reporting, calibration gating, and regression:

```bash
python3 tools/benchmark.py validate data/benchmarks/protocols data/benchmarks/synthetic
python3 tools/benchmark.py report data/benchmarks/synthetic/benchmark_synthetic_accel.json
python3 tools/benchmark.py calibrate data/benchmarks --out build/calibration-dataset.json
python3 tools/benchmark.py regress --previous old.json --current new.json
```

Browser UI (self-contained):

```bash
# open app/index.html in a browser
```

No environment variables are required for the core library. The capture script uses only command-line flags.

## Main modules

- **core** — C++17 engine (units, ranges, catalog, experimental calculations, validation records, benchmark/repeatability/calibration/regression core) with version-1 C ABI
- **data** — JSON schemas, pilot FM2023 community dataset (6 vehicles, community_unverified), benchmark protocols/synthetic fixtures, manifests
- **tools** — dataset import/validation, corrected Forza Data Out capture and telemetry pipeline, benchmark validation/reports/calibration/regression, empirical optimizer
- **app** — self-contained browser mobile UI shell
- **docs** — product mandate, ADRs, phase notes, audit/architecture/telemetry/calibration/mobile readiness, platform readiness

## Testing

```bash
ctest --test-dir build --output-on-failure
python3 -m unittest discover -s tools/tests -v
python3 tools/validate_data.py data/fixtures/valid
```

The C++ tests cover units, ranges, catalog resolution, heuristics, tuning engine, benchmark statistics/calibration/regression, and the C ABI. Python tests cover dataset validation, provenance, telemetry parsing (synthetic packets), benchmark schema/comparison/reporting/calibration/regression, optimizer constraints, and CLI behavior. All checked-in benchmark and telemetry fixtures are explicitly synthetic. No in-game accuracy tests exist yet.

## Contributing

- Do not fabricate vehicle specifications, upgrade effects, or in-game benchmark results.
- Preserve provenance, verification status, and confidence on every value.
- Label experimental heuristics as estimates.
- Never promote a synthetic fixture or unverified record to calibration evidence.
- A protocol is not a test result; benchmark records require real attempts and provenance.
- Keep the C ABI version 1 stable unless a deliberate bump is documented.
- Add or update an ADR for architectural decisions.
- Run the C++ tests and Python test suite before pushing.

## License

License not yet specified in the repository.
