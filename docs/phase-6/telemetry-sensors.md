# Vectrune — Forza Motorsport (2023) Telemetry Sensors

Investigation of official and community-documented Data Out telemetry.  
No live captures have been performed. All field availability and units must be confirmed against an actual session before use in verified records.

## Official source

- Forza Motorsport “Data Out” Documentation  
  https://support.forzamotorsport.net/hc/en-us/articles/21742934024211-Forza-Motorsport-Data-Out-Documentation  
  (carries forward the FM7 format; localhost 127.0.0.1 is newly supported in 2023)

## How it works

- One-way UDP, ~60 packets per second
- Configured under Settings → Gameplay & HUD → UDP Race Telemetry
- Settings: Data Out (On/Off), IP address, port, packet format
- Formats: **Sled** (motion) and **Dash** (Sled + dashboard extras)
- Data is sent only while on track (not in menus)
- FM2023 Dash packet is larger than FM7 Dash (community: 331 bytes vs 311 bytes) because it adds tire wear and track ordinal

## Packet families (community-confirmed sizes)

| Format | Size | Notes |
|---|---|---|
| Sled | 232 B | Motion + basic car state (FM7 / FM2023) |
| Dash (FM7) | 311 B | Sled + speed, power, torque, tire temps, laps, etc. |
| Dash (FM2023) | 331 B | FM7 Dash + tire wear ×4 + track ordinal |
| Horizon Dash | 324 B | Different layout; not used for FM2023 |

## Key sensors relevant to Vectrune stock verification

These appear in the Dash format and can help second-check pilot vehicles:

| Field | Type | Unit / range (as documented) | Use for Vectrune |
|---|---|---|---|
| Power | F32 | watts | Cross-check `stock.power_w` |
| Torque | F32 | N·m | Fill `torque_nm` if stable under load |
| EngineMaxRpm | F32 | rpm | Cross-check redline |
| CurrentEngineRpm | F32 | rpm | Live only |
| Speed | F32 | m/s | Live only |
| CarOrdinal | S32 | unique car ID | Match vehicle identity |
| CarClass | S32 | 0–7 | Cross-check `car_class` |
| CarPerformanceIndex | S32 | 100–999 | Cross-check `performance_index` |
| NormalizedSuspensionTravel* | F32 | 0 = max stretch, 1 = max compression | Suspension baseline observation |
| SuspensionTravelMeters* | F32 | meters | Ride-height related observation |
| TireTemp* | F32 | Fahrenheit (community) | Live only; not a stock spec |
| TireSlipRatio* | F32 | 0 = full grip | Live only |
| Gear | (in Dash) | — | Live only |
| Boost | F32 | PSI | Live only |
| Fuel | F32 | — | Live only |

## Fields not present in Data Out

Data Out does **not** directly expose:
- Vehicle mass / weight
- Front weight percentage
- Wheelbase
- Gear ratios or final drive
- Spring rates, ARB stiffness, damper settings, or alignment values
- Tire pressure or compound

These still require manual garage inspection or other sources.

## Recommended capture setup for the 6 pilot cars

1. Enable Data Out, set IP to 127.0.0.1 (or host IP), choose any free port, select **Car Dash**.
2. Use a simple UDP listener (e.g. the community tools below) or a short Python script that dumps the first N packets to CSV.
3. Drive each stock car for a few seconds on a flat surface so Power / Torque / PI / Class stabilize.
4. Record the observed Power (W), Torque (N·m), CarPerformanceIndex, CarClass, and CarOrdinal.
5. Compare against the pilot JSON values. Update provenance only when they match or a clear correction is observed.
6. Store raw captures under `data/capture/` with game version and date.

## Community tools (for reference only)

- https://github.com/geeooff/forza-data-web  
- https://github.com/richstokes/Forza-data-tools  
- https://github.com/0x20F/forza-telemetry  

These implement the packet layouts; they are not official and must not be treated as verified sources of vehicle specs.

## Vectrune status

- Telemetry sensors investigated and documented.  
- No live Data Out capture has been run.  
- No pilot fields have been promoted.  
- Weight, front weight %, and most tuning ranges remain unavailable from telemetry and still require manual checks.
