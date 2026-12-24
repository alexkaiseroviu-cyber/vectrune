# Phase 7 — Controlled test protocols

Seven procedures are implemented under `data/benchmarks/protocols/`:

| Protocol ID | Discipline | Primary metric | Min attempts | Secondary / documented measures |
|---|---|---|---|---|
| `accel-0-100-kmh` | acceleration | `time_0_100_kmh` (s, lower better) | 3 | 0–200 time, peak wheelspin slip ratio, gear transitions, run CV |
| `brake-100-0` | braking | `braking_distance_100_0_m` (m, lower better) | 3 | braking time, yaw-rate variability, lockup events, subjective corner-entry rating |
| `cornering-defined-sequence` | cornering | `corner_sequence_time_s` (s, lower better) | 3 | peak lateral accel, yaw-rate variability, steering response, subjective understeer/oversteer ratings |
| `circuit-lap` | circuit | `lap_time_s` (s, lower better) | 3 | sector time, lap-time CV, valid lap count, degradation per lap |
| `drag-402m` | drag | `elapsed_time_402m_s` (s, lower better) | 3 | trap speed, 0–60 launch time, peak slip, run CV |
| `drift-defined-section` | drift | `drift_angle_stddev_deg` (deg, lower better) | 5 | initiation time, spinouts, transitions, separate subjective control rating |
| `offroad-surface-loop` | off_road | `surface_loop_time_s` (s, lower better) | 3 | surface braking distance, mean slip, yaw variability, suspension travel, control CV |

Every protocol includes fixed/variable conditions, procedure steps, attempt
validity rules, controls, unavailable/subjective metrics, and limitations.

## What the protocols do and do not claim

- All protocols are `status: procedure_only_untested`. No protocol file claims
  a test occurred.
- `data/benchmarks/synthetic/` contains one clearly labelled synthetic fixture
  for software tests. `data/benchmarks/records/` is empty: **0 real-game
  benchmark records** exist.
- Primary metric thresholds are documented provisional development defaults
  (e.g. 0.05 s for 0–100 km/h) and must be revised from measured repeatability;
  missing thresholds force `inconclusive`, never a fabricated improvement.
- Braking and cornering protocols do not assume that higher brake pressure,
  a specific brake balance, or any single setting is an improvement; outcomes
  must be measured.
- Drift quality is explicitly separated into objective consistency indicators
  and driver-specific subjective ratings that are never combined into an
  objective score.
- Off-road availability depends on the selected game exposing the route and
  telemetry fields; fields are marked unavailable if not exposed.

## Environmental controls

All protocols require recording game build, vehicle, upgrades, tune hashes,
tires, assists, controller, driver, track/route, direction, surface, weather,
and tire state. Where a variable cannot be controlled, it must be documented in
the record's `limitations`; if the configuration is not equivalent, the
comparison is rejected as `not_comparable`.
