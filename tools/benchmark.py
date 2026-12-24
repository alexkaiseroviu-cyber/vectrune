#!/usr/bin/env python3
"""Vectrune benchmark CLI: validate, analyze, report, calibrate, regress.

Commands:
  validate <path> [...]       schema + semantic validation (protocols and records)
  analyze <record.json>       deterministic JSON benchmark report
  report <record.json>        Markdown or JSON benchmark report
  calibrate <path> [...]      build a gated calibration dataset
  regress --previous ... --current ...   tune-snapshot regression check
  regress --record <benchmark.json>      recompute stored analysis check

No command mutates source records or promotes verification status.
"""

from __future__ import annotations

import argparse
import json
import pathlib
import sys
from typing import Any, Dict, List, Optional

sys.path.insert(0, str(pathlib.Path(__file__).resolve().parent))
import benchmark_core as core  # noqa: E402

ROOT = pathlib.Path(__file__).resolve().parents[1]
DEFAULT_PROTOCOLS_DIR = ROOT / "data" / "benchmarks" / "protocols"


def _json_files(path: pathlib.Path) -> List[pathlib.Path]:
    if path.is_file():
        return [path]
    if path.is_dir():
        return sorted(p for p in path.rglob("*.json") if p.name not in {"MANIFEST.json", "dataset-manifest.json"})
    return []


def load_protocols(directory: Optional[pathlib.Path]) -> Dict[str, Dict[str, Any]]:
    protocols: Dict[str, Dict[str, Any]] = {}
    if directory is None or not pathlib.Path(directory).is_dir():
        return protocols
    for path in _json_files(pathlib.Path(directory)):
        try:
            doc = json.loads(path.read_text())
        except json.JSONDecodeError:
            continue
        if doc.get("record_type") == "benchmark_protocol" and isinstance(doc.get("protocol_id"), str):
            protocols[doc["protocol_id"]] = doc
    return protocols


def policy_args(parser: argparse.ArgumentParser) -> None:
    parser.add_argument("--min-attempts", type=int, default=None)
    parser.add_argument("--confidence-level", type=float, default=None,
                        choices=[0.90, 0.95, 0.99])
    parser.add_argument("--cv-repeatable-max", type=float, default=None)
    parser.add_argument("--cv-moderate-max", type=float, default=None)
    parser.add_argument("--exclude-outliers", action="store_true", default=None)


def policy_from_args(args: argparse.Namespace) -> Dict[str, Any]:
    overrides: Dict[str, Any] = {}
    if getattr(args, "min_attempts", None) is not None:
        overrides["minimum_attempts"] = args.min_attempts
    if getattr(args, "confidence_level", None) is not None:
        overrides["confidence_level"] = args.confidence_level
    if getattr(args, "cv_repeatable_max", None) is not None:
        overrides["cv_repeatable_max"] = args.cv_repeatable_max
    if getattr(args, "cv_moderate_max", None) is not None:
        overrides["cv_moderate_max"] = args.cv_moderate_max
    if getattr(args, "exclude_outliers", None) is not None:
        overrides["exclude_outliers"] = bool(args.exclude_outliers)
    return overrides


def validate_paths(paths: List[pathlib.Path], protocols_dir: pathlib.Path) -> Dict[str, Any]:
    protocols = load_protocols(protocols_dir)
    issues: List[Dict[str, Any]] = []
    protocol_count = 0
    record_count = 0
    for path in paths:
        for file_path in _json_files(path):
            try:
                doc = json.loads(file_path.read_text())
            except json.JSONDecodeError as exc:
                issues.append({"file": str(file_path), "errors": [f"invalid JSON: {exc}"]})
                continue
            record_type = doc.get("record_type")
            if record_type == "benchmark_protocol":
                protocol_count += 1
                errors = core.validate_protocol(doc)
            elif record_type == "benchmark_record":
                record_count += 1
                protocol = protocols.get(doc.get("protocol_id"))
                if protocol is None:
                    errors = core.validate_record(doc)
                    errors.append(
                        f"unknown protocol_id {doc.get('protocol_id')!r} in protocols directory {protocols_dir}"
                    )
                else:
                    errors = core.validate_record(doc, protocol)
            elif record_type == "calibration_dataset":
                errors = core.schema_errors(doc, "calibration-dataset.schema.json")
            else:
                errors = [f"unsupported record_type for benchmark validation: {record_type!r}"]
            if errors:
                issues.append({"file": str(file_path), "errors": errors})
    return {
        "mode": "benchmark_validation",
        "protocols_checked": protocol_count,
        "records_checked": record_count,
        "errors": len(issues),
        "issues": issues,
    }


def _load_protocol_for_record(record: Dict[str, Any], protocols_dir: pathlib.Path) -> Optional[Dict[str, Any]]:
    return load_protocols(protocols_dir).get(record.get("protocol_id"))


def cmd_validate(args: argparse.Namespace) -> int:
    report = validate_paths([pathlib.Path(p) for p in args.paths], pathlib.Path(args.protocols_dir))
    print(json.dumps(report, indent=2, sort_keys=True))
    return 1 if report["errors"] else 0


def cmd_analyze(args: argparse.Namespace) -> int:
    record_path = pathlib.Path(args.record)
    record = json.loads(record_path.read_text())
    protocols_dir = pathlib.Path(args.protocols_dir)
    protocol = _load_protocol_for_record(record, protocols_dir)
    report = core.make_report(record, policy_from_args(args), protocol)
    text = json.dumps(report, indent=2, sort_keys=True) + "\n"
    if args.out:
        pathlib.Path(args.out).parent.mkdir(parents=True, exist_ok=True)
        pathlib.Path(args.out).write_text(text)
        print(f"wrote {args.out}", file=sys.stderr)
    else:
        sys.stdout.write(text)
    return 0 if not report["analysis"]["validation_errors"] else 1


def cmd_report(args: argparse.Namespace) -> int:
    record_path = pathlib.Path(args.record)
    record = json.loads(record_path.read_text())
    protocols_dir = pathlib.Path(args.protocols_dir)
    protocol = _load_protocol_for_record(record, protocols_dir)
    report = core.make_report(record, policy_from_args(args), protocol)
    if args.format == "json":
        text = json.dumps(report, indent=2, sort_keys=True) + "\n"
    else:
        text = core.render_markdown(report)
    if args.out:
        pathlib.Path(args.out).parent.mkdir(parents=True, exist_ok=True)
        pathlib.Path(args.out).write_text(text)
        print(f"wrote {args.out}", file=sys.stderr)
    else:
        sys.stdout.write(text)
    return 0 if not report["analysis"]["validation_errors"] else 1


def cmd_calibrate(args: argparse.Namespace) -> int:
    records: List[Dict[str, Any]] = []
    for target in args.paths:
        for file_path in _json_files(pathlib.Path(target)):
            try:
                doc = json.loads(file_path.read_text())
            except json.JSONDecodeError:
                continue
            if doc.get("record_type") == "benchmark_record":
                records.append(doc)
    dataset = core.build_calibration_dataset(records, policy_from_args(args))
    schema_errors = core.schema_errors(dataset, "calibration-dataset.schema.json")
    if schema_errors:
        dataset["schema_errors"] = schema_errors
    text = json.dumps(dataset, indent=2, sort_keys=True) + "\n"
    if args.out:
        pathlib.Path(args.out).parent.mkdir(parents=True, exist_ok=True)
        pathlib.Path(args.out).write_text(text)
        print(
            f"wrote {args.out}: included={len(dataset['included_benchmark_ids'])} "
            f"excluded={len(dataset['excluded_benchmark_ids'])} release_eligible={dataset['release_eligible']}",
            file=sys.stderr,
        )
    else:
        sys.stdout.write(text)
    if schema_errors:
        return 1
    if args.strict and not dataset["included_benchmark_ids"]:
        return 1
    return 0


def cmd_link_check(args: argparse.Namespace) -> int:
    record = json.loads(pathlib.Path(args.record).read_text())
    session = json.loads(pathlib.Path(args.telemetry).read_text())
    report = core.validate_telemetry_link(record, session)
    text = json.dumps(report, indent=2, sort_keys=True) + "\n"
    if args.out:
        pathlib.Path(args.out).parent.mkdir(parents=True, exist_ok=True)
        pathlib.Path(args.out).write_text(text)
        print(f"wrote {args.out}", file=sys.stderr)
    else:
        sys.stdout.write(text)
    return 0 if report["valid"] else 1


def cmd_regress(args: argparse.Namespace) -> int:
    if args.record:
        record = json.loads(pathlib.Path(args.record).read_text())
        report = core.check_stored_analysis(record, policy_from_args(args))
    else:
        if not args.previous or not args.current:
            print("regress requires --previous and --current, or --record", file=sys.stderr)
            return 2
        previous = json.loads(pathlib.Path(args.previous).read_text())
        current = json.loads(pathlib.Path(args.current).read_text())
        report = core.compare_tune_snapshots(previous, current, tolerance=args.tolerance)
    text = json.dumps(report, indent=2, sort_keys=True) + "\n"
    if args.out:
        pathlib.Path(args.out).parent.mkdir(parents=True, exist_ok=True)
        pathlib.Path(args.out).write_text(text)
        print(f"wrote {args.out}", file=sys.stderr)
    else:
        sys.stdout.write(text)
    return 1 if report.get("regression_detected") else 0


def build_parser() -> argparse.ArgumentParser:
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    sub = parser.add_subparsers(dest="command", required=True)

    validate = sub.add_parser("validate", help="validate benchmark protocols and records")
    validate.add_argument("paths", nargs="+")
    validate.add_argument("--protocols-dir", default=str(DEFAULT_PROTOCOLS_DIR))
    validate.set_defaults(func=cmd_validate)

    analyze = sub.add_parser("analyze", help="produce a deterministic JSON benchmark report")
    analyze.add_argument("record")
    analyze.add_argument("--protocols-dir", default=str(DEFAULT_PROTOCOLS_DIR))
    analyze.add_argument("--out")
    policy_args(analyze)
    analyze.set_defaults(func=cmd_analyze)

    report = sub.add_parser("report", help="render a benchmark report")
    report.add_argument("record")
    report.add_argument("--protocols-dir", default=str(DEFAULT_PROTOCOLS_DIR))
    report.add_argument("--format", choices=["md", "json"], default="md")
    report.add_argument("--out")
    policy_args(report)
    report.set_defaults(func=cmd_report)

    calibrate = sub.add_parser("calibrate", help="build a gated calibration dataset")
    calibrate.add_argument("paths", nargs="+")
    calibrate.add_argument("--out")
    calibrate.add_argument("--strict", action="store_true", help="fail when no eligible records exist")
    policy_args(calibrate)
    calibrate.set_defaults(func=cmd_calibrate)

    link = sub.add_parser("link-check", help="validate telemetry session -> benchmark record linkage")
    link.add_argument("--record", required=True)
    link.add_argument("--telemetry", required=True)
    link.add_argument("--out")
    link.set_defaults(func=cmd_link_check)

    regress = sub.add_parser("regress", help="detect tune snapshot or stored analysis regressions")
    regress.add_argument("--previous")
    regress.add_argument("--current")
    regress.add_argument("--record")
    regress.add_argument("--tolerance", type=float, default=1e-9)
    regress.add_argument("--out")
    policy_args(regress)
    regress.set_defaults(func=cmd_regress)
    return parser


def main(argv: Optional[List[str]] = None) -> int:
    parser = build_parser()
    args = parser.parse_args(argv)
    return args.func(args)


if __name__ == "__main__":
    raise SystemExit(main())
