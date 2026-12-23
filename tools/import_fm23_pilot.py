#!/usr/bin/env python3
"""Import a small community-reported FM2023 pilot set.

Source: AmiralPatate/FM23Data modelexport.csv (public GitHub).
Classification: community_unverified / source-reported.
These records are NOT verified in-game. Do not treat them as official or measured.
"""
from __future__ import annotations

import argparse
import csv
import json
import pathlib
from typing import Any

SOURCE_ID = "SRC-FM23DATA-MODELEXPORT"
SOURCE_DATE = "2026-12-22"
GAME_ID = "FM2023"
GAME_VERSION = "community-modelexport-unknown-build"

# Small diverse pilot: RWD, AWD, FWD, different performance bands.
PILOT_KEYS = [
    ("2020", "Chevrolet", "Corvette Stingray Coupe"),
    ("2022", "Acura", "NSX Type S"),
    ("2018", "Honda", "Civic Type R"),
    ("2022", "Mazda", "MX-5 Miata RF"),
    ("2021", "BMW", "M4 Competition Coupé"),
    ("2023", "Porsche", "911 Turbo S"),
]


def provenance(notes: str) -> list[dict[str, Any]]:
    return [{
        "source_id": SOURCE_ID,
        "source_type": "community_submission",
        "source_date": SOURCE_DATE,
        "game_id": GAME_ID,
        "game_version": GAME_VERSION,
        "verification_status": "community_unverified",
        "confidence": "low",
        "recorded_by": "AmiralPatate/FM23Data",
        "second_check": None,
        "revision": 1,
        "notes": notes,
    }]


def cell(value: float | str | None, unit: str, notes: str) -> dict[str, Any]:
    return {
        "value": value,
        "unit": unit,
        "provenance": provenance(notes),
    }


def slug(make: str, model: str, year: str) -> str:
    raw = f"{year}-{make}-{model}".lower()
    return "".join(c if c.isascii() and c.isalnum() else "-" for c in raw).strip("-")


def build_vehicle(row: dict[str, str]) -> dict[str, Any]:
    year = row["Year"]
    make = row["Make"]
    model = row["Model"]
    notes = (
        "Imported from AmiralPatate/FM23Data modelexport.csv. "
        "Community-compiled; values may differ by 1 due to unit conversion/rounding. "
        "Not second-checked in-game. Not verified."
    )
    power_kw = float(row["Pwr kW"])
    return {
        "record_type": "vehicle",
        "schema_version": 1,
        "revision": 1,
        "vehicle_id": slug(make, model, year),
        "game_id": GAME_ID,
        "make": make,
        "model": model,
        "model_year": int(year),
        "car_class": 0,  # Data Out CarClass index unknown for this source
        "performance_index": int(float(row["PI"])),
        "drivetrain": row["Drvtr."],
        "stock": {
            "weight_kg": cell(float(row["Mass kg"]), "kg", notes),
            "power_w": cell(power_kw * 1000.0, "W", notes),
        },
        "notes": notes,
    }


def build_game() -> dict[str, Any]:
    return {
        "record_type": "game",
        "schema_version": 1,
        "revision": 1,
        "game_id": GAME_ID,
        "title": "Forza Motorsport (2023) — community pilot only",
        "data_out": {
            "packet_sizes_bytes": [324],
            "avoid_port_range": [5200, 5300],
        },
        "provenance": provenance(
            "Game record for community pilot. Data Out sizes from official support documentation; "
            "vehicle records remain community_unverified."
        ),
    }


def main() -> None:
    parser = argparse.ArgumentParser()
    parser.add_argument("--csv", required=True, type=pathlib.Path)
    parser.add_argument("--out", required=True, type=pathlib.Path)
    args = parser.parse_args()

    with args.csv.open(newline="") as f:
        rows = list(csv.DictReader(f))

    selected = []
    for year, make, model in PILOT_KEYS:
        match = next(
            (r for r in rows if r["Year"] == year and r["Make"] == make and r["Model"] == model),
            None,
        )
        if match is None:
            raise SystemExit(f"pilot vehicle not found: {year} {make} {model}")
        selected.append(build_vehicle(match))

    args.out.mkdir(parents=True, exist_ok=True)
    (args.out / "game_fm2023.json").write_text(
        json.dumps(build_game(), indent=2, sort_keys=True) + "\n"
    )
    for vehicle in selected:
        path = args.out / f"vehicle_{vehicle['vehicle_id']}.json"
        path.write_text(json.dumps(vehicle, indent=2, sort_keys=True) + "\n")

    print(f"wrote {len(selected)} community-reported vehicles to {args.out}")


if __name__ == "__main__":
    main()
