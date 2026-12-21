#!/usr/bin/env python3
"""Vectrune data validator (Phase 2).

Checks each record against its JSON Schema, then applies the provenance rules
in docs/phase-1/17-data-provenance-policy.md. Cross-record checks cover
duplicates, unknown game references, and range consistency.

Dev mode (default) accepts synthetic and unverified records so that pipeline
tests can run. Ship mode (--ship) rejects anything that is not verified.

Rule IDs:
  SCHEMA-001  JSON Schema violation
  PROV-001    value present without provenance
  PROV-002    value present with verification_status "unknown"
  PROV-003    verified_in_game without second_check
  SHIP-001    unverified or synthetic source in ship mode
  CONF-001    unresolved conflict in ship mode
  RNG-001     range min >= max
  RNG-002     range step <= 0
  RNG-003     range step larger than span
  DUP-001     duplicate record key
  REF-001     record references an unknown game_id
"""
import argparse
import json
import pathlib
import sys

from jsonschema import Draft202012Validator, FormatChecker

ROOT = pathlib.Path(__file__).resolve().parents[1]
SCHEMA_DIR = ROOT / "data" / "schema"
SHIP_OK_STATUS = {"verified_in_game", "verified_official"}
SHIP_BLOCKED_SOURCE = {"synthetic_test", "third_party_guide", "community_submission", "derived_estimate"}


class Issue(dict):
    pass


def _issue(rule, file, path, message):
    return Issue(rule=rule, file=str(file), path=path, message=message)


def _load_schemas():
    schemas = {}
    for p in SCHEMA_DIR.glob("*.schema.json"):
        doc = json.loads(p.read_text())
        schemas[doc["properties"]["record_type"]["const"]] = Draft202012Validator(doc, format_checker=FormatChecker())
    return schemas


def _check_provenance(issues, file, path, provs, value_present, ship):
    if value_present and not provs:
        issues.append(_issue("PROV-001", file, path, "value present without provenance"))
        return
    for i, p in enumerate(provs or []):
        here = f"{path}.provenance[{i}]"
        status = p.get("verification_status")
        if value_present and status == "unknown":
            issues.append(_issue("PROV-002", file, here, "value present but verification_status is unknown"))
        if status == "verified_in_game" and p.get("second_check") is None:
            issues.append(_issue("PROV-003", file, here, "verified_in_game requires second_check"))
        if ship and value_present:
            if status not in SHIP_OK_STATUS:
                issues.append(_issue("SHIP-001", file, here, f"status '{status}' is not shippable"))
            if p.get("source_type") in SHIP_BLOCKED_SOURCE:
                issues.append(_issue("SHIP-001", file, here, f"source_type '{p.get('source_type')}' is not shippable"))
            if p.get("conflict_with"):
                issues.append(_issue("CONF-001", file, here, "unresolved conflict_with"))


def _walk_cells(obj, path=""):
    """Yield (path, cell) for every dict that looks like a value cell."""
    if isinstance(obj, dict):
        if "value" in obj and "provenance" in obj and "unit" in obj:
            yield path, obj
            return
        for k, v in obj.items():
            yield from _walk_cells(v, f"{path}.{k}" if path else k)
    elif isinstance(obj, list):
        for i, v in enumerate(obj):
            yield from _walk_cells(v, f"{path}[{i}]")


def validate_paths(paths, ship=False):
    schemas = _load_schemas()
    issues = []
    records = []
    for path in paths:
        path = pathlib.Path(path)
        try:
            doc = json.loads(path.read_text())
        except json.JSONDecodeError as e:
            issues.append(_issue("SCHEMA-001", path, "", f"invalid JSON: {e}"))
            continue
        rtype = doc.get("record_type")
        if rtype not in schemas:
            issues.append(_issue("SCHEMA-001", path, "record_type", f"unknown record_type {rtype!r}"))
            continue
        for err in sorted(schemas[rtype].iter_errors(doc), key=lambda e: list(e.path)):
            issues.append(_issue("SCHEMA-001", path, "/".join(str(x) for x in err.path), err.message))
        records.append((path, doc))

    # Provenance rules, applied per value cell.
    for path, doc in records:
        if doc.get("record_type") == "range":
            _check_provenance(issues, path, "range", doc.get("provenance", []), True, ship)
            continue
        if doc.get("record_type") in ("game", "upgrade", "rule"):
            _check_provenance(issues, path, doc.get("record_type"), doc.get("provenance", []), True, ship)
        for cpath, cell in _walk_cells(doc):
            value_present = cell.get("value") is not None
            _check_provenance(issues, path, cpath, cell.get("provenance", []), value_present, ship)

    # Cross-record rules.
    game_ids = {d["game_id"] for _, d in records if d.get("record_type") == "game"}
    seen = {}
    for path, doc in records:
        rtype = doc.get("record_type")
        if rtype == "game":
            key = ("game", doc["game_id"])
        elif rtype == "vehicle":
            key = ("vehicle", doc["game_id"], doc["vehicle_id"])
        elif rtype == "upgrade":
            key = ("upgrade", doc["game_id"], doc["upgrade_id"])
        elif rtype == "rule":
            key = ("rule", doc["game_id"], doc["rule_id"])
        elif rtype == "range":
            key = ("range", doc["game_id"], doc["control_id"])
        else:
            continue
        if key in seen:
            issues.append(_issue("DUP-001", path, "", f"duplicate of {seen[key]} ({key})"))
        else:
            seen[key] = str(path)
        if "game_id" in doc and doc["game_id"] not in game_ids and rtype != "game":
            issues.append(_issue("REF-001", path, "game_id", f"unknown game_id {doc['game_id']!r}"))
        if rtype == "range":
            lo, hi, step = doc.get("min"), doc.get("max"), doc.get("step")
            if isinstance(lo, (int, float)) and isinstance(hi, (int, float)) and lo >= hi:
                issues.append(_issue("RNG-001", path, "min/max", f"min {lo} >= max {hi}"))
            if isinstance(step, (int, float)) and step <= 0:
                issues.append(_issue("RNG-002", path, "step", f"step {step} must be > 0"))
            elif isinstance(step, (int, float)) and isinstance(lo, (int, float)) and isinstance(hi, (int, float)) and lo < hi and step > hi - lo:
                issues.append(_issue("RNG-003", path, "step", f"step {step} exceeds span {hi - lo}"))
    return issues


def validate_dir(directory, ship=False):
    return validate_paths(sorted(pathlib.Path(directory).rglob("*.json")), ship=ship)


def main(argv=None):
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("target", help="directory of JSON records")
    ap.add_argument("--ship", action="store_true", help="ship mode: reject unverified or synthetic records")
    args = ap.parse_args(argv)
    issues = validate_dir(args.target, ship=args.ship)
    report = {"mode": "ship" if args.ship else "dev", "errors": len(issues), "issues": issues}
    print(json.dumps(report, indent=2))
    return 1 if issues else 0


if __name__ == "__main__":
    sys.exit(main())
