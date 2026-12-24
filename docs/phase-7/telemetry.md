# Phase 7 — Telemetry acquisition and processing

## Sources and verified layout facts

Official field order: Forza Motorsport "Data Out" documentation
(https://support.forza.net/hc/en-us/articles/21742934024211-Forza-Motorsport-Data-Out-Documentation).
FM2023 carries forward the FM7 Sled and Dash structures; it adds tire wear and
track ordinal fields to Dash.

The previous capture script used Dash offsets starting at byte 244 (Horizon
padding) even for 311/331-byte FM packets. **Fixed:** the FM Dash block starts at
byte 232, so `Speed` is at 244 (`Power` 248, `Torque` 252, `DistanceTraveled`
280, `BestLap` 284, `LastLap` 288, `LapNumber` 300, `Accel` 303, `Brake` 304,
`Gear` 307, `Steer` 308). The FM2023 extras start at 311 (`TireWear` ×4,
`TrackOrdinal` at 327).

## Supported packet sizes

| Size | Layout name | Status |
|---|---|---|
| 232 | `sled` | Official FM7/FM2023 field order |
| 311 | `dash_fm7` | Official FM7/FM2023 field order (dash at 232) |
| 331 | `dash_fm2023` | Official field order including tire wear + track ordinal; 331-byte size is community-reported and not yet confirmed by a live capture |
| 324 | `dash_horizon` | Community-documented 12-byte pad + dash at 244 + trailing byte; **unverified here** |
| other | `unknown` | Rejected as invalid; never parsed as another layout |

No live Data Out capture has been performed in this environment. Synthetic
packets exercise the parser only; they are not game evidence.

## Signals and units

`tools/telemetry.py` parses the complete Sled and Dash field sets: speed,
engine RPM, gear, throttle/brake inputs, steering, wheel speeds, acceleration,
velocity, yaw/pitch/roll and angular velocity, tire slip ratio/angle/combined
slip, suspension travel (normalized and meters), positions, lap times, tire
temperatures/wear, power, torque, boost, fuel, distance, and identifiers.

Unit confidence is explicit per field:

- **Official semantics** from the support article: normalized suspension travel
  (0..1), tire slip ratios/angles/combined slip (0 = full grip; |ratio| > 1
  loss of grip), wheel rotation speed (rad/s comment), suspension travel
  meters, CarOrdinal/CarClass/CarPerformanceIndex/DrivetrainType/NumCylinders,
  LapNumber, inputs (U8/S8).
- **Community-documented, not stated in the official page:** Speed m/s, Power
  W, Torque N·m, acceleration/velocity/position/angular units, DistanceTraveled
  m, lap times seconds, tire temperature (community Fahrenheit), boost/fuel.
  These are marked `community_unverified` and are not silently treated as
  verified game values. Tire temperature is kept raw with no conversion.
- **Unitless/raw:** surface rumble, tire wear, steering/input raw ranges.

Derived metrics (`max_speed_kmh`, launch 0–100 km/h, braking 100–0 distance and
time, peak wheelspin slip ratio, gear transition count, best/last lap, lap
count, max lateral acceleration, max yaw rate, max suspension travel, raw tire
temperature) are emitted with `available`, `value`, `unit`, `source`,
`unit_status`, and a note. Unavailable metrics have `available: false` and
`value: null`; they are never fabricated. Speed is converted to km/h only in
derived summaries; raw capture stays in source units.

## Validation and session integrity

- Unknown sizes and invalid values (non-finite floats, out-of-range
  CarClass/PI/DrivetrainType/IsRaceOn, negative Speed, invalid Gear) mark a
  packet invalid; non-finite fields are omitted from parsed values.
- Uint32 `TimestampMS` wraparound is unwrapped across the 2^32 boundary.
- Non-monotonic and duplicate timestamps, gaps above a configurable threshold
  (default 500 ms), missing race-on samples, invalid packets, and empty sessions
  set explicit completeness flags; time-derived metrics are disabled when
  timestamps are inconsistent.
- Raw packets can be preserved with `tools/capture_data_out.py --raw-out`
  using a length-prefixed `VRRAW1` file with receive timestamps and sequence
  numbers; `tools/telemetry.py` reads raw or CSV captures.
- `tools/telemetry.py summarize <capture> --out summary.json` writes a
  schema-validated `telemetry_session` summary.
- `tools/benchmark.py link-check --record <benchmark.json> --telemetry <summary.json>`
  validates that a telemetry-derived benchmark record references a complete
  session whose matching derived metric is available; community unit status is
  reported as a warning. Manual/synthetic sources are linked informationally.
- Not all signals are exposed by every layout or game: missing fields are
  reported in `signals.unavailable` with a reason.

## Limitations

- Packet size 331 for FM2023 and the 324-byte Horizon layout need live capture
  confirmation before release-level claims.
- FM 232-byte Sled has no Speed/Power/Dash block; only Sled signals are parsed
  from it.
- Telemetry does not expose vehicle mass, weight distribution, wheelbase, gear
  ratios, spring/ARB/damper/alignment values, tire pressure, compound, or tuning
  ranges; these require manual garage inspection or verified data.
- Timestamp-based metrics assume game clock and telemetry Speed units are
  correct; unit confirmation is required before independent validation.
