import csv
import json
import math
import pathlib
import struct
import sys
import tempfile
import unittest

ROOT = pathlib.Path(__file__).resolve().parents[2]
sys.path.insert(0, str(ROOT / "tools"))
import telemetry  # noqa: E402
import benchmark_core as core  # noqa: E402


def _pack(buf, fmt, offset, value):
    struct.pack_into("<" + fmt, buf, offset, value)


def make_dash(size=331, ts=1000, speed=25.0, power=250000.0, torque=450.0,
              distance=10.0, best_lap=0.0, last_lap=0.0, lap_number=1,
              accel=255, brake=0, gear=3, steer=0, car_ordinal=42,
              car_class=3, performance_index=650, drivetrain=1):
    buf = bytearray(size)
    _pack(buf, "i", 0, 1)
    _pack(buf, "I", 4, ts)
    _pack(buf, "f", 8, 7500.0)
    _pack(buf, "f", 12, 900.0)
    _pack(buf, "f", 16, 4000.0)
    _pack(buf, "f", 68, 0.25)
    _pack(buf, "f", 72, 0.25)
    _pack(buf, "f", 76, 0.25)
    _pack(buf, "f", 80, 0.25)
    _pack(buf, "f", 84, 0.1)
    _pack(buf, "f", 88, 0.2)
    _pack(buf, "f", 92, 0.3)
    _pack(buf, "f", 96, 0.4)
    _pack(buf, "f", 148, 0.5)
    _pack(buf, "i", 212, car_ordinal)
    _pack(buf, "i", 216, car_class)
    _pack(buf, "i", 220, performance_index)
    _pack(buf, "i", 224, drivetrain)
    _pack(buf, "i", 228, 8)
    if size == 232:
        return bytes(buf)
    base = 244 if size == 324 else 232
    _pack(buf, "f", base + 0, 1.0)
    _pack(buf, "f", base + 4, 2.0)
    _pack(buf, "f", base + 8, 3.0)
    _pack(buf, "f", base + 12, speed)
    _pack(buf, "f", base + 16, power)
    _pack(buf, "f", base + 20, torque)
    _pack(buf, "f", base + 24, 180.0)
    _pack(buf, "f", base + 28, 180.0)
    _pack(buf, "f", base + 32, 180.0)
    _pack(buf, "f", base + 36, 180.0)
    _pack(buf, "f", base + 40, 5.0)
    _pack(buf, "f", base + 44, 50.0)
    _pack(buf, "f", base + 48, distance)
    _pack(buf, "f", base + 52, best_lap)
    _pack(buf, "f", base + 56, last_lap)
    _pack(buf, "f", base + 60, 12.0)
    _pack(buf, "f", base + 64, 15.0)
    _pack(buf, "H", base + 68, lap_number)
    _pack(buf, "B", base + 70, 2)
    _pack(buf, "B", base + 71, accel)
    _pack(buf, "B", base + 72, brake)
    _pack(buf, "B", base + 73, 0)
    _pack(buf, "B", base + 74, 0)
    _pack(buf, "B", base + 75, gear)
    _pack(buf, "b", base + 76, steer)
    _pack(buf, "b", base + 77, 0)
    _pack(buf, "b", base + 78, 0)
    if size == 331:
        for index, value in enumerate((0.25, 0.3, 0.35, 0.4)):
            _pack(buf, "f", 311 + index * 4, value)
        _pack(buf, "i", 327, 7)
    if size == 324:
        buf[323] = 0x52
    return bytes(buf)


class TelemetryParsingTests(unittest.TestCase):
    def test_fm2023_dash_offsets_and_fields(self):
        packet = telemetry.parse_packet(make_dash(size=331, speed=25.0, distance=123.4,
                                                  best_lap=62.5, last_lap=63.2, lap_number=3,
                                                  accel=200, brake=17, gear=4, steer=-50,
                                                  car_ordinal=99, car_class=5,
                                                  performance_index=702, drivetrain=2))
        self.assertTrue(packet.valid)
        self.assertEqual(packet.layout, "dash_fm2023")
        self.assertEqual(packet.layout_status, "official_field_order_size_community")
        self.assertAlmostEqual(packet.fields["Speed"], 25.0)
        self.assertAlmostEqual(packet.fields["Power"], 250000.0)
        self.assertAlmostEqual(packet.fields["Torque"], 450.0)
        self.assertAlmostEqual(packet.fields["DistanceTraveled"], 123.4, places=4)
        self.assertAlmostEqual(packet.fields["BestLap"], 62.5)
        self.assertAlmostEqual(packet.fields["LastLap"], 63.2, places=4)
        self.assertEqual(packet.fields["LapNumber"], 3)
        self.assertEqual(packet.fields["Accel"], 200)
        self.assertEqual(packet.fields["Brake"], 17)
        self.assertEqual(packet.fields["Gear"], 4)
        self.assertEqual(packet.fields["Steer"], -50)
        self.assertEqual(packet.fields["CarOrdinal"], 99)
        self.assertEqual(packet.fields["CarClass"], 5)
        self.assertEqual(packet.fields["CarPerformanceIndex"], 702)
        self.assertEqual(packet.fields["DrivetrainType"], 2)
        self.assertAlmostEqual(packet.fields["TireWearFrontLeft"], 0.25)
        self.assertEqual(packet.fields["TrackOrdinal"], 7)
        # Speed lives at the FM dash offset 244, not Horizon's 256.
        self.assertNotAlmostEqual(packet.fields["Speed"], 180.0)

    def test_fm7_dash_has_no_fm2023_extras(self):
        packet = telemetry.parse_packet(make_dash(size=311, speed=30.0))
        self.assertTrue(packet.valid)
        self.assertEqual(packet.layout, "dash_fm7")
        self.assertAlmostEqual(packet.fields["Speed"], 30.0)
        self.assertNotIn("TireWearFrontLeft", packet.fields)
        self.assertNotIn("TrackOrdinal", packet.fields)

    def test_sled_layout_does_not_invent_dash_fields(self):
        packet = telemetry.parse_packet(make_dash(size=232))
        self.assertTrue(packet.valid)
        self.assertEqual(packet.layout, "sled")
        self.assertNotIn("Speed", packet.fields)
        self.assertEqual(packet.fields["CarOrdinal"], 42)
        self.assertEqual(packet.fields["CarClass"], 3)
        self.assertEqual(packet.fields["CarPerformanceIndex"], 650)
        report = telemetry.analyze_session([packet])
        self.assertFalse(report["derived_metrics"]["launch_0_100_kmh_s"]["available"])
        self.assertIn("Speed", {item["field"] for item in report["signals"]["unavailable"]})

    def test_horizon_layout_marked_unverified(self):
        packet = telemetry.parse_packet(make_dash(size=324, speed=27.0))
        self.assertTrue(packet.valid)
        self.assertEqual(packet.layout, "dash_horizon")
        self.assertEqual(packet.layout_status, "community_unverified")
        self.assertAlmostEqual(packet.fields["Speed"], 27.0)
        self.assertNotIn("TireWearFrontLeft", packet.fields)

    def test_unknown_size_is_rejected(self):
        packet = telemetry.parse_packet(b"\x00" * 100)
        self.assertFalse(packet.valid)
        self.assertEqual(packet.layout, "unknown")
        self.assertEqual(packet.fields, {})
        self.assertTrue(any("unsupported packet size" in e for e in packet.errors))

    def test_invalid_values_are_flagged(self):
        bad = bytearray(make_dash(size=331))
        _pack(bad, "f", 244, float("nan"))
        packet = telemetry.parse_packet(bytes(bad))
        self.assertFalse(packet.valid)
        self.assertNotIn("Speed", packet.fields)
        self.assertTrue(any("non-finite" in e for e in packet.errors))

        bad = bytearray(make_dash(size=331))
        _pack(bad, "i", 216, 9)
        packet = telemetry.parse_packet(bytes(bad))
        self.assertFalse(packet.valid)
        self.assertTrue(any("CarClass" in e for e in packet.errors))

        bad = bytearray(make_dash(size=331))
        _pack(bad, "i", 0, 2)
        packet = telemetry.parse_packet(bytes(bad))
        self.assertFalse(packet.valid)
        self.assertTrue(any("IsRaceOn" in e for e in packet.errors))

        bad = bytearray(make_dash(size=311))
        _pack(bad, "f", 244, -3.0)
        packet = telemetry.parse_packet(bytes(bad))
        self.assertFalse(packet.valid)
        self.assertTrue(any("Speed is negative" in e for e in packet.errors))


class TelemetryPipelineTests(unittest.TestCase):
    def test_raw_capture_roundtrip(self):
        with tempfile.TemporaryDirectory() as tmp:
            path = pathlib.Path(tmp) / "capture.raw"
            p1 = make_dash(size=331, ts=1, speed=10.0)
            p2 = make_dash(size=311, ts=2, speed=11.0)
            with telemetry.RawCaptureWriter(path) as writer:
                writer.write(100.5, p1)
                writer.write(101.0, p2)
            records = telemetry.read_raw_capture(path)
            self.assertEqual(len(records), 2)
            self.assertAlmostEqual(records[0][0], 100.5)
            self.assertEqual(records[0][1], p1)
            self.assertEqual(records[1][1], p2)
            packets = telemetry.load_capture(path)
            self.assertEqual(len(packets), 2)
            self.assertTrue(all(p.valid for p in packets))

            bad = pathlib.Path(tmp) / "bad.raw"
            bad.write_bytes(b"nope")
            with self.assertRaises(ValueError):
                telemetry.read_raw_capture(bad)

    def test_csv_roundtrip_preserves_fields_and_validity(self):
        parsed = telemetry.parse_packet(make_dash(size=331, speed=25.0, lap_number=2, gear=4))
        row = telemetry.flatten_packet(parsed)
        row["recv_time"] = "2026-12-24T00:00:00.000Z"
        with tempfile.TemporaryDirectory() as tmp:
            path = pathlib.Path(tmp) / "capture.csv"
            with path.open("w", newline="") as handle:
                writer = csv.DictWriter(handle, fieldnames=telemetry.FLAT_COLUMNS + ["recv_time"])
                writer.writeheader()
                writer.writerow(row)
            packets = telemetry.load_capture(path)
            self.assertEqual(len(packets), 1)
            packet = packets[0]
            self.assertTrue(packet.valid)
            self.assertEqual(packet.layout, "dash_fm2023")
            self.assertAlmostEqual(packet.fields["Speed"], 25.0)
            self.assertEqual(packet.fields["LapNumber"], 2)
            self.assertEqual(packet.fields["Gear"], 4)
            self.assertAlmostEqual(packet.fields["TireWearRearRight"], 0.4, places=5)

    def test_session_derives_launch_and_speed_in_kmh(self):
        speeds = [0.0, 5.0, 14.0, 28.0, 30.0]
        packets = [
            telemetry.parse_packet(make_dash(size=311, ts=i * 100, speed=speed, accel=255))
            for i, speed in enumerate(speeds)
        ]
        report = telemetry.analyze_session(packets)
        self.assertTrue(report["completeness"]["complete"])
        self.assertAlmostEqual(report["derived_metrics"]["max_speed_kmh"]["value"], 108.0)
        launch = report["derived_metrics"]["launch_0_100_kmh_s"]
        self.assertTrue(launch["available"])
        self.assertAlmostEqual(launch["value"], 0.3, places=6)
        self.assertEqual(launch["unit_status"], "community_unverified")
        # Sled-only fields are reported as unavailable, not fabricated.
        unavailable = {item["field"] for item in report["signals"]["unavailable"]}
        self.assertIn("TireWearFrontLeft", unavailable)

    def test_session_derives_braking_distance_from_distance_traveled(self):
        speeds = [30.0, 22.0, 10.0, 0.0]
        distances = [100.0, 150.0, 190.0, 220.0]
        packets = [
            telemetry.parse_packet(make_dash(size=331, ts=i * 1000, speed=speeds[i],
                                              brake=200, distance=distances[i]))
            for i in range(4)
        ]
        report = telemetry.analyze_session(packets)
        braking = report["derived_metrics"]["braking_distance_100_0_m"]
        self.assertTrue(braking["available"])
        self.assertAlmostEqual(braking["value"], 120.0)
        self.assertEqual(braking["unit"], "m")
        self.assertAlmostEqual(report["derived_metrics"]["braking_time_100_0_s"]["value"], 3.0)

    def test_timestamp_wraparound_is_unwrapped(self):
        raw_times = [4294967200, 4294967290, 10, 20, 30]
        packets = [
            telemetry.parse_packet(make_dash(size=311, ts=ts, speed=10.0))
            for ts in raw_times
        ]
        report = telemetry.analyze_session(packets)
        completeness = report["completeness"]
        self.assertEqual(completeness["timestamp_wrap_events"], 1)
        self.assertEqual(completeness["non_monotonic_timestamps"], 0)
        self.assertTrue(completeness["complete"])
        self.assertAlmostEqual(completeness["duration_s"], 0.126, places=6)

    def test_non_monotonic_and_gap_are_flagged_and_disable_time_metrics(self):
        packets = [
            telemetry.parse_packet(make_dash(size=311, ts=1000, speed=0.0)),
            telemetry.parse_packet(make_dash(size=311, ts=500, speed=28.0)),
        ]
        report = telemetry.analyze_session(packets)
        self.assertFalse(report["completeness"]["complete"])
        self.assertIn("non_monotonic_timestamps", report["completeness"]["flags"])
        self.assertFalse(report["derived_metrics"]["launch_0_100_kmh_s"]["available"])

        packets = [
            telemetry.parse_packet(make_dash(size=311, ts=0, speed=0.0)),
            telemetry.parse_packet(make_dash(size=311, ts=600, speed=28.0)),
        ]
        report = telemetry.analyze_session(packets, max_gap_ms=500.0)
        self.assertFalse(report["completeness"]["complete"])
        self.assertIn("timestamp_gap_exceeds_threshold", report["completeness"]["flags"])
        self.assertAlmostEqual(report["completeness"]["max_gap_ms"], 600.0)

    def test_invalid_packet_and_empty_session(self):
        bad = telemetry.parse_packet(make_dash(size=331, car_class=99))
        report = telemetry.analyze_session([bad])
        self.assertFalse(report["completeness"]["complete"])
        self.assertIn("invalid_packets_present", report["completeness"]["flags"])
        self.assertIn("no_valid_packets", report["completeness"]["flags"])
        self.assertIsNone(report["completeness"]["duration_s"])

        report = telemetry.analyze_session([])
        self.assertFalse(report["completeness"]["complete"])
        self.assertIn("no_valid_packets", report["completeness"]["flags"])
        self.assertFalse(report["derived_metrics"]["max_speed_kmh"]["available"])

    def test_derived_metrics_report_unavailable_without_speed(self):
        packet = telemetry.parse_packet(make_dash(size=232))
        report = telemetry.analyze_session([packet])
        derived = report["derived_metrics"]
        for name in ("launch_0_100_kmh_s", "braking_distance_100_0_m", "best_lap_s",
                     "gear_transition_count"):
            self.assertFalse(derived[name]["available"], name)
            self.assertIsNone(derived[name]["value"], name)
        # AngularVelocityY is a Sled field and is present with its captured value.
        self.assertTrue(derived["max_yaw_rate_rad_s"]["available"])

    def test_session_summary_matches_schema(self):
        packets = [
            telemetry.parse_packet(make_dash(size=331, ts=0, speed=0.0, accel=255)),
            telemetry.parse_packet(make_dash(size=331, ts=100, speed=28.0, accel=255)),
        ]
        report = telemetry.analyze_session(packets)
        self.assertEqual(core.schema_errors(report, "telemetry-session.schema.json"), [])

    def test_cli_summarize_writes_json(self):
        with tempfile.TemporaryDirectory() as tmp:
            raw = pathlib.Path(tmp) / "session.raw"
            with telemetry.RawCaptureWriter(raw) as writer:
                writer.write(1.0, make_dash(size=311, ts=0, speed=20.0))
            out = pathlib.Path(tmp) / "summary.json"
            code = telemetry.main(["summarize", str(raw), "--out", str(out)])
            self.assertEqual(code, 0)
            report = json.loads(out.read_text())
            self.assertEqual(report["record_type"], "telemetry_session")
            self.assertEqual(report["source"]["valid_packet_count"], 1)
            self.assertAlmostEqual(report["derived_metrics"]["max_speed_kmh"]["value"], 72.0)


if __name__ == "__main__":
    unittest.main()
