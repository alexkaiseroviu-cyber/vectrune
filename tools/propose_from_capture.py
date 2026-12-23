#!/usr/bin/env python3
"""
Turn a Data Out CSV into a review proposal against the community pilot.

Does not modify vehicle JSON.
Does not set verification_status to verified.
Writes a proposal JSON the reviewer must accept or reject.
"""

import argparse
import csv
import json
import statistics
import sys
from pathlib import Path

PILOT = Path("data/pilot/fm23-community")


def _median(values):
    nums = []
    for raw in values:
        try:
            nums.append(float(raw))
        except (TypeError, ValueError):
            continue
    if not nums:
        return None
    return statistics.median(nums)


def summarize_csv(path: Path) -> dict:
    with path.open(newline="") as f:
        rows = list(csv.DictReader(f))
    if not rows:
        return {"packets": 0}
    return {
        "packets": len(rows),
        "packet_size": rows[0].get("packet_size"),
        "format": rows[0].get("format"),
        "power_w_median": _median(r.get("Power") for r in rows),
        "torque_nm_median": _median(r.get("Torque") for r in rows),
        "engine_max_rpm_median": _median(r.get("EngineMaxRpm") for r in rows),
        "car_ordinal": rows[-1].get("CarOrdinal"),
        "car_class": rows[-1].get("CarClass"),
        "car_performance_index": rows[-1].get("CarPerformanceIndex"),
    }


def load_vehicle(vehicle_id: str) -> dict:
    path = PILOT / f"vehicle_{vehicle_id}.json"
    if not path.exists():
        raise SystemExit(f"unknown vehicle_id: {vehicle_id}")
    return json.loads(path.read_text())


def propose(vehicle_id: str, capture: Path, game_version: str) -> dict:
    vehicle = load_vehicle(vehicle_id)
    observed = summarize_csv(capture)
    stock_power = vehicle.get("stock", {}).get("power_w", {}).get("value")
    power_obs = observed.get("power_w_median")
    delta = None
    if isinstance(stock_power, (int, float)) and isinstance(power_obs, (int, float)):
        delta = round(power_obs - stock_power, 1)

    return {
        "record_type": "capture_proposal",
        "vehicle_id": vehicle_id,
        "game_id": vehicle.get("game_id"),
        "game_version": game_version,
        "source_csv": str(capture),
        "observed": observed,
        "pilot": {
            "performance_index": vehicle.get("performance_index"),
            "stock_power_w": stock_power,
            "stock_weight_kg": vehicle.get("stock", {}).get("weight_kg", {}).get("value"),
            "verification_status": "community_unverified",
        },
        "power_delta_w": delta,
        "decision": "pending_review",
        "promotion_allowed": False,
        "notes": "Proposal only. Do not write verified status until a human second-check is recorded.",
    }


def main() -> int:
    p = argparse.ArgumentParser(description="Propose pilot updates from a Data Out CSV")
    p.add_argument("--vehicle-id", required=True)
    p.add_argument("--csv", type=Path, required=True)
    p.add_argument("--game-version", default="unknown-build")
    p.add_argument("--out", type=Path, required=True)
    args = p.parse_args()

    proposal = propose(args.vehicle_id, args.csv, args.game_version)
    args.out.parent.mkdir(parents=True, exist_ok=True)
    args.out.write_text(json.dumps(proposal, indent=2) + "\n")
    print(f"wrote {args.out} decision={proposal['decision']}", file=sys.stderr)
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
