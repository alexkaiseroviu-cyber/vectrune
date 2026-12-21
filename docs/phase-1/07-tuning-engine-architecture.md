# 07 — Tuning Engine Architecture

## Recommendation
A **deterministic C++17 core library** with a **C ABI**, containing all calculation logic, and thin platform layers (SwiftUI on iOS; Kotlin/Compose on Android later) that call the core. The core has no UI, network, or platform dependencies. Reasons and tradeoffs are in `09-mobile-technology-evaluation.md`.

Tradeoffs considered:

| Option | Pros | Cons |
|---|---|---|
| C++17 core + C ABI | Deterministic, testable, shareable across iOS/Android/desktop, fast | Build complexity; careful memory and ABI management |
| Swift-only core | Single language on iOS; simple tooling | Not shareable to Android without a rewrite |
| Rust core | Memory safety; good FFI | Team familiarity and existing project code are in C++/Swift; adds a toolchain |
| Python core on device | Fast prototyping | Not practical on device; determinism and packaging are harder |
| Cloud calculation service | Easy updates | Breaks offline requirement; adds privacy and cost burden |

The core is recommended in C++17. The language choice is a recommendation, not a decision, until the P4 spike confirms build and test cost on iOS.

## Architecture diagram

```mermaid
flowchart LR
  subgraph App["Platform apps (SwiftUI; Compose later)"]
    UI[Garage, build input, tune editor, library, diagnosis screens]
    AST[Assistant UI]
  end
  subgraph Core["Vectrune core (C++17, no UI, no network)"]
    API[C ABI facade]
    VAL[Input validation and capability checks]
    UNIT[Units and conversions]
    BASE[Baseline tune model]
    ADJ[Tune adjustment and balance mapping]
    GEAR[Gearing calculator]
    DIAG[Handling diagnosis]
    SCORE[Scoring and comparison]
    OPT[Optimization search - P3]
    EXPL[Explanation builder]
    PROV[Provenance and confidence]
    TEL[Telemetry parser - Data Out]
  end
  subgraph Data["Versioned data package (signed later)"]
    VEH[Vehicles and upgrades]
    RNG[Game-specific parameter ranges]
    RULE[Upgrade-to-control rules]
    CAL[Calibration tables with test IDs]
  end
  UI --> API
  AST -. "calls validated APIs only" .-> API
  API --> VAL --> BASE
  API --> ADJ
  API --> GEAR
  API --> DIAG
  API --> SCORE
  API --> OPT
  API --> TEL
  VAL --> RULE
  BASE --> VEH
  BASE --> CAL
  VAL --> RNG
  BASE --> EXPL
  EXPL --> PROV
  DIAG --> EXPL
  UNIT --> BASE
  UNIT --> GEAR
```

The assistant reaches the core only through the same validated API as the UI. It cannot write parameter values except through `VAL`.

## Module boundaries

| Module | Responsibility | Inputs | Outputs | Independently testable |
|---|---|---|---|---|
| Units | Conversion and display precision | Value, unit | Value in SI, display string | Yes |
| Validation | Schema, capability, range, and rule checks | Build, tune, data version | Pass, or list of violations with rule IDs | Yes |
| Baseline model | Produces the starting tune for a discipline | Validated build, discipline, data | Tune values with reasons | Yes |
| Adjustment | Maps balance controls to underlying settings | Tune, control change | New tune, change log | Yes |
| Gearing | Ratio computation from power band and speed target | Power curve, tire radii, final drive target | Ratios, speed-per-gear table | Yes |
| Diagnosis | Symptom to ranked change list | Symptom, phase, tune, optional telemetry | Ranked changes with reasons | Yes |
| Scoring | Comparison of two results | Test log, protocol | Scores with uncertainty | Yes |
| Optimization | Search under constraints | Objective, bounds, evaluator | Candidates with confidence | Yes (P3) |
| Explanation | Text and source tags for each value | Module output, provenance | Explanation records | Yes |
| Provenance | Attaches and checks source and confidence | Data record | Provenance view | Yes |
| Telemetry | Parses Data Out packets | Raw UDP bytes | Typed frames | Yes, with captured fixtures |

## Method selection by module

| Need | Recommended method | Why | Evidence class of the method |
|---|---|---|---|
| Balance structure | Rule-based structural model using roll-stiffness distribution, weight distribution, and spring/ARB ratios | Textbook relations, interpretable | [PE] structure; [EA] calibration |
| Unknown slider scales | Empirical calibration from range probing | Forza's scales are unverified | [EX] once measured |
| Gearing | Closed-form arithmetic from power band and tire radii | Exact given inputs | [PE] |
| Diagnosis | Rule tables keyed by symptom and phase, with community-derived priors marked as such | Explainable | [CO] priors; [EA] until tested |
| Lap time or handling estimates | Calibrated low-order model; no claim beyond its test data | Honest scope | [EA] |
| Optimization | Constrained search (for example, coordinate search with bounds) only after objectives are validated | Avoids optimizing an unvalidated proxy | [UH] until P11 |
| Multi-objective trade-off | Pareto front over validated objectives | Makes tradeoffs visible | [UH] |
| Assistant | Language model that calls validated APIs and explains results | Never a numeric source | [PE] design rule |

## Definitions

- **Baseline tune generation**: produces a complete starting tune for a validated build and discipline, from the structural model and calibrated tables. Output is a starting point, not an optimum.
- **Tune adjustment**: changes one balance control or one value and reports the effect on the underlying settings. It is deterministic and reversible.
- **Tune optimization**: searches for a tune that maximizes a validated objective under constraints. Requires a measured objective. Not in v1.
- **Handling diagnosis**: maps a described or measured symptom, in a given phase of a corner, to ranked changes. It does not measure the car. It proposes tests.
- **Experimental calibration**: fits unknown constants from in-game test data, records the data and fit quality, and attaches the calibration to a game version.

## Determinism rules
- No floating-point reordering across platforms: use fixed evaluation order and explicit rounding at output.
- No system clock, random number, or locale in calculation paths.
- All numeric outputs rounded to the game's displayed precision, with the rounding rule recorded.
- A golden-file test set per game version guards against accidental changes.

## Versioning
- `engine_version` (semantic) and `model_version` (calibration set) are recorded with every tune output.
- Changing a calibration table requires a new model version and a migration note for saved tunes.

## Explainability contract
Every output value is returned as a record with: value, unit, game setting name, reason text, rule or model IDs, data record IDs, provenance status, and confidence. The UI renders this record; it never generates its own explanation text.
