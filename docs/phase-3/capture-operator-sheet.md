# Capture operator sheet — FM2023 pilot

You do this. The repo cannot.

## Setup
1. Forza Motorsport (2023), stock car, no upgrades.
2. Settings → Gameplay & HUD → Data Out = On.
3. IP = the machine running the script. Port = 5300. Format = Car Dash.
4. Run: `python3 tools/capture_data_out.py --port 5300 --out data/capture/session.csv`

## For each of the six cars
1. Note the game build.
2. From the garage, write PI, class, power, weight, drivetrain into `data/capture/records/<vehicle_id>.json`.
3. Drive long enough for a clean Data Out stream. Summarize median power/torque into the same record.
4. Leave any unread field null. Do not estimate.
5. A second person confirms a sample of five and sets `second_check.result` to `confirmed`.

## Then
```bash
python3 tools/validate_capture_record.py data/capture/records/<vehicle_id>.json
```
A pass means the record is complete enough to review. It does not write verified status.

Cars:
- 2020-chevrolet-corvette-stingray-coupe
- 2022-acura-nsx-type-s
- 2018-honda-civic-type-r
- 2022-mazda-mx-5-miata-rf
- 2021-bmw-m4-competition-coup
- 2023-porsche-911-turbo-s
