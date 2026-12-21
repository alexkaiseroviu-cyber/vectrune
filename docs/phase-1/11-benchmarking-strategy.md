# 11 — Benchmarking Strategy (Competitive Performance Benchmark)

Status: **protocol only.** No benchmark has been run. Nothing in this document is a result.

## Goal
Measure, under matched conditions, whether a Vectrune tune outperforms a ForzaTune Pro tune on objective metrics, and report the result with its uncertainty, whichever way it goes.

## What is measured

| Metric | Type | How measured | Where |
|---|---|---|---|
| Tune generation time | Objective | Stopwatch from input completion to output on the same device | App, both tools (manual for ForzaTune Pro) |
| Input steps and time | Objective | Count of fields and taps; time to complete a fixed build | Both tools |
| Tune validity | Objective | Share of generated values accepted by the game without error | In-game |
| Lap time on a fixed route | Objective | Game timer, Data Out `LastLap`/`BestLap` where available | In-game |
| Braking distance on a fixed marker | Objective | Telemetry or camera-marker measurement | In-game |
| Cornering speed at a fixed corner | Objective | Telemetry `Speed` at apex marker | In-game |
| Stability (slip angle and combined slip peaks) | Objective | Data Out `TireSlipAngle*`, `TireCombinedSlip*` | In-game with telemetry |
| Consistency | Objective | Standard deviation across repeats | In-game |
| Explanation coverage | Objective | Share of values with a reason (app-only) | App |
| Diagnostic quality | Mixed | Expert rating against a fixed symptom set | Expert panel |
| Driver satisfaction | Subjective | Scale (1–7) after each run, pre-registered questions | Driver |
| Usability | Mixed | Task success and time for fixed tasks | Testers |

## Fair-comparison design

### Matched conditions (all must match across arms)
- Game and game version (build label recorded).
- Car, upgrades, tire compound and size (front and rear), drivetrain, and assists.
- Track, direction, time of day, weather, and starting position.
- Driver (same person for all runs in a block), input device (wheel or gamepad; recorded).
- Route definition and start procedure.

### Controls
- **Blinding**: the driver does not know which tune is under test. Tune values are copied by a second person.
- **Order**: randomized (ABBA or ABBA-like blocks) to reduce drift.
- **Warm-up**: fixed number of laps before timed runs.
- **Tune copy**: both tools' outputs are entered by the same procedure (copy numbers into the in-game menu; screenshot the menu after entry to prove the values).

### Repeats and sample size
- At least 3 repeats per arm per car per route. Recommended 5 for lap-time metrics.
- Report mean, standard deviation, and 95% confidence interval (t-distribution for small n, or bootstrap).
- Compare arms with a paired design (same car and route, alternating blocks). Report effect size and interval.
- Do not claim superiority if the interval for the difference includes zero.

### Scope limits
- Start with 1 game (FM2023 or FH6, chosen in P3), 1 discipline (road/track), 3–5 cars, 2–3 tracks.
- Extend to other disciplines only after the first comparison is published.

## Measurement uncertainty
- Record game timer resolution and telemetry sampling rate (Data Out is sent at the game frame rate [R7]).
- Report the measurement error of each metric, estimated by repeated measurement of a fixed replay or a control car.
- Include a "control" tune (the game's default setup) in every block to detect drift in conditions.

## Subjective vs. objective
- Objective metrics are primary. Subjective ratings are secondary and reported separately.
- Subjective questions are fixed in advance and recorded before the runs.
- Subjective results are never used to override a non-significant objective result.

## Ethics, licensing, and terms
- ForzaTune Pro is used only as a customer would use it: a purchased or trial copy, used normally. No reverse engineering, scraping, or modification of the app.
- The benchmark does not automate the game. All inputs are manual.
- Results publish the methodology, the raw data, and the tool versions tested.

## Pre-registration
Before the first run, the team writes down: metrics, sample size, route definitions, analysis method, and the threshold for calling a difference meaningful. The document is dated and stored in the repository.

## Reporting template
1. Methodology and version of both tools.
2. Conditions table (matched fields).
3. Per-run data table.
4. Summary with mean, SD, CI, effect size.
5. Limitations and failed runs.
6. Conclusion limited to what the data show.
