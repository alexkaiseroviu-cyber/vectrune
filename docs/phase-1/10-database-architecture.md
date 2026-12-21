# 10 — Database and Data Architecture

## Principle
The app ships a **versioned, read-only reference data package** (vehicles, upgrades, ranges, rules, calibrations) and keeps **user data** (garage, tunes, test logs) in a separate local store. Reference data is never edited on the device.

## Data layers

| Layer | Contents | Format | Mutability | Shipped with app |
|---|---|---|---|---|
| Reference: games | Game IDs, versions, Data Out format per game | JSON | Versioned releases | Yes |
| Reference: vehicles | Vehicle records per game with provenance | JSON (one file per game and chunk) | Versioned releases | Yes (pilot subset first) |
| Reference: upgrades and rules | Part-to-control unlock rules, per game | JSON with rule IDs | Versioned | Yes |
| Reference: ranges | Min, max, step, unit, per game and control | JSON | Versioned | Yes |
| Reference: calibrations | Calibration tables with test-data IDs | JSON | Versioned, tied to model version | Yes |
| User: garage | Owned vehicles and their builds | SQLite | Read-write | No (generated) |
| User: tunes | Tune versions, notes, tags | SQLite | Read-write | No |
| User: test logs | Run data, protocol IDs, telemetry references | SQLite + files for raw captures | Append-only | No |
| User: exports | Tune files in the open format | JSON | Written on export | No |

SQLite is the recommended local store (see `16`). Raw telemetry captures are stored as files referenced from the log table.

## Entity model (reference data)

```mermaid
erDiagram
  GAME ||--o{ VEHICLE : contains
  GAME ||--o{ RANGE : defines
  GAME ||--o{ RULE : defines
  VEHICLE ||--o{ PROVENANCE : has
  VEHICLE }o--o{ UPGRADE : "can take"
  UPGRADE ||--o{ RULE : "unlocks via"
  RULE }o--|| CONTROL : unlocks
  RANGE }o--|| CONTROL : bounds
  CALIBRATION }o--|| GAME : "valid for"
```

## Vehicle record (logical fields)

| Field | Type | Required | Notes |
|---|---|---|---|
| `vehicle_id` | string | yes | Stable app ID, not the game's ID |
| `game_id` | string | yes | |
| `game_ordinal` | integer | when known | Data Out `CarOrdinal` for FH6 [R7] |
| `make`, `model`, `model_year`, `country` | string / int | yes | |
| `class` | enum D..X | yes | Data Out `CarClass` 0–7 [R7] |
| `performance_index` | int 100–999 | yes | Data Out `CarPerformanceIndex` [R7] |
| `drivetrain` | enum FWD/RWD/AWD | yes | Data Out `DrivetrainType` [R7] |
| `cylinders` | int | when known | |
| `stock` | object (power, torque, weight, front weight %, tire sizes per axle, track width, wheelbase) | per field | Each field carries provenance |
| `upgrade_availability` | list of upgrade IDs | yes | |
| `provenance` | array of provenance records (see `17`) | yes, one per verified field | |
| `revision` | integer | yes | Increments on any change |
| `notes` | string | no | Known limitations |

Rule: a field with no provenance record is null, not zero or a guess.

## Versioning and migration
- Data packages use semantic versions. Each record has a revision.
- User tunes store the `data_package_version` and `model_version` they were generated with.
- On load, a tune generated with an older model is kept, labeled, and offered for regeneration. It is never silently rewritten.
- Export format version is separate from the database schema version. Import of an older export runs a tested migration; unknown newer versions are refused with a clear message (no partial import).

## Update delivery (proposal, not decided)
- Packages are downloaded when online; the app works without them using the last installed package.
- Packages are signed; the app verifies signature before use. Key management is a P15 task.
- Update notes list changed records and reasons.

## Backup and restore
- Tune export includes tune versions, notes, and the data and model versions used.
- Restore on a new device must reproduce the same tune values. Tested with 100 random tunes (P8).

## Storage and privacy
- User data stays on device. No account is needed.
- Export files are user-controlled. Telemetry captures are not uploaded by default.

## Known gaps
- Exact storage size of the full data set is unknown until the data pilot (P3).
- Whether shared or imported FH6 tunes can be represented in the open format is unknown; FH6 locks shared tunes to the creator [R20].
