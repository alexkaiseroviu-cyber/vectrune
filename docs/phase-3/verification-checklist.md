# Phase 3 — Verification checklist and second-person sample

Evidence class: process. No record has been independently verified.

## Per-vehicle capture (stock, no upgrades)

1. Note game build / version string.
2. Garage: displayed weight, power (and unit), drivetrain, PI, class label.
3. Data Out (Car Dash): Power (W), Torque (N·m), CarOrdinal, CarClass, CarPerformanceIndex, EngineMaxRpm.
4. If exposed: front weight %, wheelbase, tire size, gear count, ratios, final drive.
5. Do not invent missing fields.
6. Write a new provenance entry. Promote a field only when a second check is recorded.
7. Store notes or CSV under `data/capture/` with date and build.

## Promotion rule

`community_unverified` → higher status only when:

- a second-check note exists, and
- the observed value is written into the JSON, and
- `tools/validate_data.py` still passes in dev mode.

Ship mode stays blocked until status is a shippable verified class.

## Second-person sample (roadmap requirement)

Random sample of five from the current pilot. Status: **pending**.  
No second person has confirmed these against the game in this environment.

| vehicle_id | Reviewer | Date | Result |
|---|---|---|---|
| 2020-chevrolet-corvette-stingray-coupe | — | — | pending |
| 2018-honda-civic-type-r | — | — | pending |
| 2022-mazda-mx-5-miata-rf | — | — | pending |
| 2022-acura-nsx-type-s | — | — | pending |
| 2023-porsche-911-turbo-s | — | — | pending |

Independent verification is **not claimed**.
