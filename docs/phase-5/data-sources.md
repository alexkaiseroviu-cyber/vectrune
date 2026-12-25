# Phase 5 Data Sources

## Investigated sources

| Source | Origin | Reliability | Completeness | Reuse | Status |
|---|---|---|---|---|---|
| AmiralPatate/FM23Data (modelexport.csv) | Community compilation (Kudos Prime, Fandom, ManteoMax spreadsheet, manual entry) | Low–medium; author notes unit-rounding may off-by-one | High for identity, mass, power, torque, drivetrain, PI | Public GitHub | Imported as community_unverified pilot |
| Official Forza Support (Data Out docs) | Turn 10 / Microsoft | High for packet layout | Telemetry structure only; no vehicle catalog | Public documentation | Referenced; not used for vehicle values |
| Forza Fandom / community spreadsheets | Wiki and user sheets | Variable | Partial | Mixed | Not bulk-imported |
| In-game observation / Data Out capture | Direct measurement | Highest | Requires player sessions | N/A | Not available in this environment |

## Decision

No official vehicle specification database was located. The only computer-readable public source with mass/power/torque is the community FM23Data CSV. A 6-vehicle pilot was imported under strict `community_unverified` / `community_submission` provenance. None of these records are promoted to verified.

FH6 remains unsupported; no stable verified FH6 vehicle catalog was confirmed.

## Pilot vehicles (source-reported only)

- 2020 Chevrolet Corvette Stingray Coupe (RWD)
- 2022 Acura NSX Type S (AWD)
- 2018 Honda Civic Type R (FWD)
- 2022 Mazda MX-5 Miata RF (RWD)
- 2021 BMW M4 Competition (RWD)
- 2023 Porsche 911 Turbo S (AWD)

Fields present: identity, PI, drivetrain, mass, power.  
Fields unknown / missing: front weight distribution, gear ratios, tire sizes, upgrade effects, tuning ranges, car_class index.
