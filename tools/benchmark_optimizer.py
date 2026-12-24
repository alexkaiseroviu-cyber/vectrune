#!/usr/bin/env python3
"""Vectrune benchmark-driven candidate generation and ranking.

This module deliberately does not guess lap-time or handling improvements from
the heuristic engine. It generates candidates only inside parameter ranges and
ranks them only from matching empirical benchmark records. A candidate without
a matching benchmark record is reported as awaiting empirical evaluation with
no performance score.
"""

from __future__ import annotations

import copy
import math
import pathlib
import sys
from typing import Any, Dict, List, Optional

sys.path.insert(0, str(pathlib.Path(__file__).resolve().parent))
import benchmark_core as core  # noqa: E402

STRATEGY_ID = "constraint-candidate-search"
STRATEGY_VERSION = "optimizer-v1"
VERIFIED_STATUSES = {"verified_in_game", "verified_official"}


def range_is_verified(range_doc: Dict[str, Any]) -> bool:
    provenance = range_doc.get("provenance") or []
    if not provenance:
        return False
    for item in provenance:
        if item.get("conflict_with"):
            return False
        status = item.get("verification_status")
        if status not in VERIFIED_STATUSES:
            return False
        if status == "verified_in_game" and not item.get("second_check"):
            return False
    return True


def _range_bounds(range_doc: Dict[str, Any]) -> Optional[Dict[str, float]]:
    if range_doc.get("range_known") is False:
        return None
    values = [range_doc.get("min"), range_doc.get("max"), range_doc.get("step")]
    if not all(core.is_number(v) for v in values):
        return None
    minimum, maximum, step = float(values[0]), float(values[1]), float(values[2])
    if step <= 0 or minimum >= maximum:
        return None
    return {"min": minimum, "max": maximum, "step": step}


def _snap_to_grid(value: float, minimum: float, step: float) -> float:
    index = round((value - minimum) / step)
    return minimum + index * step


def _within(value: float, bounds: Dict[str, float], tolerance: float = 1e-9) -> bool:
    return bounds["min"] - tolerance <= value <= bounds["max"] + tolerance


def baseline_parameter_map(tune: Dict[str, Any]) -> Dict[str, Dict[str, Any]]:
    return {
        param["parameter_id"]: param
        for param in tune.get("parameters", [])
        if isinstance(param, dict) and "parameter_id" in param
    }


def generate_candidates(baseline_tune: Dict[str, Any], ranges: List[Dict[str, Any]],
                        objective_metric: str, selected_parameters: Optional[List[str]] = None,
                        step_offsets: Optional[List[int]] = None,
                        max_candidates: int = 50,
                        require_verified_range: bool = True) -> Dict[str, Any]:
    offsets = step_offsets if step_offsets is not None else [-1, 1]
    baseline = baseline_parameter_map(baseline_tune)
    range_by_id = {r.get("control_id"): r for r in ranges if isinstance(r, dict)}
    diagnostics: List[str] = []
    missing_verified: List[str] = []
    applied_ranges: List[Dict[str, Any]] = []
    candidates: List[Dict[str, Any]] = []

    base_candidate = {
        "candidate_id": "baseline",
        "kind": "baseline",
        "parameters": {
            pid: {"value": float(param["value"]), "unit": param.get("unit", ""),
                  "support": param.get("support"), "confidence": param.get("confidence")}
            for pid, param in sorted(baseline.items())
        },
        "parameter_changes": {},
        "constraint_basis": "baseline",
        "constraints_satisfied": True,
    }
    candidates.append(base_candidate)

    selected = selected_parameters if selected_parameters is not None else sorted(baseline)
    for pid in selected:
        if pid not in baseline:
            diagnostics.append(f"{pid}: parameter missing from baseline tune")
            continue
        range_doc = range_by_id.get(pid)
        if range_doc is None:
            diagnostics.append(f"{pid}: no range record available")
            continue
        bounds = _range_bounds(range_doc)
        if bounds is None:
            diagnostics.append(f"{pid}: range bounds or step unavailable")
            continue
        verified = range_is_verified(range_doc)
        if require_verified_range and not verified:
            missing_verified.append(pid)
            diagnostics.append(f"{pid}: range is not verified in-game/official")
            continue
        unit = range_doc.get("unit")
        if unit and baseline[pid].get("unit") and unit != baseline[pid]["unit"]:
            diagnostics.append(f"{pid}: range unit {unit!r} does not match baseline unit {baseline[pid]['unit']!r}")
            continue
        base_value = float(baseline[pid]["value"])
        if not _within(base_value, bounds, tolerance=bounds["step"] / 2.0):
            diagnostics.append(f"{pid}: baseline value {base_value} is outside the range record")
            continue
        applied_ranges.append({
            "parameter_id": pid,
            "min": bounds["min"],
            "max": bounds["max"],
            "step": bounds["step"],
            "unit": unit or baseline[pid].get("unit", ""),
            "range_status": "verified" if verified else "unverified",
            "range_verification": sorted({p.get("verification_status", "unknown")
                                          for p in range_doc.get("provenance", [])}),
        })
        for offset in offsets:
            if len(candidates) >= max_candidates:
                diagnostics.append("max_candidates reached")
                break
            if offset == 0:
                continue
            candidate_value = _snap_to_grid(base_value + offset * bounds["step"], bounds["min"], bounds["step"])
            if not _within(candidate_value, bounds):
                continue
            if abs(candidate_value - base_value) <= 1e-12:
                continue
            params = {
                key: {"value": float(param["value"]), "unit": param.get("unit", ""),
                      "support": param.get("support"), "confidence": param.get("confidence")}
                for key, param in sorted(baseline.items())
            }
            params[pid]["value"] = candidate_value
            candidate = {
                "candidate_id": f"{pid}:{candidate_value:+g}",
                "kind": "single_parameter_change",
                "parameters": params,
                "parameter_changes": {pid: {"before": base_value, "after": candidate_value,
                                            "delta": candidate_value - base_value}},
                "constraint_basis": "verified_range" if verified else "tentative_unverified_range",
                "constraints_satisfied": True,
            }
            candidate["candidate_id"] = "cand-" + core.content_hash(
                {"strategy": STRATEGY_VERSION, "objective": objective_metric, "parameters": params}
            )[:12]
            candidates.append(candidate)
        if len(candidates) >= max_candidates:
            break

    return {
        "strategy": {"strategy_id": STRATEGY_ID, "strategy_version": STRATEGY_VERSION},
        "objective_metric": objective_metric,
        "candidates": candidates,
        "applied_ranges": applied_ranges,
        "missing_verified_ranges": sorted(set(missing_verified)),
        "diagnostics": diagnostics,
        "requires_empirical_evaluation": True,
        "model_predicted_scores": None,
        "limitations": [
            "Candidate generation only perturbs one parameter at a time by the configured step offsets.",
            "No performance score is predicted; candidates must be tested through a benchmark protocol.",
            "Unverified or unknown parameter ranges cannot justify release-level constraints.",
        ],
    }


def _parameter_map_from_record_tune(tune: Dict[str, Any]) -> Dict[str, float]:
    return {
        param["parameter_id"]: float(param["value"])
        for param in tune.get("parameters", [])
        if isinstance(param, dict) and "parameter_id" in param and core.is_number(param.get("value"))
    }


def _candidate_matches_record(candidate: Dict[str, Any], record: Dict[str, Any],
                              objective_metric: str) -> bool:
    if record.get("primary_metric", {}).get("metric_id") != objective_metric:
        return False
    candidate_params = {
        pid: float(param["value"]) for pid, param in candidate.get("parameters", {}).items()
    }
    record_params = _parameter_map_from_record_tune(record.get("tunes", {}).get("candidate", {}))
    if set(candidate_params) != set(record_params):
        return False
    return all(abs(candidate_params[pid] - record_params[pid]) <= 1e-9 for pid in candidate_params)


def rank_candidates(candidates: List[Dict[str, Any]], benchmark_records: List[Dict[str, Any]],
                    objective_metric: str) -> Dict[str, Any]:
    results: List[Dict[str, Any]] = []
    ranked: List[Dict[str, Any]] = []
    rejected: List[Dict[str, Any]] = []
    unevaluated: List[Dict[str, Any]] = []

    for candidate in candidates:
        matches = [r for r in benchmark_records if _candidate_matches_record(candidate, r, objective_metric)]
        outcomes = []
        for record in matches:
            analysis = core.compare_record(record)
            outcomes.append({
                "benchmark_record_id": record.get("benchmark_record_id"),
                "record_class": record.get("record_class"),
                "decision": analysis.get("decision"),
                "confidence": analysis.get("confidence"),
                "evidence": analysis.get("evidence"),
                "delta": analysis.get("delta"),
                "repeatability": [analysis.get("baseline_repeatability"),
                                  analysis.get("candidate_repeatability")],
                "comparable": analysis.get("comparable"),
            })
        if not matches:
            entry = {
                "candidate_id": candidate["candidate_id"],
                "kind": candidate.get("kind", "candidate"),
                "status": "awaiting_empirical_evaluation",
                "evidence_level": "mathematically_feasible",
                "constraint_basis": candidate.get("constraint_basis"),
                "parameter_changes": candidate.get("parameter_changes", {}),
                "matched_benchmarks": [],
                "empirical_outcomes": [],
                "ranking_metric": None,
                "rejection_reasons": [],
            }
            unevaluated.append(entry)
            results.append(entry)
            continue

        reasons: List[str] = []
        if any(outcome["decision"] == "not_comparable" for outcome in outcomes):
            reasons.append("matched benchmark record is not comparable")
        if any(outcome["decision"] == "regression" for outcome in outcomes):
            reasons.append("matched benchmark shows a regression")
        if any(outcome["decision"] in ("insufficient_data", "inconclusive") for outcome in outcomes):
            reasons.append("matched benchmark is insufficient or inconclusive")
        if candidate.get("constraint_basis") == "tentative_unverified_range":
            reasons.append("parameter range is not verified")

        improvements = [o for o in outcomes if o["decision"] == "improvement" and o["comparable"]]
        if reasons:
            status = "rejected"
            evidence_level = max(
                (o["evidence"] for o in outcomes),
                key=lambda v: {"mathematically_feasible": 0, "model_predicted": 1,
                               "empirically_evaluated": 2, "independently_validated": 3,
                               "release_eligible": 4}.get(v, 0),
            )
            entry = {
                "candidate_id": candidate["candidate_id"],
                "kind": candidate.get("kind", "candidate"),
                "status": status,
                "evidence_level": evidence_level,
                "constraint_basis": candidate.get("constraint_basis"),
                "parameter_changes": candidate.get("parameter_changes", {}),
                "matched_benchmarks": [o["benchmark_record_id"] for o in outcomes],
                "empirical_outcomes": outcomes,
                "ranking_metric": None,
                "rejection_reasons": reasons,
            }
            rejected.append(entry)
            results.append(entry)
        elif improvements:
            best = max(
                improvements,
                key=lambda o: (
                    {"low": 0, "medium": 1, "high": 2}.get(o.get("confidence"), 0),
                    abs(float(o.get("delta") or 0.0)),
                ),
            )
            evidence_level = max(
                (o["evidence"] for o in improvements),
                key=lambda v: {"mathematically_feasible": 0, "model_predicted": 1,
                               "empirically_evaluated": 2, "independently_validated": 3,
                               "release_eligible": 4}.get(v, 0),
            )
            entry = {
                "candidate_id": candidate["candidate_id"],
                "kind": candidate.get("kind", "candidate"),
                "status": "improvement",
                "evidence_level": evidence_level,
                "constraint_basis": candidate.get("constraint_basis"),
                "parameter_changes": candidate.get("parameter_changes", {}),
                "matched_benchmarks": [o["benchmark_record_id"] for o in outcomes],
                "empirical_outcomes": outcomes,
                "ranking_metric": {
                    "metric_id": objective_metric,
                    "confidence": best.get("confidence"),
                    "delta": best.get("delta"),
                    "benchmark_record_id": best.get("benchmark_record_id"),
                },
                "rejection_reasons": [],
            }
            ranked.append(entry)
            results.append(entry)
        else:
            entry = {
                "candidate_id": candidate["candidate_id"],
                "kind": candidate.get("kind", "candidate"),
                "status": "no_practical_improvement",
                "evidence_level": "empirically_evaluated",
                "constraint_basis": candidate.get("constraint_basis"),
                "parameter_changes": candidate.get("parameter_changes", {}),
                "matched_benchmarks": [o["benchmark_record_id"] for o in outcomes],
                "empirical_outcomes": outcomes,
                "ranking_metric": None,
                "rejection_reasons": [],
            }
            results.append(entry)

    ranked.sort(key=lambda e: (
        -{"low": 0, "medium": 1, "high": 2}.get(e.get("ranking_metric", {}).get("confidence"), 0),
        -abs(float(e.get("ranking_metric", {}).get("delta") or 0.0)),
    ))
    return {
        "record_type": "optimization_report",
        "schema_version": 1,
        "strategy": {"strategy_id": STRATEGY_ID, "strategy_version": STRATEGY_VERSION},
        "objective_metric": objective_metric,
        "ranking_basis": "empirical_benchmark_records_only",
        "model_predicted_available": False,
        "ranked_improvements": ranked,
        "rejected": rejected,
        "unevaluated": unevaluated,
        "candidates": results,
        "limitations": [
            "Candidates are ranked only from matching empirical benchmark records.",
            "No candidate receives a fabricated performance score when no matching evidence exists.",
            "A rejected candidate may reflect limited evidence rather than a proven loss of performance.",
            "Baseline candidate is included for constraint feasibility only and is not ranked as an improvement.",
        ],
    }


def optimize(baseline_tune: Dict[str, Any], ranges: List[Dict[str, Any]],
             benchmark_records: List[Dict[str, Any]], objective_metric: str,
             selected_parameters: Optional[List[str]] = None,
             step_offsets: Optional[List[int]] = None,
             max_candidates: int = 50,
             require_verified_range: bool = True) -> Dict[str, Any]:
    generation = generate_candidates(
        baseline_tune, ranges, objective_metric, selected_parameters=selected_parameters,
        step_offsets=step_offsets, max_candidates=max_candidates,
        require_verified_range=require_verified_range,
    )
    ranking = rank_candidates(generation["candidates"], benchmark_records, objective_metric)
    ranking["generation"] = {
        "applied_ranges": generation["applied_ranges"],
        "missing_verified_ranges": generation["missing_verified_ranges"],
        "diagnostics": generation["diagnostics"],
    }
    return ranking


def _cli_demo(argv: Optional[List[str]] = None) -> int:  # pragma: no cover - manual helper
    import argparse
    import json
    parser = argparse.ArgumentParser(description="Inspect optimizer output for supplied JSON files")
    parser.add_argument("--baseline", type=pathlib.Path, required=True, help="tune snapshot JSON")
    parser.add_argument("--ranges", type=pathlib.Path, required=True, help="JSON file or directory of range records")
    parser.add_argument("--records", type=pathlib.Path, help="benchmark record JSON file or directory")
    parser.add_argument("--metric", required=True)
    parser.add_argument("--allow-unverified-ranges", action="store_true")
    args = parser.parse_args(argv)
    baseline = json.loads(args.baseline.read_text())
    range_paths = [args.ranges] if args.ranges.is_file() else sorted(args.ranges.rglob("*.json"))
    ranges = []
    for path in range_paths:
        doc = json.loads(path.read_text())
        if doc.get("record_type") == "range":
            ranges.append(doc)
    records = []
    if args.records:
        record_paths = [args.records] if args.records.is_file() else sorted(args.records.rglob("*.json"))
        for path in record_paths:
            doc = json.loads(path.read_text())
            if doc.get("record_type") == "benchmark_record":
                records.append(doc)
    report = optimize(baseline, ranges, records, args.metric,
                      require_verified_range=not args.allow_unverified_ranges)
    print(json.dumps(report, indent=2, sort_keys=True))
    return 0


if __name__ == "__main__":
    raise SystemExit(_cli_demo())
