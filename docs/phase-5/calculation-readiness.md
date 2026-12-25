# Calculation readiness

Classifications: Experimental, Data-limited, Heuristic, Empirically evaluated, Independently verified, Release eligible.

None are Empirically evaluated, Independently verified, or Release eligible.
No in-game session was run for this assessment.

| Calculation | Class | Inputs used | Missing | Failure mode |
|---|---|---|---|---|
| Tire pressure | Heuristic | weight, objective | measured pressures, compound | Flat starting psi |
| Springs | Heuristic | weight | front %, spring range | Equal front/rear |
| ARB | Heuristic | drivetrain | game min/max/step | Abstract scale |
| Alignment | Heuristic | none vehicle-specific | toe, caster, ranges | Same camber for every car |
| Damping | Heuristic | none | damper range | Fixed bump/rebound |
| Aero | Heuristic | none | aero availability | Always 50/50 |
| Differential | Heuristic | drivetrain, objective | lock range | Objective bias only |
| Brake bias | Data-limited | none | brake system | Fixed 55% front |
| Static axle loads | Data-limited | weight | front % | Unsupported without front % |
| Gearing | Missing | — | ratios, diameter, final drive | Unsupported |
| Ride height | Missing | — | range | Unsupported |
| Baseline ABI | Experimental | build, calibration placeholder | verified ranges | Normalized shares, not game settings |

## Upgrade integrity

`Engine::resolve_configuration` records installed upgrades and unknown effects.
The heuristic functions in `calculations.cpp` take a `Vehicle` and do not read the installed-upgrade list.
A modified car is therefore not distinguished from stock by those heuristics.
That is a known limitation, not a silent stock assumption inside the catalog snapshot.

## Promotion rule

A calculation becomes Release eligible only when:
- required inputs exist on a verified vehicle record, and
- output stays inside a verified game range, and
- at least one `ValidationRecord` shows the intended behavior with other variables held, and
- a second check is recorded.

No calculation meets that bar.
