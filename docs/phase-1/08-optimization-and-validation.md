# 08 — Optimization and Validation Strategy

## What can be estimated computationally vs. what needs the game
| Objective | Computable offline? | Needs in-game testing? | Notes |
|---|---|---|---|
| Balance (steady-state understeer/oversteer tendency) | Partly (structural model) | Yes | Structure is [PE]; Forza's scales are unknown |
| Gearing (acceleration vs top speed) | Yes, given power curve and tire radii | Yes, for the power curve | Closed-form given inputs |
| Braking balance | Partly | Yes | Depends on tire and brake models |
| Cornering speed | No reliable estimate yet | Yes | Requires measured tire behavior |
| Top speed | Partly (gearing and drag) | Yes | Drag coefficient unknown |
| Lap time | No | Yes | Requires route data and driver |
| Stability and consistency | No | Yes | Repeated runs needed |
| Driver preference | No | Yes (subjective) | Must be recorded separately |

Rule: an objective is only used for optimization if its in-game measurement method is validated first (Phase 11).

## Optimization approach (Phase 13, conditional)
1. Define the objective from measured metrics (for example, lap time on a fixed route, or cornering exit speed).
2. Define constraints from verified ranges (per game and control) and from build rules.
3. Search: start with coordinate search over bounded parameters; add multi-objective Pareto methods only when two validated objectives exist.
4. Evaluate candidates in-game with the benchmark protocol. The search is a proposal generator, not a judge.
5. Report the improvement with uncertainty. If the confidence interval includes zero, the candidate is not reported as better.

## Parameter sensitivity analysis
- Done per game in P5, using the structural model: vary each parameter across its verified range and record output change.
- Parameters with negligible effect are removed from the search space.
- Sensitivity from the model is an [CE] estimate until confirmed by in-game tests.

## Validation framework (12 categories)

| # | Category | What it checks | Tooling (planned) | Gate |
|---|---|---|---|---|
| 1 | Mathematical correctness | Formulas match references (for example, roll stiffness from spring rate and track width) | Unit tests with hand-computed cases from [R25] | Every formula has at least one test |
| 2 | Unit tests | Each module in isolation | C++ test framework (see `16`) | 100% of public functions covered by at least one test |
| 3 | Integration tests | Build → validation → baseline → explanation | Test harness through the C ABI | Full pipeline passes on golden fixtures |
| 4 | Parameter boundary tests | Values at min, max, and just outside range | Generated from range table | Out-of-range values are rejected |
| 5 | Game-specific constraint tests | Upgrade-to-control rules per game | Data-driven tests | Each rule has a test naming its source |
| 6 | Regression tests | Output unchanged across commits unless the model version changed | Golden files per game version | Any diff requires a model-version bump |
| 7 | Vehicle data integrity | Schema, provenance completeness, duplicate IDs, impossible values (for example, negative mass) | Validator run on every data build | Build fails on any error |
| 8 | Benchmark tests | Engine speed on target devices | Timing harness | Baseline under 100 ms (NFR-04) |
| 9 | Repeatability | Same input → same output, many runs, many platforms | Repeat harness | 100% identical bytes |
| 10 | Real-game empirical validation | In-game results match predicted changes | Test protocol in `11` | Recorded with methodology; failures recorded |
| 11 | Tune comparison tests | Score and diff logic correct | Known-answer fixtures | Diff exactly matches stored values |
| 12 | Performance tests | Memory and responsiveness on device | Instruments (iOS) | No leaks; scroll and input under budget |

## Real-game validation protocol (summary; full protocol in `11`)
1. Fix the car, upgrades, tires, track, weather, assists, and driver inputs.
2. Run a baseline on a fixed route, at least three times. Record lap time, Data Out channels (where available), and subjective notes.
3. Apply one change from the tune. Repeat three times.
4. Compare. Report mean, standard deviation, and 95% interval. Do not call a change an improvement unless the interval excludes zero.

## Telemetry-based validation
- FH6 Data Out is documented as a fixed 324-byte packet [R7]. Parser tests use captured packets, not synthetic ones only.
- Packet capture is performed by the team on owned copies of the game, and the captured fixtures are stored with their game version.
- Fields used for validation: speed, tire slip angle, combined slip, suspension travel, throttle, brake, steering, lap time.
- Data Out sends only while driving [R7]; tests must account for pauses and menus.

## Acceptance for "validated"
A claim that a tune or a change improves a metric is labeled **validated** only when:
- the protocol was followed,
- at least three repeats per arm were recorded,
- the report includes uncertainty and the raw data,
- the game version is recorded.

Otherwise it is labeled **hypothesis** or **observation**.
