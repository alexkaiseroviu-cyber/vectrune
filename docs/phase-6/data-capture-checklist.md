# Vectrune — In-Game Data Capture Checklist

Goal: second-check the 6 community-unverified FM2023 pilot vehicles so individual fields can be promoted from `community_unverified` / low confidence to `verified_in_game` or `observed_unchecked`.

No field is promoted without an explicit second-check record. No fabricated values.

## Vehicles

| vehicle_id | Make / Model | Year | Current PI | Drivetrain | Stock weight_kg | Stock power_w |
|---|---|---|---|---|---|---|
| 2020-chevrolet-corvette-stingray-coupe | Chevrolet Corvette Stingray Coupe | 2020 | 678 | RWD | 1623 | 369000 |
| 2022-acura-nsx-type-s | Acura NSX Type S | 2022 | 737 | AWD | 1770 | 447000 |
| 2018-honda-civic-type-r | Honda Civic Type R | 2018 | 571 | FWD | 1414 | 228000 |
| 2022-mazda-mx-5-miata-rf | Mazda MX-5 Miata RF | 2022 | 392 | RWD | 1112 | 135000 |
| 2021-bmw-m4-competition-coup | BMW M4 Competition | 2021 | 641 | RWD | 1725 | 375000 |
| 2023-porsche-911-turbo-s | Porsche 911 Turbo S | 2023 | 789 | AWD | 1565 | 478000 |

## Required capture method

1. **Data Out (preferred)**  
   Enable Forza Motorsport (2023) Data Out. Record a short telemetry sample for each car in stock form on a flat surface. Capture at least:
   - Vehicle mass / weight
   - Power (if exposed)
   - Drivetrain
   - Performance Index
   - Any gear / final-drive values that appear

2. **Manual garage check (required supplement)**  
   Open each car in the garage (stock, no upgrades). Note:
   - Exact displayed weight
   - Exact displayed power (and unit)
   - Drivetrain
   - Performance Index
   - Car class label (map to numeric `car_class` only after confirming the index table)
   - Any visible front weight percentage, wheelbase, or ride height baseline

3. **Record the check**  
   For every field that matches or is corrected:
   - Update the field’s `provenance` with a new entry
   - Set `verification_status` to `verified_in_game` (if Data Out + garage agree) or `observed_unchecked` (garage only)
   - Set `second_check` to a short note containing date, method, and game build/version
   - Raise `confidence` only when two independent observations agree
   - Increment `revision`

## Fields to second-check (priority order)

**Must capture (already present, currently community_unverified):**
- `stock.weight_kg`
- `stock.power_w`
- `drivetrain`
- `performance_index`
- `car_class` (numeric index + label)

**High value if Data Out or garage exposes them:**
- `stock.front_weight_pct`
- `torque_nm`
- `redline_rpm`
- `wheelbase_m`
- `displacement_l`
- `aspiration`
- `engine_type`

**Do not invent:**
- Gear ratios, tire diameter, spring ranges, ARB ranges, or any tuning parameter ranges unless directly observed and recorded with provenance.

## Validation record (after capture)

Once a car has second-checked stock values, create a `ValidationRecord` only for actual driving sessions:

- `game_id`: FM2023
- `game_version`: exact build string from the game
- `vehicle_id`: matching pilot id
- `vehicle_mass_kg` / `drivetrain` / `performance_index`: from the verified fields
- `track_or_location`, `weather_and_surface`, `driving_assists`, `controller_configuration`
- `baseline_results` / `generated_results` only from real measurements
- `verification`: `verified_in_game` or `observed_unchecked`
- No estimated lap-time gains or accuracy scores

## Promotion rule

A field moves from `community_unverified` → higher status only when:
1. A second-check note is present, and
2. The observed value is written into the JSON with updated provenance, and
3. The dataset is re-validated against `data/schema/vehicle.schema.json`.

Until then all pilot fields remain low-confidence community data.

## Next action

Capture the six cars in stock form using Data Out + garage notes. Drop the raw notes or telemetry excerpts into `data/capture/` (create the folder) and update the corresponding vehicle JSON files. Do not promote any field without the second-check record.
