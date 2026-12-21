# 01 — Product Vision

Working name: **Vectrune** (not cleared; see `docs/naming-and-branding.md`).

## Problem
Forza players can tune cars in-game, but the tuning menus have many interacting settings, sliders with unverified ranges, and gating by upgrades. Experienced tuners already run spreadsheets and guides. Beginners mostly copy shared tunes they cannot inspect. Existing calculators (ForzaTune Pro is the main example in the public record [R1]–[R3]) produce tunes quickly but explain them little.

## Vision
A mobile tuning engineer for Forza: it generates a sound baseline from a precise build, explains every value, diagnoses handling problems from what the driver describes or from telemetry, and tracks which tunes actually worked, with the evidence for each claim visible.

## Target users
1. **Beginner**: wants a good baseline in under 2 minutes and a reason for each change.
2. **Intermediate**: wants to fix one symptom at a time and keep notes.
3. **Advanced tuner**: wants exact control, per-axle detail, gearing math, versioned tunes, and benchmark data.

## Product principles
1. **Evidence over assertion.** Every value has a reason, and every reason has a source class.
2. **Game-specific over generic.** A value is valid for one game, version, and car. Nothing is assumed to transfer.
3. **Deterministic core.** The same build and settings produce the same output, with no hidden randomness.
4. **No invented numbers.** Unverified ranges are shown as unverified. The AI assistant never produces tuning values by itself.
5. **Offline first.** Core calculations work without a network.
6. **Own the data.** No ForzaTune Pro data, code, or formulas are used.

## Scope
In scope (eventually): vehicle selection, upgrade-aware build input, baseline tune generation, tune editing, comparison, library, discipline presets, gearing, symptom diagnosis, Data Out telemetry import (where documented), validation lab, optimization (only if validated), assistant over validated APIs.

Out of scope for now: cloud accounts, social features, marketplace, game mods or memory reading, auto-applying settings into the game, Android (later), desktop (later).

## Evidence classes (used in all Phase 1 documents)

| Tag | Meaning |
|---|---|
| **[VF]** | Verified fact: directly observed or confirmed from an official source in this project |
| **[OG]** | Official game or company information (Forza Support, forza.net) |
| **[PE]** | Publicly documented engineering knowledge (textbook or established literature) |
| **[CO]** | Community observation (guides, forums, reviews) |
| **[EX]** | Experimental result from this project (none yet) |
| **[CE]** | Calculated estimate (derived by formula from other values) |
| **[EA]** | Engineering assumption made for this project, to be tested |
| **[UH]** | Unverified hypothesis |

Rule: a number tagged [CE], [EA], [CO], or [UH] is never presented as a verified game physics value.

## Success measures (for the product, not yet targets)
Each is measured in Phase 11 and reported with uncertainty.
- Tune validity: share of generated tunes that apply in-game without error (target to be set after P5 data).
- Explanation coverage: share of output values with a stated reason and source class (target: 100% of values).
- Data provenance coverage: share of vehicle records with complete provenance (target: 100% for shipped records).
- Repeatability: identical output for identical input across runs (target: 100%).
- Benchmark results against ForzaTune Pro: reported with methodology; no superiority claim without the results.

## Honest position
We are starting after a competitor with a large user base and a multi-year head start. Superiority in any category must be measured. Several planned advantages (explanations, provenance, telemetry-linked validation) are hypotheses until tested.
