# Phase 3 — Calculation readiness matrix

Grounded in the six pilot records. Each has identity, PI, drivetrain, `stock.weight_kg`, and `stock.power_w` only. All are community_unverified.

| Calculation | Support today | Required missing fields | Calibration needed |
|---|---|---|---|
| Tire pressure heuristic | Estimated / low if weight present | Objective-specific measured pressures | In-game pressure checks |
| Spring rate heuristic | Estimated / low if weight + front % | `front_weight_pct` on all pilot cars | Ride-height / spring range |
| ARB heuristic | Estimated / low from drivetrain | Game ARB min/max/step | In-game ARB limits |
| Alignment heuristic | Estimated / low, not vehicle-specific | Alignment ranges | Garage alignment limits |
| Damping heuristic | Estimated / low | Damper ranges | In-game damper limits |
| Aero heuristic | Estimated / low | Aero availability and ranges | In-game aero limits |
| Differential heuristic | Estimated / low from drivetrain + objective | Diff lock ranges | In-game diff limits |
| Static axle loads | Partial / unsupported | `front_weight_pct` | Weight distribution check |
| Brake bias | Partial / unsupported | Brake system data | In-game bias range |
| Gearing | Unsupported | Gear ratios, tire diameter, final drive | Garage gearing screen |
| Baseline tune (ABI) | Structure only | Verified ranges + calibration records | P5 exit evidence |

## Rules already enforced

- Missing required inputs return `unsupported` or `partial`, not invented defaults.
- Heuristic outputs stay `Support::estimated` and `Confidence::low`.
- Ship mode rejects the pilot (`SHIP-001`).

## Not claimed

No calculation is a validated or optimal tune.
