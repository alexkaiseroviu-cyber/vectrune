#!/usr/bin/env python3
"""Versioned dataset import/export and field-level completeness reports.

The JSON records remain the source of truth. This module does not invent values:
a missing or unknown cell is reported as missing, and synthetic fixtures remain
blocked by the validator's ship mode.
"""
import argparse
import hashlib
import json
import pathlib
import sys

import validate_data as vd

MANIFEST_NAMES = {"MANIFEST.json", "dataset-manifest.json"}


def _record_paths(directory):
    return [
        path for path in sorted(pathlib.Path(directory).rglob("*.json"))
        if path.name not in MANIFEST_NAMES
    ]


def _record_key(doc):
    record_type = doc.get("record_type")
    game_id = doc.get("game_id")
    if record_type == "game":
        return record_type, game_id
    if record_type == "vehicle":
        return record_type, game_id, doc.get("vehicle_id")
    if record_type == "upgrade":
        return record_type, game_id, doc.get("upgrade_id")
    if record_type == "rule":
        return record_type, game_id, doc.get("rule_id")
    if record_type == "range":
        return record_type, game_id, doc.get("control_id")
    return record_type, game_id, doc.get("record_id")


def load_records(directory):
    records = []
    for path in _record_paths(directory):
        doc = json.loads(path.read_text())
        records.append((path, doc))
    return records


def build_manifest(directory, dataset_version=None):
    entries = []
    for path, doc in load_records(directory):
        entries.append({
            "path": str(path.relative_to(directory)),
            "record_type": doc.get("record_type"),
            "key": _record_key(doc),
            "revision": doc.get("revision", 1),
            "sha256": hashlib.sha256(path.read_bytes()).hexdigest(),
        })
    canonical_entries = [
        {key: value for key, value in entry.items() if key != "path"}
        for entry in entries
    ]
    canonical = json.dumps(canonical_entries, sort_keys=True, separators=(",", ":")).encode()
    content_hash = hashlib.sha256(canonical).hexdigest()
    return {
        "record_type": "dataset",
        "schema_version": 1,
        "dataset_version": dataset_version or f"sha256-{content_hash}",
        "content_hash": content_hash,
        "records": entries,
    }


def import_dataset(directory, expected_version=None, ship=False):
    directory = pathlib.Path(directory)
    issues = vd.validate_dir(directory, ship=ship)
    manifest = build_manifest(directory)
    manifest_path = directory / "dataset-manifest.json"
    if manifest_path.exists():
        stored = json.loads(manifest_path.read_text())
        if stored.get("dataset_version"):
            manifest["dataset_version"] = stored["dataset_version"]
        if stored.get("content_hash") and stored["content_hash"] != manifest["content_hash"]:
            issues.append(vd.Issue(
                rule="VER-002", file=str(manifest_path), path="content_hash",
                message="dataset content does not match the stored manifest hash",
            ))
    if expected_version is not None and manifest["dataset_version"] != expected_version:
        issues.append(vd.Issue(
            rule="VER-001", file=str(directory), path="dataset_version",
            message=f"expected {expected_version!r}, got {manifest['dataset_version']!r}",
        ))
    return manifest, issues


def export_dataset(records, directory, dataset_version):
    directory = pathlib.Path(directory)
    directory.mkdir(parents=True, exist_ok=True)
    seen = set()
    for doc in records:
        key = _record_key(doc)
        if key in seen:
            raise ValueError(f"duplicate record key: {key}")
        seen.add(key)
        record_type = doc.get("record_type", "record")
        record_id = next((part for part in reversed(key) if part is not None), "record")
        safe_id = "".join(c if c.isalnum() or c in "-_." else "_" for c in str(record_id))
        path = directory / f"{record_type}_{safe_id}.json"
        path.write_text(json.dumps(doc, indent=2, sort_keys=True) + "\n")
    manifest = build_manifest(directory, dataset_version=dataset_version)
    (directory / "dataset-manifest.json").write_text(
        json.dumps(manifest, indent=2, sort_keys=True) + "\n"
    )
    return manifest, vd.validate_dir(directory)


def _cell_state(cell):
    if not isinstance(cell, dict) or cell.get("value") is None:
        return "missing", False
    provenance = cell.get("provenance") or []
    if not provenance:
        return "missing", False
    estimated = False
    for item in provenance:
        status = item.get("verification_status")
        if status in (None, "unknown"):
            return "missing", False
        if status in {
            "estimate", "observed_unchecked", "licensed_unverified", "community_unverified"
        }:
            estimated = True
    return ("estimated" if estimated else "verified"), False


def _curve_state(curve):
    if not isinstance(curve, list) or not curve:
        return "missing", False
    states = [_cell_state(point.get("value")) for point in curve if isinstance(point, dict)]
    if len(states) != len(curve) or any(state == "missing" for state, _ in states):
        return "missing", False
    if any(state == "estimated" for state, _ in states):
        return "estimated", False
    return "verified", False


def _cells_state(cells):
    if not isinstance(cells, list) or not cells:
        return "missing", False
    states = [_cell_state(cell) for cell in cells]
    if any(state == "missing" for state, _ in states):
        return "missing", False
    if any(state == "estimated" for state, _ in states):
        return "estimated", False
    return "verified", False


def _vehicle_value(doc, field):
    if field in {"weight_kg", "front_weight_pct", "power_w"}:
        return doc.get("stock", {}).get(field)
    return doc.get(field)


REQUIRED_VEHICLE_FIELDS = (
    "weight_kg", "front_weight_pct", "power_w", "torque_nm", "drivetrain",
    "front_tire_size", "rear_tire_size", "front_tire_compound", "rear_tire_compound",
    "gear_count", "gear_ratios", "final_drive_ratio", "tire_diameter_m", "redline_rpm",
    "power_curve", "torque_curve", "suspension", "differential", "brakes", "aero",
)

CALCULATION_REQUIREMENTS = {
    "tires": (
        "weight_kg", "front_weight_pct", "drivetrain", "front_tire_size",
        "rear_tire_size", "front_tire_compound", "rear_tire_compound",
    ),
    "gearing": (
        "power_curve", "torque_curve", "redline_rpm", "gear_count", "gear_ratios",
        "final_drive_ratio", "tire_diameter_m", "weight_kg",
    ),
    "springs": ("weight_kg", "front_weight_pct", "suspension"),
    "damping": ("weight_kg", "front_weight_pct", "suspension"),
    "alignment": ("front_tire_size", "rear_tire_size", "suspension"),
    "anti_roll_bars": ("front_weight_pct", "suspension", "drivetrain"),
    "aero": ("aero", "front_weight_pct"),
    "brakes": ("weight_kg", "front_weight_pct", "drivetrain", "brakes"),
    "differential": ("drivetrain", "differential"),
}


def _field_state(doc, field):
    if field in {"power_curve", "torque_curve"}:
        return _curve_state(doc.get(field))
    if field == "gear_ratios":
        return _cells_state(doc.get(field))
    if field == "drivetrain":
        value = doc.get(field)
        if not value:
            return "missing", False
        return ("estimated" if value == "unknown" else "verified"), False
    return _cell_state(_vehicle_value(doc, field))


def completeness_report(records):
    vehicles = []
    for _, doc in records:
        if doc.get("record_type") != "vehicle":
            continue
        missing = []
        estimated = []
        for field in REQUIRED_VEHICLE_FIELDS:
            state, _ = _field_state(doc, field)
            if state == "missing":
                missing.append(field)
            elif state == "estimated":
                estimated.append(field)
        calculations = {}
        for calculation, requirements in CALCULATION_REQUIREMENTS.items():
            states = [_field_state(doc, field)[0] for field in requirements]
            missing_count = states.count("missing")
            if missing_count == len(states):
                support = "unsupported"
            elif missing_count:
                support = "partial"
            elif "estimated" in states:
                support = "estimated"
            else:
                support = "full"
            calculations[calculation] = {
                "support": support,
                "missing_fields": [field for field, state in zip(requirements, states) if state == "missing"],
            }
        vehicles.append({
            "vehicle_id": doc.get("vehicle_id"),
            "game_id": doc.get("game_id"),
            "missing_fields": missing,
            "estimated_fields": estimated,
            "complete": not missing,
            "calculations": calculations,
        })
    return {
        "summary": {
            "vehicles": len(vehicles),
            "complete": sum(1 for vehicle in vehicles if vehicle["complete"]),
            "incomplete": sum(1 for vehicle in vehicles if not vehicle["complete"]),
        },
        "vehicles": vehicles,
    }


def main(argv=None):
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("directory", help="directory containing JSON records")
    parser.add_argument("--expected-version")
    parser.add_argument("--ship", action="store_true")
    parser.add_argument("--report", action="store_true", help="emit field completeness instead of a manifest")
    args = parser.parse_args(argv)
    if args.report:
        report = completeness_report(load_records(args.directory))
    else:
        manifest, issues = import_dataset(args.directory, args.expected_version, args.ship)
        report = {"manifest": manifest, "errors": len(issues), "issues": issues}
    print(json.dumps(report, indent=2, sort_keys=True))
    return 1 if not args.report and report.get("errors") else 0


if __name__ == "__main__":
    sys.exit(main())
