#!/usr/bin/env python3
"""Validate a capture record. Does not promote vehicle JSON."""

import argparse
import json
import sys
from pathlib import Path


REQUIRED_GARAGE = ("pi", "power", "weight", "drivetrain")
REQUIRED_DATA_OUT = ("power_w", "torque_nm", "car_performance_index")


def _filled(cell: dict) -> bool:
    return isinstance(cell, dict) and cell.get("value") is not None and cell.get("source")


def validate(record: dict) -> list[str]:
    errors: list[str] = []
    if record.get("record_type") != "capture_record":
        errors.append("record_type must be capture_record")
    if not record.get("game_version"):
        errors.append("game_version is required")
    if not record.get("observer"):
        errors.append("observer is required")
    if not record.get("observed_date"):
        errors.append("observed_date is required")
    garage = record.get("garage") or {}
    for key in REQUIRED_GARAGE:
        if not _filled(garage.get(key) or {}):
            errors.append(f"garage.{key} needs value and source")
    data_out = record.get("data_out") or {}
    for key in REQUIRED_DATA_OUT:
        if not _filled(data_out.get(key) or {}):
            errors.append(f"data_out.{key} needs value and source")
    second = record.get("second_check") or {}
    if second.get("result") != "confirmed":
        errors.append("second_check.result must be confirmed before promotion")
    if not second.get("reviewer") or not second.get("date"):
        errors.append("second_check reviewer and date are required")
    if record.get("promotion_allowed") is not False and second.get("result") != "confirmed":
        errors.append("promotion_allowed cannot be true without a confirmed second check")
    return errors


def main() -> int:
    p = argparse.ArgumentParser(description="Validate a capture record")
    p.add_argument("path", type=Path)
    args = p.parse_args()
    record = json.loads(args.path.read_text())
    errors = validate(record)
    if errors:
        for err in errors:
            print(err, file=sys.stderr)
        return 1
    print("capture record is complete enough to review for promotion")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
