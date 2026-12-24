#!/usr/bin/env python3
"""Vectrune telemetry acquisition, parsing, unit handling, and session analysis.

Packet layouts are derived from the Forza Motorsport "Data Out" field order in
the official support documentation:
https://support.forza.net/hc/en-us/articles/21742934024211-Forza-Motorsport-Data-Out-Documentation

Supported sizes (little-endian):
  232  Sled: official FM7/FM2023 field order.
  311  Dash (FM7/FM2023): Sled + 79-byte dash block at offset 232.
  331  Dash (FM2023): 311 layout + tire wear (4x F32) + TrackOrdinal (S32).
  324  Horizon Dash: community-documented 12-byte pad + 79-byte dash + 1 byte.
       This layout is UNVERIFIED here and is marked community_unverified.

No signal is invented. A field absent from the selected packet layout is
reported as unavailable, not as zero. Derived measurements carry their source
and unit-confidence metadata. The pipeline never writes a verification status
or promotes a vehicle field.
"""

from __future__ import annotations

import argparse
import csv
import json
import math
import struct
import sys
from dataclasses import dataclass, field
from pathlib import Path

RAW_MAGIC = b"VRRAW1\n"
UINT32_WRAP = 2**32
HALF_WRAP = 2**31


def _layout_fields(order: list[tuple[str, str]], start: int = 0) -> tuple[list[tuple[str, int, str]], int]:
    offset = start
    fields: list[tuple[str, int, str]] = []
    for name, fmt in order:
        fields.append((name, offset, fmt))
        offset += struct.calcsize("<" + fmt)
    return fields, offset


SLED_ORDER: list[tuple[str, str]] = [
    ("IsRaceOn", "i"),
    ("TimestampMS", "I"),
    ("EngineMaxRpm", "f"),
    ("EngineIdleRpm", "f"),
    ("CurrentEngineRpm", "f"),
    ("AccelerationX", "f"),
    ("AccelerationY", "f"),
    ("AccelerationZ", "f"),
    ("VelocityX", "f"),
    ("VelocityY", "f"),
    ("VelocityZ", "f"),
    ("AngularVelocityX", "f"),
    ("AngularVelocityY", "f"),
    ("AngularVelocityZ", "f"),
    ("Yaw", "f"),
    ("Pitch", "f"),
    ("Roll", "f"),
    ("NormalizedSuspensionTravelFrontLeft", "f"),
    ("NormalizedSuspensionTravelFrontRight", "f"),
    ("NormalizedSuspensionTravelRearLeft", "f"),
    ("NormalizedSuspensionTravelRearRight", "f"),
    ("TireSlipRatioFrontLeft", "f"),
    ("TireSlipRatioFrontRight", "f"),
    ("TireSlipRatioRearLeft", "f"),
    ("TireSlipRatioRearRight", "f"),
    ("WheelRotationSpeedFrontLeft", "f"),
    ("WheelRotationSpeedFrontRight", "f"),
    ("WheelRotationSpeedRearLeft", "f"),
    ("WheelRotationSpeedRearRight", "f"),
    ("WheelOnRumbleStripFrontLeft", "i"),
    ("WheelOnRumbleStripFrontRight", "i"),
    ("WheelOnRumbleStripRearLeft", "i"),
    ("WheelOnRumbleStripRearRight", "i"),
    ("WheelInPuddleDepthFrontLeft", "f"),
    ("WheelInPuddleDepthFrontRight", "f"),
    ("WheelInPuddleDepthRearLeft", "f"),
    ("WheelInPuddleDepthRearRight", "f"),
    ("SurfaceRumbleFrontLeft", "f"),
    ("SurfaceRumbleFrontRight", "f"),
    ("SurfaceRumbleRearLeft", "f"),
    ("SurfaceRumbleRearRight", "f"),
    ("TireSlipAngleFrontLeft", "f"),
    ("TireSlipAngleFrontRight", "f"),
    ("TireSlipAngleRearLeft", "f"),
    ("TireSlipAngleRearRight", "f"),
    ("TireCombinedSlipFrontLeft", "f"),
    ("TireCombinedSlipFrontRight", "f"),
    ("TireCombinedSlipRearLeft", "f"),
    ("TireCombinedSlipRearRight", "f"),
    ("SuspensionTravelMetersFrontLeft", "f"),
    ("SuspensionTravelMetersFrontRight", "f"),
    ("SuspensionTravelMetersRearLeft", "f"),
    ("SuspensionTravelMetersRearRight", "f"),
    ("CarOrdinal", "i"),
    ("CarClass", "i"),
    ("CarPerformanceIndex", "i"),
    ("DrivetrainType", "i"),
    ("NumCylinders", "i"),
]

DASH_ORDER: list[tuple[str, str]] = [
    ("PositionX", "f"),
    ("PositionY", "f"),
    ("PositionZ", "f"),
    ("Speed", "f"),
    ("Power", "f"),
    ("Torque", "f"),
    ("TireTempFrontLeft", "f"),
    ("TireTempFrontRight", "f"),
    ("TireTempRearLeft", "f"),
    ("TireTempRearRight", "f"),
    ("Boost", "f"),
    ("Fuel", "f"),
    ("DistanceTraveled", "f"),
    ("BestLap", "f"),
    ("LastLap", "f"),
    ("CurrentLap", "f"),
    ("CurrentRaceTime", "f"),
    ("LapNumber", "H"),
    ("RacePosition", "B"),
    ("Accel", "B"),
    ("Brake", "B"),
    ("Clutch", "B"),
    ("HandBrake", "B"),
    ("Gear", "B"),
    ("Steer", "b"),
    ("NormalizedDrivingLine", "b"),
    ("NormalizedAIBrakeDifference", "b"),
]

FM2023_EXTRA_ORDER: list[tuple[str, str]] = [
    ("TireWearFrontLeft", "f"),
    ("TireWearFrontRight", "f"),
    ("TireWearRearLeft", "f"),
    ("TireWearRearRight", "f"),
    ("TrackOrdinal", "i"),
]

SLED_FIELDS, SLED_SIZE = _layout_fields(SLED_ORDER)
DASH_FIELDS, DASH_SIZE = _layout_fields(DASH_ORDER)
FM2023_EXTRA_FIELDS, FM2023_EXTRA_SIZE = _layout_fields(FM2023_EXTRA_ORDER)
assert SLED_SIZE == 232
assert DASH_SIZE == 79
assert FM2023_EXTRA_SIZE == 20

# Field metadata. "official" means the field and its stated semantics come from
# the official field list; "community" means the unit is widely used by parsers
# but is not stated in the official page; "raw" means no conversion is applied.
FIELD_META: dict[str, dict[str, str]] = {
    "IsRaceOn": {"unit": "bool", "unit_status": "official", "notes": "1 while race is on; 0 in menus/stopped"},
    "TimestampMS": {"unit": "ms", "unit_status": "official", "notes": "uint32; can overflow"},
    "EngineMaxRpm": {"unit": "rpm", "unit_status": "community", "notes": "field name implies rpm"},
    "EngineIdleRpm": {"unit": "rpm", "unit_status": "community", "notes": "field name implies rpm"},
    "CurrentEngineRpm": {"unit": "rpm", "unit_status": "community", "notes": "field name implies rpm"},
    "AccelerationX": {"unit": "m/s^2 (community)", "unit_status": "community", "notes": "car local X=right"},
    "AccelerationY": {"unit": "m/s^2 (community)", "unit_status": "community", "notes": "car local Y=up"},
    "AccelerationZ": {"unit": "m/s^2 (community)", "unit_status": "community", "notes": "car local Z=forward"},
    "VelocityX": {"unit": "m/s (community)", "unit_status": "community", "notes": "car local X=right"},
    "VelocityY": {"unit": "m/s (community)", "unit_status": "community", "notes": "car local Y=up"},
    "VelocityZ": {"unit": "m/s (community)", "unit_status": "community", "notes": "car local Z=forward"},
    "AngularVelocityX": {"unit": "rad/s (community)", "unit_status": "community", "notes": "pitch"},
    "AngularVelocityY": {"unit": "rad/s (community)", "unit_status": "community", "notes": "yaw"},
    "AngularVelocityZ": {"unit": "rad/s (community)", "unit_status": "community", "notes": "roll"},
    "Yaw": {"unit": "rad (community)", "unit_status": "community", "notes": ""},
    "Pitch": {"unit": "rad (community)", "unit_status": "community", "notes": ""},
    "Roll": {"unit": "rad (community)", "unit_status": "community", "notes": ""},
    "NormalizedSuspensionTravelFrontLeft": {"unit": "normalized 0..1", "unit_status": "official", "notes": "0=max stretch, 1=max compression"},
    "NormalizedSuspensionTravelFrontRight": {"unit": "normalized 0..1", "unit_status": "official", "notes": ""},
    "NormalizedSuspensionTravelRearLeft": {"unit": "normalized 0..1", "unit_status": "official", "notes": ""},
    "NormalizedSuspensionTravelRearRight": {"unit": "normalized 0..1", "unit_status": "official", "notes": ""},
    "TireSlipRatioFrontLeft": {"unit": "ratio", "unit_status": "official", "notes": "0=100% grip, |ratio|>1 loss of grip"},
    "TireSlipRatioFrontRight": {"unit": "ratio", "unit_status": "official", "notes": ""},
    "TireSlipRatioRearLeft": {"unit": "ratio", "unit_status": "official", "notes": ""},
    "TireSlipRatioRearRight": {"unit": "ratio", "unit_status": "official", "notes": ""},
    "WheelRotationSpeedFrontLeft": {"unit": "rad/s", "unit_status": "official", "notes": "official comment: radians/sec"},
    "WheelRotationSpeedFrontRight": {"unit": "rad/s", "unit_status": "official", "notes": ""},
    "WheelRotationSpeedRearLeft": {"unit": "rad/s", "unit_status": "official", "notes": ""},
    "WheelRotationSpeedRearRight": {"unit": "rad/s", "unit_status": "official", "notes": ""},
    "WheelOnRumbleStripFrontLeft": {"unit": "bool", "unit_status": "official", "notes": "1 on rumble strip"},
    "WheelOnRumbleStripFrontRight": {"unit": "bool", "unit_status": "official", "notes": ""},
    "WheelOnRumbleStripRearLeft": {"unit": "bool", "unit_status": "official", "notes": ""},
    "WheelOnRumbleStripRearRight": {"unit": "bool", "unit_status": "official", "notes": ""},
    "WheelInPuddleDepthFrontLeft": {"unit": "normalized 0..1", "unit_status": "official", "notes": "1 deepest puddle"},
    "WheelInPuddleDepthFrontRight": {"unit": "normalized 0..1", "unit_status": "official", "notes": ""},
    "WheelInPuddleDepthRearLeft": {"unit": "normalized 0..1", "unit_status": "official", "notes": ""},
    "WheelInPuddleDepthRearRight": {"unit": "normalized 0..1", "unit_status": "official", "notes": ""},
    "SurfaceRumbleFrontLeft": {"unit": "raw", "unit_status": "official", "notes": "non-dimensional surface rumble"},
    "SurfaceRumbleFrontRight": {"unit": "raw", "unit_status": "official", "notes": ""},
    "SurfaceRumbleRearLeft": {"unit": "raw", "unit_status": "official", "notes": ""},
    "SurfaceRumbleRearRight": {"unit": "raw", "unit_status": "official", "notes": ""},
    "TireSlipAngleFrontLeft": {"unit": "ratio", "unit_status": "official", "notes": "normalized slip angle"},
    "TireSlipAngleFrontRight": {"unit": "ratio", "unit_status": "official", "notes": ""},
    "TireSlipAngleRearLeft": {"unit": "ratio", "unit_status": "official", "notes": ""},
    "TireSlipAngleRearRight": {"unit": "ratio", "unit_status": "official", "notes": ""},
    "TireCombinedSlipFrontLeft": {"unit": "ratio", "unit_status": "official", "notes": "normalized combined slip"},
    "TireCombinedSlipFrontRight": {"unit": "ratio", "unit_status": "official", "notes": ""},
    "TireCombinedSlipRearLeft": {"unit": "ratio", "unit_status": "official", "notes": ""},
    "TireCombinedSlipRearRight": {"unit": "ratio", "unit_status": "official", "notes": ""},
    "SuspensionTravelMetersFrontLeft": {"unit": "m", "unit_status": "official", "notes": "actual suspension travel"},
    "SuspensionTravelMetersFrontRight": {"unit": "m", "unit_status": "official", "notes": ""},
    "SuspensionTravelMetersRearLeft": {"unit": "m", "unit_status": "official", "notes": ""},
    "SuspensionTravelMetersRearRight": {"unit": "m", "unit_status": "official", "notes": ""},
    "CarOrdinal": {"unit": "id", "unit_status": "official", "notes": "unique car id"},
    "CarClass": {"unit": "index", "unit_status": "official", "notes": "0..7"},
    "CarPerformanceIndex": {"unit": "index", "unit_status": "official", "notes": "100..999"},
    "DrivetrainType": {"unit": "index", "unit_status": "official", "notes": "0=FWD, 1=RWD, 2=AWD"},
    "NumCylinders": {"unit": "count", "unit_status": "official", "notes": ""},
    "PositionX": {"unit": "m (community)", "unit_status": "community", "notes": ""},
    "PositionY": {"unit": "m (community)", "unit_status": "community", "notes": ""},
    "PositionZ": {"unit": "m (community)", "unit_status": "community", "notes": ""},
    "Speed": {"unit": "m/s", "unit_status": "community", "notes": "widely used parsers convert to km/h; not stated in official page"},
    "Power": {"unit": "W", "unit_status": "community", "notes": "not stated in official page"},
    "Torque": {"unit": "N*m", "unit_status": "community", "notes": "not stated in official page"},
    "TireTempFrontLeft": {"unit": "raw (community Fahrenheit, unverified)", "unit_status": "community", "notes": "not converted by this pipeline"},
    "TireTempFrontRight": {"unit": "raw (community Fahrenheit, unverified)", "unit_status": "community", "notes": ""},
    "TireTempRearLeft": {"unit": "raw (community Fahrenheit, unverified)", "unit_status": "community", "notes": ""},
    "TireTempRearRight": {"unit": "raw (community Fahrenheit, unverified)", "unit_status": "community", "notes": ""},
    "Boost": {"unit": "raw (community PSI, unverified)", "unit_status": "community", "notes": ""},
    "Fuel": {"unit": "raw (community %)", "unit_status": "community", "notes": ""},
    "DistanceTraveled": {"unit": "m (community)", "unit_status": "community", "notes": ""},
    "BestLap": {"unit": "s (community)", "unit_status": "community", "notes": ""},
    "LastLap": {"unit": "s (community)", "unit_status": "community", "notes": ""},
    "CurrentLap": {"unit": "s (community)", "unit_status": "community", "notes": ""},
    "CurrentRaceTime": {"unit": "s (community)", "unit_status": "community", "notes": ""},
    "LapNumber": {"unit": "count", "unit_status": "official", "notes": ""},
    "RacePosition": {"unit": "position", "unit_status": "official", "notes": ""},
    "Accel": {"unit": "raw 0..255", "unit_status": "official", "notes": "U8 input"},
    "Brake": {"unit": "raw 0..255", "unit_status": "official", "notes": "U8 input"},
    "Clutch": {"unit": "raw 0..255", "unit_status": "official", "notes": ""},
    "HandBrake": {"unit": "raw 0..255", "unit_status": "official", "notes": ""},
    "Gear": {"unit": "gear", "unit_status": "official", "notes": ""},
    "Steer": {"unit": "raw -127..127", "unit_status": "official", "notes": "S8"},
    "NormalizedDrivingLine": {"unit": "raw -127..127", "unit_status": "official", "notes": ""},
    "NormalizedAIBrakeDifference": {"unit": "raw -127..127", "unit_status": "official", "notes": ""},
    "TireWearFrontLeft": {"unit": "raw", "unit_status": "official", "notes": "FM2023 Dash only"},
    "TireWearFrontRight": {"unit": "raw", "unit_status": "official", "notes": ""},
    "TireWearRearLeft": {"unit": "raw", "unit_status": "official", "notes": ""},
    "TireWearRearRight": {"unit": "raw", "unit_status": "official", "notes": ""},
    "TrackOrdinal": {"unit": "id", "unit_status": "official", "notes": "FM2023 Dash only"},
}


@dataclass(frozen=True)
class PacketLayout:
    name: str
    size: int
    dash_base: int | None
    extra_base: int | None
    status: str
    note: str


LAYOUTS: dict[int, PacketLayout] = {
    232: PacketLayout(
        "sled", 232, None, None, "official_field_order",
        "FM7/FM2023 Sled field order from official Data Out documentation.",
    ),
    311: PacketLayout(
        "dash_fm7", 311, 232, None, "official_field_order",
        "FM7/FM2023 Dash field order; dash block begins at byte 232.",
    ),
    331: PacketLayout(
        "dash_fm2023", 331, 232, 311, "official_field_order_size_community",
        "Official FM2023 field order including TireWear x4 and TrackOrdinal; 331-byte size is community-reported.",
    ),
    324: PacketLayout(
        "dash_horizon", 324, 244, None, "community_unverified",
        "Horizon 324-byte layout: 12-byte pad after sled, 79-byte dash at 244, 1 trailing byte. Not verified here.",
    ),
}


@dataclass
class ParsedPacket:
    packet_size: int
    layout: str
    layout_status: str
    valid: bool
    fields: dict[str, float | int] = field(default_factory=dict)
    errors: list[str] = field(default_factory=list)


def _unpack_group(data: bytes, fields: list[tuple[str, int, str]], base: int = 0) -> dict[str, float | int]:
    values: dict[str, float | int] = {}
    for name, offset, fmt in fields:
        absolute = base + offset
        if absolute + struct.calcsize("<" + fmt) > len(data):
            raise ValueError(f"truncated field {name}")
        values[name] = struct.unpack_from("<" + fmt, data, absolute)[0]
    return values


def validate_fields(fields: dict[str, float | int], layout: str) -> list[str]:
    errors: list[str] = []
    for name, value in list(fields.items()):
        if isinstance(value, float) and not math.isfinite(value):
            errors.append(f"non-finite field: {name}")
            del fields[name]
    if "IsRaceOn" in fields and fields["IsRaceOn"] not in (0, 1):
        errors.append("IsRaceOn must be 0 or 1")
    if "TimestampMS" not in fields:
        errors.append("TimestampMS missing")
    if "DrivetrainType" in fields and fields["DrivetrainType"] not in (0, 1, 2):
        errors.append("DrivetrainType must be 0, 1, or 2")
    if "CarClass" in fields and not (0 <= fields["CarClass"] <= 7):
        errors.append("CarClass outside 0..7")
    if "CarPerformanceIndex" in fields and not (100 <= fields["CarPerformanceIndex"] <= 999):
        errors.append("CarPerformanceIndex outside 100..999")
    if "Speed" in fields and fields["Speed"] < 0:
        errors.append("Speed is negative")
    if "Gear" in fields and not (0 <= fields["Gear"] <= 20):
        errors.append("Gear outside 0..20")
    if layout == "unknown":
        errors.append("unsupported packet layout")
    return errors


def parse_packet(data: bytes) -> ParsedPacket:
    size = len(data)
    layout = LAYOUTS.get(size)
    if layout is None:
        return ParsedPacket(size, "unknown", "unsupported", False, {},
                            [f"unsupported packet size: {size}"])
    fields = _unpack_group(data, SLED_FIELDS, 0)
    if layout.dash_base is not None:
        fields.update(_unpack_group(data, DASH_FIELDS, layout.dash_base))
    if layout.extra_base is not None:
        fields.update(_unpack_group(data, FM2023_EXTRA_FIELDS, layout.extra_base))
    errors = validate_fields(fields, layout.name)
    return ParsedPacket(size, layout.name, layout.status, not errors, fields, errors)


FLAT_COLUMNS = ["packet_size", "format", "layout_status", "valid", "errors"] + [
    name for name, _, _ in SLED_FIELDS
] + [name for name, _, _ in DASH_FIELDS] + [name for name, _, _ in FM2023_EXTRA_FIELDS]


def flatten_packet(packet: ParsedPacket) -> dict[str, object]:
    row: dict[str, object] = {
        "packet_size": packet.packet_size,
        "format": packet.layout,
        "layout_status": packet.layout_status,
        "valid": 1 if packet.valid else 0,
        "errors": ";".join(packet.errors),
    }
    for name in FLAT_COLUMNS[5:]:
        if name in packet.fields:
            row[name] = packet.fields[name]
    return row


class RawCaptureWriter:
    """Writes length-prefixed raw UDP packets with receive timestamps."""

    def __init__(self, path: Path):
        self.path = Path(path)
        self.path.parent.mkdir(parents=True, exist_ok=True)
        self._handle = self.path.open("wb")
        self._handle.write(RAW_MAGIC)
        self._seq = 0

    def write(self, recv_time_s: float, data: bytes) -> None:
        self._seq += 1
        self._handle.write(struct.pack("<IdH", self._seq, float(recv_time_s), len(data)))
        self._handle.write(data)
        self._handle.flush()

    def close(self) -> None:
        self._handle.close()

    def __enter__(self) -> "RawCaptureWriter":
        return self

    def __exit__(self, *_exc: object) -> None:
        self.close()


def read_raw_capture(path: Path) -> list[tuple[float, bytes]]:
    raw = Path(path).read_bytes()
    if not raw.startswith(RAW_MAGIC):
        raise ValueError("not a Vectrune raw capture (missing VRRAW1 header)")
    offset = len(RAW_MAGIC)
    packets: list[tuple[float, bytes]] = []
    while offset < len(raw):
        if offset + struct.calcsize("<IdH") > len(raw):
            raise ValueError("truncated raw capture header")
        _seq, recv_time, length = struct.unpack_from("<IdH", raw, offset)
        offset += struct.calcsize("<IdH")
        if offset + length > len(raw):
            raise ValueError("truncated raw capture payload")
        packets.append((recv_time, raw[offset:offset + length]))
        offset += length
    return packets


def _cast_field(name: str, raw: str) -> float | int | None:
    if raw == "":
        return None
    try:
        if name in {"packet_size", "IsRaceOn", "TimestampMS", "CarOrdinal", "CarClass",
                    "CarPerformanceIndex", "DrivetrainType", "NumCylinders", "LapNumber",
                    "RacePosition", "Accel", "Brake", "Clutch", "HandBrake", "Gear",
                    "Steer", "NormalizedDrivingLine", "NormalizedAIBrakeDifference",
                    "WheelOnRumbleStripFrontLeft", "WheelOnRumbleStripFrontRight",
                    "WheelOnRumbleStripRearLeft", "WheelOnRumbleStripRearRight", "TrackOrdinal"}:
            return int(float(raw))
        return float(raw)
    except ValueError:
        return None


def read_csv_packets(path: Path) -> list[ParsedPacket]:
    packets: list[ParsedPacket] = []
    with Path(path).open(newline="") as handle:
        reader = csv.DictReader(handle)
        for row in reader:
            try:
                size = int(float(row.get("packet_size", "0") or 0))
            except ValueError:
                size = 0
            layout = row.get("format") or "unknown"
            status = row.get("layout_status") or "unknown"
            valid_raw = (row.get("valid") or "1").strip().lower()
            valid = valid_raw not in {"0", "false", "no"}
            errors = [e for e in (row.get("errors") or "").split(";") if e]
            fields: dict[str, float | int] = {}
            for name in FLAT_COLUMNS[5:]:
                if name not in row or row[name] == "":
                    continue
                value = _cast_field(name, row[name])
                if value is not None:
                    fields[name] = value
            if not errors:
                errors = validate_fields(fields, layout)
                valid = not errors and valid
            packets.append(ParsedPacket(size, layout, status, valid, fields, errors))
    return packets


def load_capture(path: Path) -> list[ParsedPacket]:
    path = Path(path)
    suffix = path.suffix.lower()
    if suffix in {".raw", ".proc", ".bin"}:
        packets = []
        for _ts, data in read_raw_capture(path):
            packets.append(parse_packet(data))
        return packets
    if suffix == ".csv":
        return read_csv_packets(path)
    raise ValueError(f"unsupported capture extension: {path.suffix}")


def _expected_fields(layouts: set[str]) -> dict[str, str]:
    # Every documented Data Out field is expected somewhere; a field absent
    # from the captured layout(s) is reported as unavailable, never zero.
    reason = "not exposed by captured layout(s): " + ", ".join(sorted(layouts) or ["none"])
    return {name: reason for name in FIELD_META}


def _metric(available: bool, value: float | None, unit: str, source: str, unit_status: str,
            note: str = "") -> dict[str, object]:
    return {
        "available": available,
        "value": value if available and value is not None and math.isfinite(value) else None,
        "unit": unit,
        "source": source,
        "unit_status": unit_status,
        "note": note,
    }


def _unwrap_timestamps(packets: list[ParsedPacket]) -> tuple[list[int], dict[str, int]]:
    carry = 0
    previous_raw: int | None = None
    previous_unwrapped: int | None = None
    wrap_events = 0
    non_monotonic = 0
    duplicates = 0
    timestamps: list[int] = []
    for packet in packets:
        if "TimestampMS" not in packet.fields:
            continue
        raw = int(packet.fields["TimestampMS"])
        if previous_raw is not None and raw < previous_raw:
            if previous_raw - raw > HALF_WRAP:
                carry += UINT32_WRAP
                wrap_events += 1
            else:
                non_monotonic += 1
        ts = raw + carry
        if previous_unwrapped is not None:
            if ts == previous_unwrapped:
                duplicates += 1
            elif ts < previous_unwrapped:
                non_monotonic += 1
        timestamps.append(ts)
        previous_raw = raw
        previous_unwrapped = ts
    return timestamps, {
        "timestamp_wrap_events": wrap_events,
        "non_monotonic_timestamps": non_monotonic,
        "duplicate_timestamps": duplicates,
    }


def _timed_frames(packets: list[ParsedPacket]) -> list[tuple[int, ParsedPacket]]:
    frames: list[tuple[int, ParsedPacket]] = []
    carry = 0
    previous_raw: int | None = None
    for packet in packets:
        if "TimestampMS" not in packet.fields:
            continue
        raw = int(packet.fields["TimestampMS"])
        if previous_raw is not None and raw < previous_raw and previous_raw - raw > HALF_WRAP:
            carry += UINT32_WRAP
        frames.append((raw + carry, packet))
        previous_raw = raw
    return frames


def _derive_metrics(frames: list[tuple[int, ParsedPacket]]) -> dict[str, dict[str, object]]:
    metrics: dict[str, dict[str, object]] = {}

    def values(name: str) -> list[float]:
        return [float(packet.fields[name]) for _ts, packet in frames if name in packet.fields]

    speeds = values("Speed")
    if speeds:
        metrics["max_speed_kmh"] = _metric(True, max(speeds) * 3.6, "km/h", "telemetry Speed",
                                           "community_unverified",
                                           "Speed treated as m/s based on community parsers; confirm in-game")
    else:
        velocity = [
            math.sqrt(float(p.fields.get("VelocityX", 0.0)) ** 2 +
                      float(p.fields.get("VelocityY", 0.0)) ** 2 +
                      float(p.fields.get("VelocityZ", 0.0)) ** 2) * 3.6
            for _ts, p in frames if all(k in p.fields for k in ("VelocityX", "VelocityY", "VelocityZ"))
        ]
        if velocity:
            metrics["max_speed_kmh"] = _metric(
                True, max(velocity), "km/h", "telemetry velocity magnitude", "community_unverified",
                "Velocity treated as m/s based on community parsers; not independently verified")
        else:
            metrics["max_speed_kmh"] = _metric(False, None, "km/h", "telemetry Speed", "community_unverified",
                                               "Speed and velocity fields are not present in this capture")

    monotonic = all(frames[i][0] <= frames[i + 1][0] for i in range(len(frames) - 1))
    if monotonic and speeds and len(frames) == len(speeds):
        start_index = None
        for index, (_ts, packet) in enumerate(frames):
            speed = packet.fields.get("Speed")
            if speed is not None and speed <= 0.5:
                start_index = index
                break
        if start_index is not None:
            start_speed = float(frames[start_index][1].fields["Speed"])
            threshold = 100.0 / 3.6
            finish_index = None
            for index in range(start_index + 1, len(frames)):
                speed = frames[index][1].fields.get("Speed")
                if speed is not None and speed >= threshold:
                    finish_index = index
                    break
            if finish_index is not None:
                elapsed = (frames[finish_index][0] - frames[start_index][0]) / 1000.0
                metrics["launch_0_100_kmh_s"] = _metric(
                    True, elapsed, "s", "telemetry Speed + TimestampMS", "community_unverified",
                    "standstill-to-100 km/h detection; launch intent is not independently confirmed")
            else:
                metrics["launch_0_100_kmh_s"] = _metric(False, None, "s", "telemetry Speed + TimestampMS",
                                                        "community_unverified",
                                                        "100 km/h threshold not reached after standstill")
        else:
            metrics["launch_0_100_kmh_s"] = _metric(False, None, "s", "telemetry Speed + TimestampMS",
                                                    "community_unverified", "no standstill sample (speed <= 0.5 m/s)")
    else:
        reason = "timestamp inconsistency" if not monotonic else "Speed/timestamps unavailable"
        metrics["launch_0_100_kmh_s"] = _metric(False, None, "s", "telemetry Speed + TimestampMS",
                                                "community_unverified", reason)

    # Braking 100 -> 0 km/h.
    if monotonic and speeds and len(frames) == len(speeds):
        threshold = 100.0 / 3.6
        start_index = None
        for index in range(len(frames)):
            speed = frames[index][1].fields.get("Speed")
            if speed is None or speed < threshold:
                continue
            next_speed = frames[index + 1][1].fields.get("Speed") if index + 1 < len(frames) else None
            brake = frames[index][1].fields.get("Brake")
            if next_speed is not None and next_speed < speed and (brake is None or brake > 0):
                start_index = index
                break
        if start_index is not None:
            finish_index = None
            for index in range(start_index + 1, len(frames)):
                speed = frames[index][1].fields.get("Speed")
                if speed is not None and speed <= 0.5:
                    finish_index = index
                    break
            if finish_index is not None:
                start_packet = frames[start_index][1]
                end_packet = frames[finish_index][1]
                if "DistanceTraveled" in start_packet.fields and "DistanceTraveled" in end_packet.fields:
                    distance = float(end_packet.fields["DistanceTraveled"]) - float(start_packet.fields["DistanceTraveled"])
                    source = "telemetry DistanceTraveled"
                    note = "DistanceTraveled treated as meters (community-documented)"
                else:
                    distance = 0.0
                    for index in range(start_index, finish_index):
                        ts0, p0 = frames[index]
                        ts1, p1 = frames[index + 1]
                        v0 = float(p0.fields.get("Speed", 0.0))
                        v1 = float(p1.fields.get("Speed", 0.0))
                        distance += 0.5 * (v0 + v1) * ((ts1 - ts0) / 1000.0)
                    source = "integrated telemetry Speed + TimestampMS"
                    note = "distance integrated from community-documented Speed unit; measurement error not quantified"
                elapsed = (frames[finish_index][0] - frames[start_index][0]) / 1000.0
                metrics["braking_distance_100_0_m"] = _metric(
                    True, distance, "m", source, "community_unverified", note)
                metrics["braking_time_100_0_s"] = _metric(
                    True, elapsed, "s", source, "community_unverified", note)
            else:
                metrics["braking_distance_100_0_m"] = _metric(
                    False, None, "m", "telemetry DistanceTraveled / Speed", "community_unverified",
                    "vehicle did not decelerate to standstill after crossing 100 km/h")
        else:
            metrics["braking_distance_100_0_m"] = _metric(
                False, None, "m", "telemetry DistanceTraveled / Speed", "community_unverified",
                "no deceleration event starting at or above 100 km/h")
    else:
        reason = "timestamp inconsistency" if not monotonic else "Speed/timestamps unavailable"
        metrics["braking_distance_100_0_m"] = _metric(
            False, None, "m", "telemetry DistanceTraveled / Speed", "community_unverified", reason)

    slip_values = []
    for name in ("TireSlipRatioFrontLeft", "TireSlipRatioFrontRight",
                 "TireSlipRatioRearLeft", "TireSlipRatioRearRight"):
        for _ts, packet in frames:
            if name in packet.fields:
                slip_values.append(abs(float(packet.fields[name])))
    if slip_values:
        metrics["peak_wheelspin_slip_ratio"] = _metric(
            True, max(slip_values), "ratio", "telemetry TireSlipRatio", "official",
            "0 = full grip; |ratio| > 1 indicates loss of grip")
    else:
        metrics["peak_wheelspin_slip_ratio"] = _metric(
            False, None, "ratio", "telemetry TireSlipRatio", "official",
            "TireSlipRatio fields are not present in this capture")

    gear_values = [int(packet.fields["Gear"]) for _ts, packet in frames if "Gear" in packet.fields]
    if gear_values:
        transitions = sum(1 for i in range(1, len(gear_values)) if gear_values[i] != gear_values[i - 1])
        metrics["gear_transition_count"] = _metric(
            True, float(transitions), "count", "telemetry Gear", "official", "")
    else:
        metrics["gear_transition_count"] = _metric(
            False, None, "count", "telemetry Gear", "official",
            "Gear field is not present in this capture")

    best_lap = [float(p.fields["BestLap"]) for _ts, p in frames if "BestLap" in p.fields and p.fields["BestLap"] > 0]
    if best_lap:
        metrics["best_lap_s"] = _metric(True, best_lap[-1], "s", "telemetry BestLap",
                                        "community_unverified", "lap time unit community-documented as seconds")
    else:
        metrics["best_lap_s"] = _metric(False, None, "s", "telemetry BestLap", "community_unverified",
                                        "BestLap unavailable or zero")
    last_lap = [float(p.fields["LastLap"]) for _ts, p in frames if "LastLap" in p.fields and p.fields["LastLap"] > 0]
    if last_lap:
        metrics["last_lap_s"] = _metric(True, last_lap[-1], "s", "telemetry LastLap",
                                        "community_unverified", "lap time unit community-documented as seconds")
    else:
        metrics["last_lap_s"] = _metric(False, None, "s", "telemetry LastLap", "community_unverified",
                                        "LastLap unavailable or zero")
    lap_numbers = [int(p.fields["LapNumber"]) for _ts, p in frames if "LapNumber" in p.fields]
    if lap_numbers:
        metrics["lap_count"] = _metric(True, float(max(lap_numbers)), "count", "telemetry LapNumber",
                                       "official", "")
    else:
        metrics["lap_count"] = _metric(False, None, "count", "telemetry LapNumber", "official",
                                       "LapNumber unavailable")

    lateral = [abs(float(p.fields["AccelerationX"])) for _ts, p in frames if "AccelerationX" in p.fields]
    if lateral:
        metrics["max_lateral_accel_m_s2"] = _metric(
            True, max(lateral), "m/s^2", "telemetry AccelerationX", "community_unverified",
            "acceleration unit is community-documented; sign/axis convention not verified here")
    else:
        metrics["max_lateral_accel_m_s2"] = _metric(
            False, None, "m/s^2", "telemetry AccelerationX", "community_unverified",
            "AccelerationX not present in this capture")

    yaw_rates = [abs(float(p.fields["AngularVelocityY"])) for _ts, p in frames if "AngularVelocityY" in p.fields]
    if yaw_rates:
        metrics["max_yaw_rate_rad_s"] = _metric(
            True, max(yaw_rates), "rad/s", "telemetry AngularVelocityY", "community_unverified",
            "unit treated as rad/s based on community parsers; confirm before validation use")
    else:
        metrics["max_yaw_rate_rad_s"] = _metric(
            False, None, "rad/s", "telemetry AngularVelocityY", "community_unverified",
            "AngularVelocityY not present in this capture")

    travel = []
    for name in ("SuspensionTravelMetersFrontLeft", "SuspensionTravelMetersFrontRight",
                 "SuspensionTravelMetersRearLeft", "SuspensionTravelMetersRearRight"):
        travel.extend(float(p.fields[name]) for _ts, p in frames if name in p.fields)
    if travel:
        metrics["suspension_travel_max_m"] = _metric(
            True, max(travel), "m", "telemetry SuspensionTravelMeters", "official", "")
    else:
        metrics["suspension_travel_max_m"] = _metric(
            False, None, "m", "telemetry SuspensionTravelMeters", "official",
            "SuspensionTravelMeters not present in this capture")

    temps = []
    for name in ("TireTempFrontLeft", "TireTempFrontRight", "TireTempRearLeft", "TireTempRearRight"):
        temps.extend(float(p.fields[name]) for _ts, p in frames if name in p.fields)
    if temps:
        metrics["tire_temp_max_raw"] = _metric(
            True, max(temps), "raw (community Fahrenheit, unverified)", "telemetry TireTemp",
            "community_unverified", "not converted; unit not established by official field list")
    else:
        metrics["tire_temp_max_raw"] = _metric(
            False, None, "raw (community Fahrenheit, unverified)", "telemetry TireTemp",
            "community_unverified", "TireTemp fields are not present in this capture")
    return metrics


def analyze_session(packets: list[ParsedPacket], max_gap_ms: float = 500.0) -> dict[str, object]:
    valid_packets = [p for p in packets if p.valid]
    layouts = sorted({p.layout for p in packets})
    statuses = sorted({p.layout_status for p in packets})
    timestamps, timestamp_info = _unwrap_timestamps(valid_packets)
    gaps = [b - a for a, b in zip(timestamps, timestamps[1:])]
    max_gap = max(gaps) if gaps else None
    duration = ((timestamps[-1] - timestamps[0]) / 1000.0) if len(timestamps) >= 2 else None

    race_on = sum(1 for p in valid_packets if p.fields.get("IsRaceOn") == 1)
    race_off = sum(1 for p in valid_packets if p.fields.get("IsRaceOn") == 0)
    flags: list[str] = []
    if not valid_packets:
        flags.append("no_valid_packets")
    if len(valid_packets) != len(packets):
        flags.append("invalid_packets_present")
    if timestamp_info["non_monotonic_timestamps"]:
        flags.append("non_monotonic_timestamps")
    if timestamp_info["duplicate_timestamps"]:
        flags.append("duplicate_timestamps")
    if max_gap is not None and max_gap > max_gap_ms:
        flags.append("timestamp_gap_exceeds_threshold")
    if valid_packets and race_on == 0:
        flags.append("no_race_on_samples")

    signals: dict[str, dict[str, object]] = {}
    seen_names: set[str] = set()
    for packet in packets:
        seen_names.update(packet.fields.keys())
    for name in sorted(seen_names):
        values = [float(p.fields[name]) for p in valid_packets if name in p.fields]
        if not values:
            continue
        meta = FIELD_META.get(name, {"unit": "unknown", "unit_status": "unknown", "notes": ""})
        signals[name] = {
            "count": len(values),
            "unit": meta["unit"],
            "unit_status": meta["unit_status"],
            "min": min(values),
            "max": max(values),
            "mean": sum(values) / len(values),
        }
    unavailable: list[dict[str, str]] = []
    expected = _expected_fields(set(layouts))
    for name in sorted(expected):
        if name not in signals:
            reason = expected[name]
            if name in seen_names:
                reason = "invalid_or_non_finite_values_only"
            unavailable.append({"field": name, "reason": reason})

    frames = _timed_frames(valid_packets)
    derived = _derive_metrics(frames)

    return {
        "record_type": "telemetry_session",
        "schema_version": 1,
        "source": {
            "packet_count": len(packets),
            "valid_packet_count": len(valid_packets),
            "invalid_packet_count": len(packets) - len(valid_packets),
            "layouts": layouts,
            "layout_statuses": statuses,
            "invalid_packet_errors": sorted({e for p in packets for e in p.errors})[:20],
        },
        "completeness": {
            "complete": not flags,
            "flags": flags,
            "duration_s": duration,
            "max_gap_ms": max_gap,
            "max_gap_threshold_ms": max_gap_ms,
            "race_on_samples": race_on,
            "race_off_samples": race_off,
            **timestamp_info,
        },
        "signals": {
            "available": signals,
            "unavailable": unavailable,
        },
        "derived_metrics": derived,
        "notes": [
            "Telemetry summaries are not benchmark evidence until attached to a benchmark record.",
            "Signals with community unit_status require confirmation before release-level claims.",
        ],
    }


def main(argv: list[str] | None = None) -> int:
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    sub = parser.add_subparsers(dest="command", required=True)
    summarize = sub.add_parser("summarize", help="summarize a raw or CSV Data Out capture")
    summarize.add_argument("path", type=Path)
    summarize.add_argument("--out", type=Path)
    summarize.add_argument("--max-gap-ms", type=float, default=500.0)
    args = parser.parse_args(argv)

    packets = load_capture(args.path)
    report = analyze_session(packets, max_gap_ms=args.max_gap_ms)
    text = json.dumps(report, indent=2, sort_keys=True) + "\n"
    if args.out:
        args.out.parent.mkdir(parents=True, exist_ok=True)
        args.out.write_text(text)
        print(f"wrote {args.out}: {len(packets)} packets, {report['source']['valid_packet_count']} valid",
              file=sys.stderr)
    else:
        sys.stdout.write(text)
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
