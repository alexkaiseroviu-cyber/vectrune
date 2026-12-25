# ADR 0003: Calculation integrity and provenance as non-negotiable constraints

Status: Accepted. Binding on all current and future engine and data work.

## Context

The product mandate (docs/product/product-mandate.md) and the existing data policy require that Vectrune never fabricate vehicle specifications, invent upgrade effects, or present experimental heuristics as verified results. The current engine already returns Support::estimated and Confidence::low for heuristic outputs. The pilot dataset is explicitly community_unverified. No in-game validation sessions have been recorded.

This forces a decision: how the architecture permanently enforces honesty about what is known versus what is estimated.

## Decision

- Every calculated or catalogued value that leaves the engine must carry explicit provenance, verification status, and confidence.
- Experimental heuristic modules (tire pressure, spring rate, ARB, alignment, damping, aero, differential) remain labeled estimated / low-confidence until backed by CalibrationRecord or ValidationRecord evidence.
- No API, UI, or export path may promote a value to verified or optimal without a corresponding second-check or measurement record.
- Dataset records keep their original verification_status; promotion requires an explicit provenance update and schema re-validation.
- The C ABI version remains 1. New fields that expose confidence or support do not break existing callers; they are additive.

## Consequences

**Gained**
- Trust is preserved even when data is incomplete.
- Users and downstream tools can distinguish verified facts from estimates.
- Future calibration work has a clear place to land (ValidationRecord / CalibrationRecord).
- Commercial claims of accuracy remain defensible.

**Given up**
- The product cannot yet claim “optimal” or “verified” tunes for any vehicle.
- UI must surface uncertainty rather than hide it behind a polished recommendation.
- Development velocity on new calculation features is slower because each one must declare its confidence.

## Alternatives considered

- **Hide uncertainty and present best-effort numbers as recommendations.** Rejected. Violates the product mandate and the accuracy rules already in force. Creates commercial and trust risk.
- **Separate “verified mode” and “experimental mode” with different binaries.** Rejected. Increases maintenance cost and still requires the same labeling discipline inside each mode.
- **Wait for full verification before shipping any calculation.** Rejected for the current phase. The experimental heuristics and capture tooling are useful for data collection; they simply must not be misrepresented.
