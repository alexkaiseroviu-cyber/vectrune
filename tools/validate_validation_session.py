#!/usr/bin/env python3
"""Reject incomplete or over-claimed empirical validation sessions."""

import argparse
import json
import sys
from pathlib import Path


def validate(record: dict) -> list[str]:
    errors: list[str] = []
    if record.get("record_type") != "validation_session":
        errors.append("record_type must be validation_session")
    if not record.get("game_version"):
        errors.append("game_version is required")
    if not record.get("vehicle_id") or record.get("vehicle_id") == "FILL":
        errors.append("vehicle_id is required")
    if record.get("status") == "awaiting_session":
        errors.append("session has not been recorded")
    if record.get("verification") == "independently_verified":
        if record.get("status") != "second_checked":
            errors.append("independently_verified requires status second_checked")
        if not record.get("baseline_observed") or not record.get("proposed_applied"):
            errors.append("independently_verified requires baseline and proposed observations")
    if record.get("result_improved") is True and not (
        record.get("baseline_observed") and record.get("proposed_applied")
    ):
        errors.append("cannot claim improvement without baseline and proposed observations")
    return errors


def main() -> int:
    p = argparse.ArgumentParser()
    p.add_argument("path", type=Path)
    args = p.parse_args()
    errors = validate(json.loads(args.path.read_text()))
    if errors:
        for err in errors:
            print(err, file=sys.stderr)
        return 1
    print("validation session accepted for review")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
