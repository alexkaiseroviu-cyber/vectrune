# ADR 0005: Benchmark evidence, provenance classes, and calibration gating

Status: Accepted for Phase 7 (benchmark/telemetry tooling). Does not change the C ABI.

## Context

Vectrune has experimental heuristics and community-unverified pilot data. There
is no repeatable way to measure whether a generated tune helps in-game, no
stored benchmark records, and no separation between synthetic test fixtures,
community reports, unverified submissions, internal observations, and
independently verified evidence. Without that separation, later calibration
could silently promote weak evidence into release-eligible claims.

## Decision

- Benchmark procedures live separately from benchmark records. A protocol has
  `status: procedure_only_untested`; a record is required to carry actual
  attempts and provenance.
- Every benchmark record carries an explicit `record_class` and matching
  provenance/source type and verification status. Synthetic fixtures can never
  be calibration evidence.
- Comparisons require equivalent vehicle configuration (same vehicle, game,
  installed upgrades, and configuration hash); the baseline and candidate tunes
  may differ. Environment and procedure are shared by construction in the
  schema; records that cannot hold variables constant must document that in
  limitations.
- Repeatability and practical significance are evaluated with sample
  statistics, outlier identification, t-based confidence intervals, and a
  benchmark-specific minimum practical difference. A statistical difference
  below the practical threshold is `no_practical_difference`, not an
  improvement. Missing threshold or insufficient attempts yields `inconclusive`
  or `insufficient_data`.
- Calibration datasets include only independently verified eligible records.
  Release eligibility is a separate gate requiring a second check, comparable
  configuration, practical significance, confidence interval validity, high
  confidence, and repeatable attempts.
- Calibration profiles are versioned, scoped to vehicle/game/upgrade
  configurations, carry evidence benchmark IDs, and refuse unverified or
  out-of-scope application. Base heuristic outputs remain preserved for
  comparison.
- Telemetry parsing follows the official Forza Data Out field order. Fields
  absent from a layout are reported unavailable, never zero. Derived metrics
  carry source and unit-confidence metadata. Unknown packet sizes are rejected.
- This layer does not modify the version-1 C ABI.

## Alternatives considered

- **Treat synthetic fixtures as calibration data.** Rejected: violates the
  no-fabrication rule and makes release claims circular.
- **Use a fixed universal minimum sample size and significance threshold.**
  Rejected: test types and variability differ. Protocols carry minimum attempts
  and practical thresholds; defaults are documented as provisional.
- **Declare improvement from a single run or from a p-value alone.** Rejected:
  variability and practical relevance must both be assessed.
- **Predict lap-time gains from the heuristic model.** Rejected until a
  validated mathematical model exists; candidates without empirical records are
  marked awaiting evaluation with no score.

## Consequences

**Gained**
- Benchmark results are traceable to source, revision, content hash, algorithm
  version, dataset version, and procedure version.
- Calibration cannot silently absorb unverified data or leak across vehicles or
  upgrade configurations.
- Reports clearly separate measured attempts from synthetic fixtures and model
  estimates.

**Given up**
- No calibration can be performed until independent in-game records exist.
- More record metadata must be completed per benchmark session.
- Provisional thresholds must be revised after real repeatability data exists.
