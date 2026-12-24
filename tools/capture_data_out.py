#!/usr/bin/env python3
"""Vectrune - Forza Data Out UDP capture.

Listens for the official one-way UDP telemetry stream and writes parsed CSV rows
plus, optionally, the raw packets for later reprocessing.

Packet layouts are defined in tools/telemetry.py from the official Forza
Motorsport Data Out field order. Sled (232), Dash FM7 (311), Dash FM2023 (331),
and Horizon Dash (324, community-unverified) are recognised. Unknown sizes are
written as invalid rows and never parsed as another layout.

No verified vehicle data is written. Raw observations only.

Usage:
  python3 tools/capture_data_out.py --port 5300 --out data/capture/session.csv \
      --raw-out data/capture/session.raw
"""

from __future__ import annotations

import argparse
import csv
import socket
import sys
import time
from datetime import datetime, timezone
from pathlib import Path

import telemetry


def main() -> int:
    parser = argparse.ArgumentParser(description="Capture Forza Data Out UDP telemetry")
    parser.add_argument("--host", default="0.0.0.0")
    parser.add_argument("--port", type=int, default=5300)
    parser.add_argument("--out", type=Path, default=Path("data/capture/session.csv"))
    parser.add_argument("--raw-out", type=Path, help="optional length-prefixed raw packet capture")
    parser.add_argument("--max", type=int, default=0, help="stop after N packets (0 = unlimited)")
    args = parser.parse_args()

    args.out.parent.mkdir(parents=True, exist_ok=True)
    sock = socket.socket(socket.AF_INET, socket.SOCK_DGRAM)
    sock.bind((args.host, args.port))
    sock.settimeout(1.0)

    print(f"Listening on {args.host}:{args.port}", file=sys.stderr)
    print(f"Writing {args.out}", file=sys.stderr)
    if args.raw_out:
        print(f"Writing raw packets {args.raw_out}", file=sys.stderr)
    print("Set game Data Out to this IP/port, format Car Dash. Ctrl+C to stop.", file=sys.stderr)

    raw_writer = telemetry.RawCaptureWriter(args.raw_out) if args.raw_out else None
    invalid = 0
    count = 0
    columns = telemetry.FLAT_COLUMNS + ["recv_time"]
    try:
        with args.out.open("w", newline="") as handle:
            writer = csv.DictWriter(handle, fieldnames=columns, restval="", extrasaction="ignore")
            writer.writeheader()
            try:
                while True:
                    try:
                        data, _addr = sock.recvfrom(4096)
                    except socket.timeout:
                        continue
                    now = time.time()
                    packet = telemetry.parse_packet(data)
                    if not packet.valid:
                        invalid += 1
                    if raw_writer is not None:
                        raw_writer.write(now, data)
                    row = telemetry.flatten_packet(packet)
                    row["recv_time"] = datetime.fromtimestamp(now, tz=timezone.utc).isoformat(
                        timespec="milliseconds").replace("+00:00", "Z")
                    writer.writerow(row)
                    handle.flush()
                    count += 1
                    if count % 60 == 0:
                        print(f"{count} packets  size={packet.packet_size}  format={packet.layout}  "
                              f"invalid={invalid}", file=sys.stderr)
                    if args.max and count >= args.max:
                        break
            except KeyboardInterrupt:
                print(f"\nStopped after {count} packets ({invalid} invalid)", file=sys.stderr)
    finally:
        if raw_writer is not None:
            raw_writer.close()
        sock.close()
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
