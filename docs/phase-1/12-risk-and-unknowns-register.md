# 12 — Risk and Unknowns Register

Scale: Likelihood (L) and Impact (I) rated Low / Medium / High. Status: Open, Mitigating, Closed.

## Risks

| ID | Risk | L | I | Mitigation | Owner | Status |
|---|---|---|---|---|---|---|
| RK-01 | Name conflicts with an existing trademark (Vectrune not cleared) | M | H | Full clearance before spend (P0) | Project lead | Open |
| RK-02 | Vehicle data reuse without permission (ManteoMax sheets) | M | H | Written permission before any import; no import until granted | Project lead | Open |
| RK-03 | Game publisher objects to tools that read Data Out or derive tuning values | M | H | Use only the documented Data Out feed; no memory reading; review terms; legal review | Project lead | Open |
| RK-04 | Data Out port conflict (official says avoid 5200–5300; third-party tools use 5300) | H | M | Let user choose port; warn if in avoid range; verify with a live capture | Engine lead | Open |
| RK-05 | Packet size or field layout differs across games or builds | M | H | Per-game fixtures; size detection; reject unknown sizes with a clear error | Engine lead | Open |
| RK-06 | Numeric ranges for controls are unknown or wrong | H | H | In-game range probing before shipping; mark unverified ranges | Data lead | Open |
| RK-07 | Calibration overfits the pilot cars and fails on others | M | H | Holdout cars; report out-of-sample error; limit claims to tested cars | Model lead | Open |
| RK-08 | Competitor advantage in data coverage cannot be matched soon | H | M | Compete on verified accuracy and explanations, not count | Product lead | Open |
| RK-09 | Benchmark results are inconclusive or unfavorable | M | M | Publish anyway with methodology; do not claim superiority | Product lead | Open |
| RK-10 | Game update changes tuning ranges or physics mid-project | H | M | Version every record; re-verify after game updates; staleness flag | Data lead | Open |
| RK-11 | Shared FH6 tunes are locked to creator; import/export limits | H | M | Document limits; do not promise round-trip for locked tunes | Product lead | Open |
| RK-12 | Subscription or price model conflicts with user expectations (reported complaints about competitor pricing) | M | M | Decide price model in P15; state it clearly | Product lead | Open |
| RK-13 | C++ core and iOS build friction slows the team | M | M | P4 spike; ABI tests; CI from day one | Engine lead | Open |
| RK-14 | App Store rejection for trademarks or game references | M | H | Trademark-safe copy; disclaimers; no game artwork | Project lead | Open |
| RK-15 | Loss of user tunes between devices (reported for competitor) | M | H | Versioned export; migration tests (P8); backup test | Engine lead | Open |
| RK-16 | Assistant produces numbers that the engine did not return | M | H | API-only numeric path; adversarial test set (P14) | AI lead | Open |
| RK-17 | Telemetry feature depends on an undocumented or unsupported method for some games | M | M | Only documented Data Out formats; conditional phase (P12) | Engine lead | Open |
| RK-18 | Unclear legal status of storing or exporting third-party fan-made tool outputs | L | M | Keep telemetry on device; no third-party code without license review | Project lead | Open |

## Unknowns (open research questions)

| ID | Unknown | Why it matters | How to resolve | Phase |
|---|---|---|---|---|
| UK-01 | Numeric ranges and steps for each tuning control in FM2023 and FH6 | Needed for any valid tune | In-game range probing with screenshots | P3 |
| UK-02 | Whether FM2023 Data Out is 331 bytes and matches the FM format | Telemetry import for FM | Fetch official FM Data Out page; capture packet | P12 |
| UK-03 | FH4 and FH5 Data Out format (311 vs 324 bytes in third-party sources) | Parser for FH4/FH5 | Official docs and live capture | P12 |
| UK-04 | Whether `CarOrdinal` is stable across builds | Vehicle identity from telemetry | Capture on two builds | P3 |
| UK-05 | Front and rear tire sizes: are they independent in the game's gearing math? | Gearing correctness (FR-11) | In-game test with asymmetric sizes | P9 |
| UK-06 | Whether the in-game tuning menu exposes weight and front weight distribution | Vehicle data source | Menu observation; Data Out cross-check | P3 |
| UK-07 | Whether aero is available for every tunable car (conflicting public claims) | Feature scope | Test on pilot cars | P5 |
| UK-08 | FH6 drag tire physics change (third-party claim) | Accuracy of drag presets | Repeat test before and after | P9 |
| UK-09 | Whether "Forza Motorsport 8" is a distinct release | Game list correctness | Official source check | P1 (closed when checked) |
| UK-10 | Pricing and subscription status of ForzaTune Pro (conflicting store prices) | Benchmark fairness and pricing | Check at time of purchase; record | P11 |
| UK-11 | Whether assists change tune outcomes significantly | Test protocol | Controlled test | P11 |
| UK-12 | Whether ForzaTune Pro's claimed "track-specific" tuning is present | Feature comparison | Purchase and test (within terms) | P11 |
| UK-13 | Visibility of FH6 telemetry fields used for diagnosis under non-racing conditions | Diagnosis scope | Capture sessions | P10 |
