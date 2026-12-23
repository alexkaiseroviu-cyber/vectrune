#!/usr/bin/env python3
"""
Vectrune — Forza Motorsport Data Out UDP capture.

Listens for the official one-way UDP telemetry stream and writes a CSV of
fields useful for stock vehicle verification.

Supported layouts (community-documented sizes, little-endian):
  - 232 B  Sled
  - 311 B  Dash (FM7)
  - 331 B  Dash (FM2023: + tire wear x4 + track ordinal)

Usage:
  python3 tools/capture_data_out.py --port 5300 --out data/capture/session.csv

Configure the game:
  Settings → Gameplay & HUD → Data Out = On
  IP = 127.0.0.1 (or this machine)
  Port = same as --port
  Format = Car Dash

No verified vehicle data is written. Raw observations only.
"""

import argparse
import csv
import socket
import struct
import sys
from datetime import datetime
from pathlib import Path

# Dash fields that appear after the 232-byte Sled in both 311 and 331 layouts.
# Offsets are relative to the start of the packet.
DASH_FIELDS = [
    ("Speed", 256, "f"),          # m/s
    ("Power", 260, "f"),          # W
    ("Torque", 264, "f"),         # N·m
    ("TireTempFL", 268, "f"),
    ("TireTempFR", 272, "f"),
    ("TireTempRL", 276, "f"),
    ("TireTempRR", 280, "f"),
    ("Boost", 284, "f"),
    ("Fuel", 288, "f"),
    ("DistanceTraveled", 292, "f"),
    ("BestLap", 296, "f"),
    ("LastLap", 300, "f"),
    ("CurrentLap", 304, "f"),
    ("CurrentRaceTime", 308, "f"),
    ("LapNumber", 312, "H"),
    ("RacePosition", 314, "B"),
    ("Accel", 315, "B"),
    ("Brake", 316, "B"),
    ("Clutch", 317, "B"),
    ("HandBrake", 318, "B"),
    ("Gear", 319, "B"),
    ("Steer", 320, "b"),
    ("NormalizedDrivingLine", 321, "b"),
    ("NormalizedAIBrakeDifference", 322, "b"),
]

# Sled fields of interest (offsets from start).
SLED_FIELDS = [
    ("IsRaceOn", 0, "i"),
    ("TimestampMS", 4, "I"),
    ("EngineMaxRpm", 8, "f"),
    ("EngineIdleRpm", 12, "f"),
    ("CurrentEngineRpm", 16, "f"),
    ("CarOrdinal", 212, "i"),
    ("CarClass", 216, "i"),
    ("CarPerformanceIndex", 220, "i"),
    ("DrivetrainType", 224, "i"),  # community; confirm against capture
    ("NumCylinders", 228, "i"),
]


def parse_packet(data: bytes) -> dict:
    size = len(data)
    row = {"packet_size": size, "format": "unknown"}
    if size == 232:
        row["format"] = "sled"
    elif size == 311:
        row["format"] = "dash_fm7"
    elif size == 331:
        row["format"] = "dash_fm2023"
    else:
        return row

    for name, offset, fmt in SLED_FIELDS:
        if offset + struct.calcsize(fmt) <= size:
            row[name] = struct.unpack_from("<" + fmt, data, offset)[0]

    if size >= 311:
        for name, offset, fmt in DASH_FIELDS:
            if offset + struct.calcsize(fmt) <= size:
                row[name] = struct.unpack_from("<" + fmt, data, offset)[0]

    if size >= 331:
        # Community: tire wear (4 floats) + track ordinal after the 311-byte dash.
        base = 311
        for i, tire in enumerate(("TireWearFL", "TireWearFR", "TireWearRL", "TireWearRR")):
            row[tire] = struct.unpack_from("<f", data, base + i * 4)[0]
        row["TrackOrdinal"] = struct.unpack_from("<i", data, base + 16)[0]

    return row


def main() -> int:
    p = argparse.ArgumentParser(description="Capture Forza Motorsport Data Out UDP")
    p.add_argument("--host", default="0.0.0.0")
    p.add_argument("--port", type=int, default=5300)
    p.add_argument("--out", type=Path, default=Path("data/capture/session.csv"))
    p.add_argument("--max", type=int, default=0, help="Stop after N packets (0 = unlimited)")
    args = p.parse_args()

    args.out.parent.mkdir(parents=True, exist_ok=True)

    sock = socket.socket(socket.AF_INET, socket.SOCK_DGRAM)
    sock.bind((args.host, args.port))
    sock.settimeout(1.0)

    print(f"Listening on {args.host}:{args.port}", file=sys.stderr)
    print(f"Writing {args.out}", file=sys.stderr)
    print("Set game Data Out to this IP/port, format Car Dash. Ctrl+C to stop.", file=sys.stderr)

    fieldnames = None
    count = 0
    with args.out.open("w", newline="") as f:
        writer = None
        try:
            while True:
                try:
                    data, _ = sock.recvfrom(4096)
                except socket.timeout:
                    continue
                row = parse_packet(data)
                row["recv_time"] = datetime.utcnow().isoformat(timespec="milliseconds") + "Z"
                if writer is None:
                    fieldnames = list(row.keys())
                    writer = csv.DictWriter(f, fieldnames=fieldnames)
                    writer.writeheader()
                writer.writerow(row)
                f.flush()
                count += 1
                if count % 60 == 0:
                    print(f"{count} packets  size={row['packet_size']}  format={row['format']}", file=sys.stderr)
                if args.max and count >= args.max:
                    break
        except KeyboardInterrupt:
            print(f"\nStopped after {count} packets", file=sys.stderr)
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
