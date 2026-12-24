#!/usr/bin/env python3
"""Vectrune benchmark analysis, validation, calibration gating, and regression.

The module works on plain JSON dictionaries and never mutates source records.
All inferred statistics are deterministic. Synthetic fixtures are treated as
tooling tests and can never become calibration evidence or release-eligible
measurements.
"""

from __future__ import annotations

import hashlib
import json
import math
import pathlib
from typing import Any, Dict, Iterable, List, Optional, Tuple

from jsonschema import Draft202012Validator, FormatChecker

ROOT = pathlib.Path(__file__).resolve().parents[1]
SCHEMA_DIR = ROOT / "data" / "schema"

DISCIPLINES = ["acceleration", "braking", "cornering", "circuit", "drag", "drift", "off_road"]
DIRECTIONS = ["lower_is_better", "higher_is_better", "not_ordered"]
RECORD_CLASSES = [
    "synthetic_fixture",
    "community_observation",
    "unverified_user_submission",
    "internal_observation",
    "independently_verified",
]
VERIFICATION_ALLOWED = {
    "synthetic_fixture": {"synthetic_test"},
    "community_observation": {"community_unverified", "observed_unchecked"},
    "unverified_user_submission": {"unverified_submission", "unknown"},
    "internal_observation": {"observed_unchecked", "second_checked"},
    "independently_verified": {"independently_verified"},
}
SOURCE_TYPE_REQUIRED = {
    "synthetic_fixture": "synthetic_test",
    "community_observation": "community_submission",
    "unverified_user_submission": "user_submission",
    "internal_observation": "internal_test",
    "independently_verified": "independent_verification",
}

DEFAULT_POLICY: Dict[str, Any] = {
    "minimum_attempts": 3,
    "confidence_level": 0.95,
    "cv_repeatable_max": 0.015,
    "cv_moderate_max": 0.04,
    "exclude_outliers": False,
    "outlier_iqr_multiplier": 1.5,
}

T_CRITICAL_90 = [
    6.314, 2.920, 2.353, 2.132, 2.015, 1.943, 1.895, 1.860, 1.833, 1.812,
    1.796, 1.782, 1.771, 1.761, 1.753, 1.746, 1.740, 1.734, 1.729, 1.725,
    1.721, 1.717, 1.714, 1.711, 1.708, 1.706, 1.703, 1.701, 1.699, 1.697,
]
T_CRITICAL_95 = [
    12.706, 4.303, 3.182, 2.776, 2.571, 2.447, 2.365, 2.306, 2.262, 2.228,
    2.201, 2.179, 2.160, 2.145, 2.131, 2.120, 2.110, 2.101, 2.093, 2.086,
    2.080, 2.074, 2.069, 2.064, 2.060, 2.056, 2.052, 2.048, 2.045, 2.042,
]
T_CRITICAL_99 = [
    63.657, 9.925, 5.841, 4.604, 4.032, 3.707, 3.499, 3.355, 3.250, 3.169,
    3.106, 3.055, 3.012, 2.977, 2.947, 2.921, 2.898, 2.878, 2.861, 2.845,
    2.831, 2.819, 2.807, 2.797, 2.787, 2.779, 2.771, 2.763, 2.756, 2.750,
]

_SCHEMA_CACHE: Dict[str, Draft202012Validator] = {}


def canonical_json(value: Any) -> str:
    return json.dumps(value, sort_keys=True, separators=(",", ":"), ensure_ascii=True)


def content_hash(value: Any) -> str:
    return hashlib.sha256(canonical_json(value).encode("utf-8")).hexdigest()


def _schema_validator(name: str) -> Draft202012Validator:
    if name not in _SCHEMA_CACHE:
        doc = json.loads((SCHEMA_DIR / name).read_text())
        _SCHEMA_CACHE[name] = Draft202012Validator(doc, format_checker=FormatChecker())
    return _SCHEMA_CACHE[name]


def schema_errors(doc: Dict[str, Any], schema_name: str) -> List[str]:
    validator = _schema_validator(schema_name)
    errors = []
    for error in sorted(validator.iter_errors(doc), key=lambda e: list(e.path)):
        path = "/".join(str(part) for part in error.path) or "<root>"
        errors.append(f"{path}: {error.message}")
    return errors


def is_number(value: Any) -> bool:
    return isinstance(value, (int, float)) and not isinstance(value, bool) and math.isfinite(float(value))


def _percentile(sorted_values: List[float], p: float) -> float:
    if not sorted_values:
        return 0.0
    position = p * (len(sorted_values) - 1)
    lower = int(math.floor(position))
    upper = int(math.ceil(position))
    if lower == upper:
        return sorted_values[lower]
    fraction = position - lower
    return sorted_values[lower] + fraction * (sorted_values[upper] - sorted_values[lower])


def _median(sorted_values: List[float]) -> float:
    if not sorted_values:
        return 0.0
    n = len(sorted_values)
    if n % 2 == 1:
        return sorted_values[n // 2]
    return 0.5 * (sorted_values[n // 2 - 1] + sorted_values[n // 2])


def _t_critical(degrees_of_freedom: int, confidence_level: float) -> float:
    c90 = abs(confidence_level - 0.90) < 1e-9
    c95 = abs(confidence_level - 0.95) < 1e-9
    c99 = abs(confidence_level - 0.99) < 1e-9
    if not (c90 or c95 or c99):
        return 0.0
    if degrees_of_freedom > 30:
        return 1.645 if c90 else (1.96 if c95 else 2.576)
    if degrees_of_freedom < 1:
        return 0.0
    table = T_CRITICAL_90 if c90 else T_CRITICAL_95 if c95 else T_CRITICAL_99
    return table[degrees_of_freedom - 1]


def policy_from(overrides: Optional[Dict[str, Any]] = None) -> Dict[str, Any]:
    policy = dict(DEFAULT_POLICY)
    if overrides:
        policy.update({key: value for key, value in overrides.items() if value is not None})
    return policy


def _attempt_value(attempt: Dict[str, Any], metric_id: str) -> Optional[float]:
    if not attempt.get("valid", False):
        return None
    measurements = attempt.get("measurements")
    if not isinstance(measurements, dict):
        return None
    value = measurements.get(metric_id)
    if is_number(value):
        return float(value)
    return None


def analyze_attempts(attempts: List[Dict[str, Any]], metric_id: str, policy: Dict[str, Any]) -> Dict[str, Any]:
    total = len(attempts)
    values: List[float] = []
    for attempt in attempts:
        value = _attempt_value(attempt, metric_id)
        if value is not None:
            values.append(value)
    stats: Dict[str, Any] = {
        "total": total,
        "valid": len(values),
        "used": 0,
        "mean": 0.0,
        "median": 0.0,
        "stddev": 0.0,
        "minimum": 0.0,
        "maximum": 0.0,
        "range": 0.0,
        "cv": 0.0,
        "cv_valid": False,
        "outlier_indices": [],
    }
    if not values:
        return stats

    ordered = sorted(values)
    outlier_indices: List[int] = []
    if len(ordered) >= 4:
        q1 = _percentile(ordered, 0.25)
        q3 = _percentile(ordered, 0.75)
        iqr = q3 - q1
        multiplier = float(policy.get("outlier_iqr_multiplier", 1.5))
        low = q1 - multiplier * iqr
        high = q3 + multiplier * iqr
        outlier_indices = [index for index, value in enumerate(values) if value < low or value > high]
    stats["outlier_indices"] = outlier_indices

    used_values = [
        value for index, value in enumerate(values)
        if not (policy.get("exclude_outliers", False) and index in outlier_indices)
    ]
    stats["used"] = len(used_values)
    if not used_values:
        return stats
    ordered_used = sorted(used_values)
    mean = sum(ordered_used) / len(ordered_used)
    stats["mean"] = mean
    stats["median"] = _median(ordered_used)
    stats["minimum"] = ordered_used[0]
    stats["maximum"] = ordered_used[-1]
    stats["range"] = ordered_used[-1] - ordered_used[0]
    if len(ordered_used) >= 2:
        squared = sum((value - mean) ** 2 for value in ordered_used)
        stddev = math.sqrt(squared / (len(ordered_used) - 1))
        stats["stddev"] = stddev
        if mean != 0.0:
            stats["cv"] = stddev / abs(mean)
            stats["cv_valid"] = True
    return stats


def mean_confidence_interval(stats: Dict[str, Any], confidence_level: float) -> Dict[str, Any]:
    ci: Dict[str, Any] = {
        "valid": False,
        "lower": 0.0,
        "upper": 0.0,
        "confidence_level": confidence_level,
        "method": "one_sample_t",
        "note": "",
    }
    if stats["used"] < 2:
        ci["note"] = "fewer than two used attempts"
        return ci
    t = _t_critical(stats["used"] - 1, confidence_level)
    if t <= 0.0:
        ci["note"] = "confidence level not supported by the critical-value table"
        return ci
    margin = t * stats["stddev"] / math.sqrt(stats["used"])
    ci["lower"] = stats["mean"] - margin
    ci["upper"] = stats["mean"] + margin
    ci["valid"] = math.isfinite(ci["lower"]) and math.isfinite(ci["upper"])
    if stats["stddev"] == 0.0:
        ci["note"] = "zero observed variance; interval does not include measurement resolution uncertainty"
    return ci


def difference_confidence_interval(baseline: Dict[str, Any], candidate: Dict[str, Any],
                                   confidence_level: float) -> Dict[str, Any]:
    ci: Dict[str, Any] = {
        "valid": False,
        "lower": 0.0,
        "upper": 0.0,
        "confidence_level": confidence_level,
        "method": "welch_t_approx",
        "note": "",
    }
    if baseline["used"] < 2 or candidate["used"] < 2:
        ci["note"] = "fewer than two used attempts in one arm"
        return ci
    n1 = float(baseline["used"])
    n2 = float(candidate["used"])
    v1 = baseline["stddev"] ** 2
    v2 = candidate["stddev"] ** 2
    term1 = v1 / n1
    term2 = v2 / n2
    se_squared = term1 + term2
    delta = candidate["mean"] - baseline["mean"]
    if se_squared <= 0.0:
        degrees = baseline["used"] + candidate["used"] - 2
        t = _t_critical(degrees, confidence_level)
        if t <= 0.0:
            ci["note"] = "confidence level not supported by the critical-value table"
            return ci
        ci["lower"] = delta
        ci["upper"] = delta
        ci["valid"] = math.isfinite(delta)
        ci["note"] = "zero observed variance in both arms; interval does not include measurement resolution uncertainty"
        return ci
    denominator = (term1 ** 2) / (baseline["used"] - 1) + (term2 ** 2) / (candidate["used"] - 1)
    if denominator <= 0.0:
        ci["note"] = "invalid Welch degrees of freedom"
        return ci
    df = (se_squared ** 2) / denominator
    df_int = max(1, int(math.floor(df)))
    t = _t_critical(df_int, confidence_level)
    if t <= 0.0:
        ci["note"] = "confidence level not supported by the critical-value table"
        return ci
    margin = t * math.sqrt(se_squared)
    ci["lower"] = delta - margin
    ci["upper"] = delta + margin
    ci["valid"] = math.isfinite(ci["lower"]) and math.isfinite(ci["upper"])
    return ci


def classify_repeatability(stats: Dict[str, Any], policy: Dict[str, Any]) -> str:
    if stats["used"] < int(policy.get("minimum_attempts", 3)):
        return "insufficient_samples"
    if not stats["cv_valid"]:
        return "not_applicable"
    if stats["cv"] <= float(policy.get("cv_repeatable_max", 0.015)):
        return "repeatable"
    if stats["cv"] <= float(policy.get("cv_moderate_max", 0.04)):
        return "moderate_variability"
    return "high_variability"


def validate_protocol(protocol: Dict[str, Any]) -> List[str]:
    errors = schema_errors(protocol, "benchmark-protocol.schema.json")
    if errors:
        return errors
    if protocol.get("primary_metric", {}).get("direction") not in ("lower_is_better", "higher_is_better"):
        errors.append("primary_metric.direction must be ordered")
    if protocol.get("status") != "procedure_only_untested":
        # A protocol is a procedure, not a result. Other statuses are not defined yet.
        errors.append("protocol status must be procedure_only_untested; procedures do not contain results")
    for forbidden in ("baseline_attempts", "candidate_attempts", "measurements", "analysis", "result"):
        if forbidden in protocol:
            errors.append(f"protocol must not contain execution field: {forbidden}")
    metric_ids = [protocol["primary_metric"]["metric_id"]]
    for spec in protocol.get("secondary_metrics", []):
        if spec["metric_id"] in metric_ids:
            errors.append(f"duplicate metric_id: {spec['metric_id']}")
        metric_ids.append(spec["metric_id"])
    return errors


def validate_record(record: Dict[str, Any], protocol: Optional[Dict[str, Any]] = None) -> List[str]:
    errors = schema_errors(record, "benchmark-record.schema.json")
    if errors:
        return errors

    record_class = record["record_class"]
    verification = record["verification_status"]
    if verification not in VERIFICATION_ALLOWED[record_class]:
        errors.append(
            f"verification_status {verification!r} is not allowed for record_class {record_class!r}"
        )
    provenance = record["provenance"]
    if provenance["source_type"] != SOURCE_TYPE_REQUIRED[record_class]:
        errors.append(
            f"provenance.source_type must be {SOURCE_TYPE_REQUIRED[record_class]!r} for {record_class!r}"
        )
    second_check = provenance.get("second_check")
    if record_class == "independently_verified" and not (isinstance(second_check, str) and second_check.strip()):
        errors.append("independently_verified requires a non-empty provenance.second_check")
    if verification == "independently_verified" and record_class != "independently_verified":
        errors.append("verification_status independently_verified requires independently_verified record_class")

    if record["primary_metric"]["direction"] not in ("lower_is_better", "higher_is_better"):
        errors.append("primary_metric.direction must be ordered")
    threshold = record["primary_metric"].get("minimum_practical_difference")
    if threshold is not None and (not is_number(threshold) or threshold < 0):
        errors.append("primary_metric.minimum_practical_difference must be non-negative or null")

    for key in ("baseline", "candidate"):
        params = record["tunes"][key]["parameters"]
        seen = set()
        for param in params:
            pid = param["parameter_id"]
            if pid in seen:
                errors.append(f"tunes.{key} duplicate parameter_id: {pid}")
            seen.add(pid)
            if not is_number(param["value"]):
                errors.append(f"tunes.{key} non-finite value: {pid}")

    primary = record["primary_metric"]["metric_id"]
    for arm in ("baseline_attempts", "candidate_attempts"):
        seen_attempts = set()
        for attempt in record[arm]:
            aid = attempt["attempt_id"]
            if aid in seen_attempts:
                errors.append(f"{arm} duplicate attempt_id: {aid}")
            seen_attempts.add(aid)
            if not attempt["valid"]:
                if not attempt.get("exclusion_reason"):
                    errors.append(f"{arm} invalid attempt requires exclusion_reason: {aid}")
                continue
            measurements = attempt["measurements"]
            if not measurements:
                errors.append(f"{arm} valid attempt has no measurements: {aid}")
            elif primary not in measurements:
                errors.append(f"{arm} valid attempt lacks primary metric {primary!r}: {aid}")
            for name, value in measurements.items():
                if not is_number(value):
                    errors.append(f"{arm} measurement is not finite: {aid}/{name}")

    for key in ("baseline", "candidate"):
        vehicle = record["vehicle"][key]
        if not vehicle["configuration_hash"]:
            errors.append(f"vehicle.{key}.configuration_hash is required")

    if protocol is not None:
        if protocol.get("record_type") != "benchmark_protocol":
            errors.append("protocol reference is not a benchmark_protocol")
        else:
            if record["protocol_id"] != protocol["protocol_id"]:
                errors.append("protocol_id does not match protocol")
            if record["protocol_version"] != protocol["protocol_version"]:
                errors.append("protocol_version does not match protocol")
            if record["discipline"] != protocol["discipline"]:
                errors.append("discipline does not match protocol")
            pm = protocol["primary_metric"]
            rm = record["primary_metric"]
            for field in ("metric_id", "unit", "direction"):
                if rm[field] != pm[field]:
                    errors.append(f"primary_metric.{field} does not match protocol")
            p_threshold = pm.get("minimum_practical_difference")
            if (threshold is None) != (p_threshold is None):
                errors.append("primary_metric.minimum_practical_difference does not match protocol")
            elif threshold is not None and abs(float(threshold) - float(p_threshold)) > 1e-12:
                errors.append("primary_metric.minimum_practical_difference does not match protocol")
            if record["minimum_attempts"] != protocol["minimum_attempts"]:
                errors.append("minimum_attempts does not match protocol")
    return errors


def _record_class_allows_high(record: Dict[str, Any]) -> bool:
    return record["record_class"] in ("internal_observation", "independently_verified")


def is_release_eligible(record: Dict[str, Any], analysis: Dict[str, Any]) -> bool:
    if record["record_class"] != "independently_verified":
        return False
    if record["verification_status"] != "independently_verified":
        return False
    if not str(record["provenance"].get("second_check") or "").strip():
        return False
    if not analysis.get("comparable") or analysis.get("validation_errors"):
        return False
    if analysis.get("decision") not in ("improvement", "regression"):
        return False
    if not analysis.get("practical_significance") or not analysis.get("difference_ci", {}).get("valid"):
        return False
    if analysis.get("confidence") != "high":
        return False
    if analysis.get("baseline_repeatability") != "repeatable":
        return False
    if analysis.get("candidate_repeatability") != "repeatable":
        return False
    return True


def compare_record(record: Dict[str, Any], policy_overrides: Optional[Dict[str, Any]] = None,
                   protocol: Optional[Dict[str, Any]] = None) -> Dict[str, Any]:
    policy = policy_from(policy_overrides)
    errors = validate_record(record, protocol)
    analysis: Dict[str, Any] = {
        "comparable": False,
        "configuration_mismatches": [],
        "environment_mismatches": [],
        "validation_errors": errors,
        "baseline": {},
        "candidate": {},
        "delta": 0.0,
        "percent_change": None,
        "baseline_mean_ci": {"valid": False},
        "candidate_mean_ci": {"valid": False},
        "difference_ci": {"valid": False},
        "baseline_repeatability": "not_applicable",
        "candidate_repeatability": "not_applicable",
        "practical_threshold_configured": False,
        "practical_significance": False,
        "decision": "not_comparable",
        "evidence": "mathematically_feasible",
        "confidence": "low",
        "notes": [],
        "limitations": [],
        "policy": policy,
    }
    if errors:
        analysis["notes"].append("record failed validation; no comparison was evaluated")
        return analysis

    mismatches: List[str] = []
    baseline_vehicle = record["vehicle"]["baseline"]
    candidate_vehicle = record["vehicle"]["candidate"]
    if baseline_vehicle["vehicle_id"] != candidate_vehicle["vehicle_id"]:
        mismatches.append("vehicle_id")
    if sorted(baseline_vehicle["installed_upgrades"]) != sorted(candidate_vehicle["installed_upgrades"]):
        mismatches.append("installed_upgrades")
    if baseline_vehicle["configuration_hash"] != candidate_vehicle["configuration_hash"]:
        mismatches.append("configuration_hash")
    analysis["configuration_mismatches"] = mismatches
    # The record schema uses one shared environment, so the arms are matched by construction.
    analysis["environment_mismatches"] = []

    if record["tunes"]["baseline"]["algorithm_version"] != record["tunes"]["candidate"]["algorithm_version"]:
        analysis["notes"].append("baseline and candidate tunes come from different algorithm versions")
    if record["tunes"]["baseline"]["dataset_version"] != record["tunes"]["candidate"]["dataset_version"]:
        analysis["notes"].append("baseline and candidate tunes come from different dataset versions")

    metric = record["primary_metric"]["metric_id"]
    baseline = analyze_attempts(record["baseline_attempts"], metric, policy)
    candidate = analyze_attempts(record["candidate_attempts"], metric, policy)
    analysis["baseline"] = baseline
    analysis["candidate"] = candidate
    analysis["baseline_repeatability"] = classify_repeatability(baseline, policy)
    analysis["candidate_repeatability"] = classify_repeatability(candidate, policy)
    confidence_level = float(policy["confidence_level"])
    analysis["baseline_mean_ci"] = mean_confidence_interval(baseline, confidence_level)
    analysis["candidate_mean_ci"] = mean_confidence_interval(candidate, confidence_level)
    analysis["difference_ci"] = difference_confidence_interval(baseline, candidate, confidence_level)

    if baseline["used"] > 0 and candidate["used"] > 0:
        delta = candidate["mean"] - baseline["mean"]
        analysis["delta"] = delta
        if baseline["mean"] != 0.0 and math.isfinite(delta):
            analysis["percent_change"] = delta / baseline["mean"] * 100.0

    comparable = not mismatches and not analysis["environment_mismatches"]
    analysis["comparable"] = comparable
    threshold = record["primary_metric"].get("minimum_practical_difference")
    analysis["practical_threshold_configured"] = threshold is not None
    minimum = max(1, int(policy["minimum_attempts"]))

    if not comparable:
        decision = "not_comparable"
    elif baseline["used"] < minimum or candidate["used"] < minimum:
        decision = "insufficient_data"
        analysis["notes"].append("minimum attempt count not met in one or both arms")
    elif "high_variability" in (analysis["baseline_repeatability"], analysis["candidate_repeatability"]):
        decision = "inconclusive"
        analysis["notes"].append("high run-to-run variability prevents a reliable comparison")
    elif not analysis["difference_ci"].get("valid"):
        decision = "insufficient_data"
        analysis["notes"].append("difference confidence interval could not be computed")
    else:
        ci = analysis["difference_ci"]
        excludes_zero = ci["lower"] > 0.0 or ci["upper"] < 0.0
        direction = record["primary_metric"]["direction"]
        if threshold is None:
            decision = "inconclusive"
            analysis["notes"].append("no minimum practical difference configured")
        elif direction == "not_ordered":
            decision = "inconclusive"
            analysis["notes"].append("primary metric has no ordered direction")
        else:
            magnitude = abs(analysis["delta"])
            if magnitude < float(threshold):
                decision = "no_practical_difference"
                analysis["notes"].append("observed difference is below the practical threshold")
            elif not excludes_zero:
                decision = "inconclusive"
                analysis["notes"].append("confidence interval includes zero")
            else:
                analysis["practical_significance"] = True
                better = analysis["delta"] < 0.0 if direction == "lower_is_better" else analysis["delta"] > 0.0
                decision = "improvement" if better else "regression"
    analysis["decision"] = decision

    independent = record["record_class"] == "independently_verified"
    internal_or_independent = _record_class_allows_high(record)
    both_repeatable = (
        analysis["baseline_repeatability"] == "repeatable"
        and analysis["candidate_repeatability"] == "repeatable"
    )
    evidence_decision = decision in ("improvement", "regression")
    if record["record_class"] == "synthetic_fixture":
        analysis["confidence"] = "low"
        analysis["evidence"] = "mathematically_feasible"
    elif (
        independent
        and evidence_decision
        and both_repeatable
        and analysis["difference_ci"].get("valid")
        and analysis["practical_significance"]
    ):
        analysis["confidence"] = "high"
        analysis["evidence"] = "independently_validated"
    elif (
        internal_or_independent
        and decision not in ("insufficient_data", "not_comparable")
        and analysis["difference_ci"].get("valid")
    ):
        analysis["confidence"] = "medium"
        analysis["evidence"] = "empirically_evaluated"
    else:
        analysis["confidence"] = "low"
        analysis["evidence"] = (
            "mathematically_feasible" if record["record_class"] == "synthetic_fixture"
            else "empirically_evaluated"
        )

    if decision in ("improvement", "regression") and independent:
        analysis["evidence"] = (
            "release_eligible" if is_release_eligible(record, analysis) else "independently_validated"
        )

    limitations = list(record.get("limitations", []))
    for item in (
        "t-based intervals assume approximately independent runs; autocorrelation and order effects are not modeled",
        "repeatability CV thresholds are configurable provisional defaults, not validated universal limits",
    ):
        if item not in limitations:
            limitations.append(item)
    if policy.get("exclude_outliers") and (
        baseline.get("outlier_indices") or candidate.get("outlier_indices")
    ):
        note = "outlier attempts were excluded according to policy"
        if note not in analysis["notes"]:
            analysis["notes"].append(note)
    analysis["limitations"] = limitations
    return analysis


def make_report(record: Dict[str, Any], policy_overrides: Optional[Dict[str, Any]] = None,
                protocol: Optional[Dict[str, Any]] = None) -> Dict[str, Any]:
    analysis = compare_record(record, policy_overrides, protocol)
    report: Dict[str, Any] = {
        "record_type": "benchmark_report",
        "schema_version": 1,
        "benchmark_record_id": record.get("benchmark_record_id"),
        "protocol_id": record.get("protocol_id"),
        "protocol_version": record.get("protocol_version"),
        "discipline": record.get("discipline"),
        "record_class": record.get("record_class"),
        "verification_status": record.get("verification_status"),
        "revision": record.get("revision"),
        "provenance": record.get("provenance"),
        "game": record.get("game"),
        "vehicle": record.get("vehicle"),
        "tunes": record.get("tunes"),
        "environment": record.get("environment"),
        "primary_metric": record.get("primary_metric"),
        "auxiliary_metrics": record.get("auxiliary_metrics", []),
        "baseline_attempts": record.get("baseline_attempts", []),
        "candidate_attempts": record.get("candidate_attempts", []),
        "analysis": analysis,
        "limitations": record.get("limitations", []),
        "notes": record.get("notes", []),
        "content_sha256": content_hash(record),
    }
    if protocol is not None:
        report["protocol"] = {
            "title": protocol.get("title"),
            "objective": protocol.get("objective"),
            "test_environment": protocol.get("test_environment"),
            "procedure_steps": protocol.get("procedure_steps"),
        }
    if record.get("record_class") == "synthetic_fixture":
        report["evidence_notice"] = "SYNTHETIC FIXTURE - NOT REAL-GAME EVIDENCE"
    else:
        report["evidence_notice"] = (
            "Results are the attempts recorded in this file; no fresh in-game run is implied by this report."
        )
    return report


def _fmt(value: Any, digits: int = 4) -> str:
    if value is None:
        return "n/a"
    if isinstance(value, bool):
        return "yes" if value else "no"
    if isinstance(value, (int, float)):
        if not math.isfinite(float(value)):
            return "n/a"
        return f"{float(value):.{digits}f}".rstrip("0").rstrip(".") if isinstance(value, float) else str(value)
    return str(value)


def render_markdown(report: Dict[str, Any]) -> str:
    record = report
    analysis = report["analysis"]
    lines: List[str] = []
    if record.get("record_class") == "synthetic_fixture":
        lines.append("> **SYNTHETIC FIXTURE - NOT REAL-GAME EVIDENCE.** This report is generated from synthetic test data.")
        lines.append("")
    lines.append(f"# Vectrune Benchmark Report: {record.get('benchmark_record_id')}")
    lines.append("")
    lines.append(f"- Protocol: `{record.get('protocol_id')}` v{record.get('protocol_version')}")
    lines.append(f"- Discipline: `{record.get('discipline')}`")
    lines.append(f"- Record class: `{record.get('record_class')}`")
    lines.append(f"- Validation status: `{record.get('verification_status')}`")
    lines.append(f"- Revision: {record.get('revision')}")
    lines.append(f"- Evidence notice: {report.get('evidence_notice', 'n/a')}")
    if report.get("protocol"):
        lines.append(f"- Objective: {report['protocol'].get('objective')}")
    lines.append("")

    game = record.get("game", {})
    env = record.get("environment", {})
    lines.append("## Game and vehicle")
    lines.append("")
    lines.append(f"- Game: `{game.get('game_id')}` version `{game.get('game_version')}`")
    lines.append(f"- Vehicle: `{record['vehicle']['baseline']['vehicle_id']}`")
    lines.append(f"- Installed upgrades: {', '.join(record['vehicle']['baseline']['installed_upgrades']) or 'stock (none)'}")
    lines.append(f"- Vehicle configuration hash: `{record['vehicle']['baseline']['configuration_hash']}`")
    lines.append(f"- Test location: {env.get('track_or_location')} / {env.get('route_or_corner')}")
    lines.append(f"- Conditions: weather={env.get('weather')}, surface={env.get('surface')}, assists={env.get('driving_assists')}, controller={env.get('controller_configuration')}, driver={env.get('driver_id')}")
    lines.append(f"- Measurement source: {env.get('measurement_source')}; procedure v{env.get('test_procedure_version')}")
    lines.append("")

    lines.append("## Tunes")
    lines.append("")
    for arm in ("baseline", "candidate"):
        tune = record["tunes"][arm]
        lines.append(f"**{arm.title()}**: `{tune['tune_id']}` hash `{tune['tune_hash']}`; algorithm `{tune['algorithm_version']}`; dataset `{tune['dataset_version']}`")
        for param in tune.get("parameters", []):
            lines.append(f"- {param['parameter_id']}: {_fmt(param['value'], 6)} {param['unit']}")
        lines.append("")

    metric = record["primary_metric"]
    lines.append("## Benchmark objective and metric")
    lines.append("")
    lines.append(f"- Primary metric: `{metric['metric_id']}` ({metric['unit']}, {metric['direction']})")
    lines.append(f"- Minimum practical difference: {_fmt(metric.get('minimum_practical_difference'))} ({metric.get('threshold_basis')})")
    aux = record.get("auxiliary_metrics") or []
    if aux:
        lines.append("- Auxiliary metrics: " + ", ".join(f"`{m['metric_id']}` ({m['unit']})" for m in aux))
    lines.append("")

    lines.append("## Individual test runs")
    lines.append("")
    for arm_name, arm_label in (("baseline_attempts", "Baseline"), ("candidate_attempts", "Candidate")):
        lines.append(f"**{arm_label}**")
        lines.append("")
        lines.append("| attempt | run | valid | value | exclusion reason |")
        lines.append("|---|---|---|---|---|")
        for attempt in record.get(arm_name, []):
            value = attempt.get("measurements", {}).get(metric["metric_id"])
            lines.append(
                f"| {attempt.get('attempt_id')} | {attempt.get('run_number')} | {_fmt(attempt.get('valid'))} "
                f"| {_fmt(value)} | {attempt.get('exclusion_reason') or ''} |"
            )
        lines.append("")

    lines.append("## Aggregate results and variability")
    lines.append("")
    lines.append("| arm | total | valid | used | mean | median | stddev | min | max | range | CV | outliers |")
    lines.append("|---|---|---|---|---|---|---|---|---|---|---|---|")
    for key in ("baseline", "candidate"):
        stats = analysis.get(key, {})
        outliers = ", ".join(str(i) for i in stats.get("outlier_indices", [])) or "-"
        lines.append(
            f"| {key} | {stats.get('total', 0)} | {stats.get('valid', 0)} | {stats.get('used', 0)} "
            f"| {_fmt(stats.get('mean'))} | {_fmt(stats.get('median'))} | {_fmt(stats.get('stddev'))} "
            f"| {_fmt(stats.get('minimum'))} | {_fmt(stats.get('maximum'))} | {_fmt(stats.get('range'))} "
            f"| {_fmt(stats.get('cv'))} | {outliers} |"
        )
    lines.append("")
    ci = analysis.get("difference_ci", {})
    lines.append(f"- Mean difference (candidate - baseline): {_fmt(analysis.get('delta'))} {metric['unit']}")
    if analysis.get("percent_change") is not None:
        lines.append(f"- Percent change: {_fmt(analysis.get('percent_change'), 2)}% (same unit; negative means lower)")
    else:
        lines.append("- Percent change: n/a (baseline mean zero or unavailable)")
    lines.append(f"- Difference confidence interval ({_fmt(ci.get('confidence_level'), 2)}): {_fmt(ci.get('lower'))} to {_fmt(ci.get('upper'))} {metric['unit']} (valid={_fmt(ci.get('valid'))}, method={ci.get('method', 'n/a')})")
    lines.append(f"- Repeatability: baseline=`{analysis.get('baseline_repeatability')}`, candidate=`{analysis.get('candidate_repeatability')}`")
    lines.append(f"- Practical significance: {_fmt(analysis.get('practical_significance'))}")
    lines.append(f"- Decision: `{analysis.get('decision')}`")
    lines.append(f"- Confidence: `{analysis.get('confidence')}`")
    lines.append(f"- Evidence level: `{analysis.get('evidence')}`")
    lines.append("")

    lines.append("## Measured results versus model estimates")
    lines.append("")
    if record.get("record_class") == "synthetic_fixture":
        lines.append("The attempt values above are synthetic test fixtures. They are **not** measured in-game results and **not** model predictions of a real vehicle.")
    else:
        lines.append("The attempt values above are observations supplied by the record provenance. No engine-generated estimate is presented as a measured outcome.")
    lines.append("")

    lines.append("## Known limitations")
    lines.append("")
    for limitation in analysis.get("limitations", record.get("limitations", [])):
        lines.append(f"- {limitation}")
    lines.append("")
    if analysis.get("notes"):
        lines.append("## Analysis notes")
        lines.append("")
        for note in analysis["notes"]:
            lines.append(f"- {note}")
        lines.append("")
    if analysis.get("validation_errors"):
        lines.append("## Validation errors")
        lines.append("")
        for error in analysis["validation_errors"]:
            lines.append(f"- {error}")
        lines.append("")
    return "\n".join(lines).rstrip() + "\n"


def build_calibration_dataset(records: List[Dict[str, Any]],
                              policy_overrides: Optional[Dict[str, Any]] = None) -> Dict[str, Any]:
    policy = policy_from(policy_overrides)
    included: List[Dict[str, Any]] = []
    excluded_ids: List[str] = []
    exclusion_reasons: List[str] = []
    all_release = True
    for record in records:
        record_id = record.get("benchmark_record_id", "unknown")
        analysis = compare_record(record, policy)
        eligible = (
            record.get("record_class") == "independently_verified"
            and record.get("verification_status") == "independently_verified"
            and str(record.get("provenance", {}).get("second_check") or "").strip() != ""
            and analysis.get("comparable")
            and not analysis.get("validation_errors")
            and analysis.get("decision") in ("improvement", "regression")
            and analysis.get("practical_significance")
            and analysis.get("difference_ci", {}).get("valid")
        )
        if eligible:
            included.append(record)
            if not is_release_eligible(record, analysis):
                all_release = False
        else:
            excluded_ids.append(record_id)
            if record.get("record_class") == "synthetic_fixture":
                reason = "synthetic fixture is never calibration evidence"
            elif record.get("record_class") == "community_observation":
                reason = "community observation is not verified calibration evidence"
            elif record.get("record_class") == "unverified_user_submission":
                reason = "unverified user submission is not calibration evidence"
            elif record.get("record_class") == "internal_observation":
                reason = "internal observation requires independent verification"
            else:
                reason = f"comparison is not eligible: decision={analysis.get('decision')}"
            exclusion_reasons.append(f"{record_id}: {reason}")

    included.sort(key=lambda r: r.get("benchmark_record_id", ""))
    excluded_ids.sort()
    algorithm_versions = sorted({
        record["tunes"][arm]["algorithm_version"]
        for record in included for arm in ("baseline", "candidate")
    })
    protocol_versions = sorted({
        f"{record['protocol_id']}@{record['environment']['test_procedure_version']}"
        for record in included
    })
    included_ids = [record["benchmark_record_id"] for record in included]
    source_records = [
        {
            "benchmark_record_id": record["benchmark_record_id"],
            "revision": record["revision"],
            "content_sha256": content_hash(record),
        }
        for record in included
    ]
    canonical = {
        "included": included_ids,
        "algorithm_versions": algorithm_versions,
        "protocol_versions": protocol_versions,
        "source_record_hashes": [item["content_sha256"] for item in source_records],
    }
    dataset_version = "cal-" + content_hash(canonical)[:32]
    limitations: List[str] = []
    if not included:
        limitations.append("no independently verified eligible benchmark records; calibration dataset is empty")
    elif not all_release:
        limitations.append("included evidence is not fully release eligible; confidence, repeatability, or second checks are incomplete")
    else:
        limitations.append("release eligibility still depends on held-out validation and documented limitations")
    return {
        "record_type": "calibration_dataset",
        "schema_version": 1,
        "dataset_version": dataset_version,
        "release_eligible": bool(included) and all_release,
        "included_benchmark_ids": included_ids,
        "excluded_benchmark_ids": excluded_ids,
        "exclusion_reasons": exclusion_reasons,
        "algorithm_versions": algorithm_versions,
        "protocol_versions": protocol_versions,
        "source_records": source_records,
        "limitations": limitations,
    }


SUPPORT_RANK_TEXT = {"full": 3, "partial": 2, "estimated": 1, "unsupported": 0}
SUPPORT_RANK_INT = {0: 3, 1: 2, 2: 1, 3: 0}
CONFIDENCE_RANK_TEXT = {"high": 3, "medium": 2, "low": 1}
CONFIDENCE_RANK_INT = {0: 1, 1: 2, 2: 3}


def _support_rank(value: Any) -> Optional[int]:
    if isinstance(value, str):
        return SUPPORT_RANK_TEXT.get(value)
    if isinstance(value, int) and not isinstance(value, bool):
        return SUPPORT_RANK_INT.get(value)
    return None


def _confidence_rank(value: Any) -> Optional[int]:
    if isinstance(value, str):
        return CONFIDENCE_RANK_TEXT.get(value)
    if isinstance(value, int) and not isinstance(value, bool):
        return CONFIDENCE_RANK_INT.get(value)
    return None


def compare_tune_snapshots(previous: Dict[str, Any], current: Dict[str, Any],
                           tolerance: float = 1e-9) -> Dict[str, Any]:
    report: Dict[str, Any] = {
        "record_type": "tune_regression_report",
        "previous_fingerprint": content_hash(previous),
        "current_fingerprint": content_hash(current),
        "regression_detected": False,
        "parameter_changes": [],
        "support_changes": [],
        "confidence_changes": [],
        "new_violations": [],
        "current_violations": len(current.get("violations", [])),
        "missing_input_changes": [],
        "notes": [],
    }
    prev_params = {p["parameter_id"]: p for p in previous.get("parameters", []) if isinstance(p, dict) and "parameter_id" in p}
    curr_params = {p["parameter_id"]: p for p in current.get("parameters", []) if isinstance(p, dict) and "parameter_id" in p}
    for pid in sorted(set(prev_params) | set(curr_params)):
        before = prev_params.get(pid)
        after = curr_params.get(pid)
        present_before = before is not None
        present_after = after is not None
        before_value = float(before.get("value", 0.0)) if before else 0.0
        after_value = float(after.get("value", 0.0)) if after else 0.0
        delta = after_value - before_value
        changed = (present_before != present_after) or (present_before and present_after and abs(delta) > tolerance)
        if changed:
            report["parameter_changes"].append({
                "parameter_id": pid,
                "present_before": present_before,
                "present_after": present_after,
                "before": before_value,
                "after": after_value,
                "delta": delta,
            })
        if present_before != present_after:
            report["regression_detected"] = True
        if before and after:
            before_support = _support_rank(before.get("support"))
            after_support = _support_rank(after.get("support"))
            if before_support is not None and after_support is not None and after_support < before_support:
                report["support_changes"].append(pid)
                report["regression_detected"] = True
            before_conf = _confidence_rank(before.get("confidence"))
            after_conf = _confidence_rank(after.get("confidence"))
            if before_conf is not None and after_conf is not None and after_conf < before_conf:
                report["confidence_changes"].append(pid)
                report["regression_detected"] = True

    previous_missing = set(previous.get("missing_inputs", []) or [])
    current_missing = set(current.get("missing_inputs", []) or [])
    for item in sorted(current_missing - previous_missing):
        report["missing_input_changes"].append("added_missing:" + str(item))
        report["regression_detected"] = True
    for item in sorted(previous_missing - current_missing):
        report["missing_input_changes"].append("resolved_missing:" + str(item))

    previous_violations = {
        (v.get("parameter_id"), v.get("reason"))
        for v in previous.get("violations", []) if isinstance(v, dict)
    }
    current_violations = [v for v in current.get("violations", []) if isinstance(v, dict)]
    report["new_violations"] = [
        v for v in current_violations if (v.get("parameter_id"), v.get("reason")) not in previous_violations
    ]
    if current_violations:
        report["regression_detected"] = True

    if report["parameter_changes"]:
        report["notes"].append("tune parameters changed; check constraint and benchmark evidence before release")
        report["regression_detected"] = True
    if previous.get("algorithm_version") != current.get("algorithm_version"):
        report["notes"].append(
            f"algorithm version changed: {previous.get('algorithm_version')} -> {current.get('algorithm_version')}; "
            "stored evidence requires manual re-test"
        )
    if report["regression_detected"]:
        report["notes"].append("regression indicators detected; do not promote without review")
    return report


TELEMETRY_METRIC_MAP = {
    "time_0_100_kmh": "launch_0_100_kmh_s",
    "braking_distance_100_0_m": "braking_distance_100_0_m",
    "braking_time_100_0_s": "braking_time_100_0_s",
    "max_speed_kmh": "max_speed_kmh",
    "peak_wheelspin_slip_ratio": "peak_wheelspin_slip_ratio",
    "gear_transition_count": "gear_transition_count",
    "best_lap_s": "best_lap_s",
    "last_lap_s": "last_lap_s",
    "max_lateral_accel_m_s2": "max_lateral_accel_m_s2",
    "max_yaw_rate_rad_s": "max_yaw_rate_rad_s",
    "suspension_travel_max_m": "suspension_travel_max_m",
}


def validate_telemetry_link(record: Dict[str, Any], session: Dict[str, Any]) -> Dict[str, Any]:
    """Validate the relationship between a telemetry summary and a benchmark record.

    Telemetry-derived primary metrics require a complete telemetry session whose
    matching derived metric is available. Manual/synthetic benchmark sources may
    reference a telemetry summary informationally.
    """
    errors: List[str] = []
    warnings: List[str] = []
    errors.extend(validate_record(record))
    errors.extend(schema_errors(session, "telemetry-session.schema.json"))
    if errors:
        return {
            "record_type": "telemetry_benchmark_link",
            "benchmark_record_id": record.get("benchmark_record_id"),
            "valid": False,
            "uses_telemetry": False,
            "errors": errors,
            "warnings": warnings,
        }
    source = str(record.get("environment", {}).get("measurement_source", "")).lower()
    uses_telemetry = any(token in source for token in ("telemetry", "data out", "data_out"))
    completeness = session.get("completeness", {})
    if session.get("source", {}).get("valid_packet_count", 0) <= 0:
        errors.append("telemetry session has no valid packets")
    primary = record.get("primary_metric", {}).get("metric_id")
    mapped = TELEMETRY_METRIC_MAP.get(primary)
    if uses_telemetry:
        if not completeness.get("complete"):
            flags = ", ".join(completeness.get("flags", [])) or "unknown"
            errors.append(f"telemetry session is incomplete: {flags}")
        if mapped:
            derived = session.get("derived_metrics", {}).get(mapped)
            if derived is None:
                errors.append(f"telemetry summary lacks derived metric {mapped!r}")
            elif not derived.get("available"):
                errors.append(f"derived telemetry metric {mapped!r} is unavailable for primary metric {primary!r}")
            elif derived.get("unit_status") == "community_unverified":
                warnings.append(
                    f"derived telemetry metric {mapped!r} uses community-documented units; confirm before release"
                )
        else:
            warnings.append(
                f"no automatic telemetry mapping for primary metric {primary!r}; manual cross-check required"
            )
    else:
        warnings.append("benchmark measurement_source is not telemetry; telemetry link is informational only")
    return {
        "record_type": "telemetry_benchmark_link",
        "schema_version": 1,
        "benchmark_record_id": record.get("benchmark_record_id"),
        "primary_metric": primary,
        "derived_metric_checked": mapped if uses_telemetry else None,
        "uses_telemetry": uses_telemetry,
        "telemetry_layouts": session.get("source", {}).get("layouts", []),
        "telemetry_complete": completeness.get("complete"),
        "valid": not errors,
        "errors": errors,
        "warnings": warnings,
    }


def check_stored_analysis(record: Dict[str, Any], policy_overrides: Optional[Dict[str, Any]] = None) -> Dict[str, Any]:
    """Recompute a stored benchmark record's analysis and compare it with any saved analysis."""
    analysis = compare_record(record, policy_overrides)
    stored = record.get("analysis")
    report: Dict[str, Any] = {
        "record_type": "benchmark_analysis_regression",
        "benchmark_record_id": record.get("benchmark_record_id"),
        "recomputed": {
            "decision": analysis.get("decision"),
            "confidence": analysis.get("confidence"),
            "delta": analysis.get("delta"),
            "comparable": analysis.get("comparable"),
        },
        "stored_analysis_present": isinstance(stored, dict),
        "changes": [],
        "regression_detected": False,
        "requires_manual_retest": False,
        "notes": [
            "recomputing a stored record is not a fresh in-game run",
            "any tune or algorithm change not represented by stored independently verified evidence requires manual in-game re-test",
        ],
    }
    if not isinstance(stored, dict):
        return report
    for key in ("decision", "confidence", "comparable"):
        if stored.get(key) != analysis.get(key):
            report["changes"].append(f"{key}: {stored.get(key)!r} -> {analysis.get(key)!r}")
    stored_delta = stored.get("delta")
    if is_number(stored_delta) and abs(float(stored_delta) - float(analysis.get("delta", 0.0))) > 1e-9:
        report["changes"].append(f"delta: {stored_delta!r} -> {analysis.get('delta')!r}")
        report["regression_detected"] = True
    if any(change.startswith(("decision:", "confidence:")) for change in report["changes"]):
        report["regression_detected"] = True
    return report
