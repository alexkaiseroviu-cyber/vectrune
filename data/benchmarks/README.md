# Vectrune benchmark data

This directory separates test procedures from recorded observations.

- `protocols/` holds `benchmark_protocol` records. A protocol is a procedure
  definition only (`status: procedure_only_untested`). It never claims that a
  test was run.
- `synthetic/` holds dev-only `benchmark_record` fixtures with
  `record_class: synthetic_fixture` and `verification_status: synthetic_test`.
  They are fabricated for software tests and are **not real-game evidence**.
- `records/` is where real benchmark records belong once captured. It is
  currently empty because no in-game benchmark session has been performed.

## Record classes

| record_class | source_type | verification_status | Use |
|---|---|---|---|
| `synthetic_fixture` | `synthetic_test` | `synthetic_test` | software tests only; never release eligible |
| `community_observation` | `community_submission` | `community_unverified` or `observed_unchecked` | reported by others; not verified |
| `unverified_user_submission` | `user_submission` | `unverified_submission` or `unknown` | app/user submission pending review |
| `internal_observation` | `internal_test` | `observed_unchecked` or `second_checked` | internal run; independent verification still required |
| `independently_verified` | `independent_verification` | `independently_verified` | second check recorded; eligible for calibration gating |

A benchmark record cannot be created with `independently_verified` unless
`provenance.second_check` contains the independent second-check note. The
calibration dataset builder includes only independently verified records and
still reports release eligibility separately.

## Commands

```bash
python3 tools/benchmark.py validate data/benchmarks/protocols data/benchmarks/synthetic
python3 tools/benchmark.py analyze data/benchmarks/synthetic/benchmark_synthetic_accel.json
python3 tools/benchmark.py report data/benchmarks/synthetic/benchmark_synthetic_accel.json
python3 tools/benchmark.py calibrate data/benchmarks --out build/calibration-dataset.json
```

No real benchmark record is checked in. Do not create one without a completed
in-game session and its recorded conditions.
