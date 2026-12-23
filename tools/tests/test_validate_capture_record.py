import json
import pathlib
import tempfile
import unittest

ROOT = pathlib.Path(__file__).resolve().parents[2]
import sys
sys.path.insert(0, str(ROOT / "tools"))
import validate_capture_record as vcr  # noqa: E402


def cell(value):
    return {"value": value, "unit": "n/a", "source": "garage"}


class CaptureRecordTests(unittest.TestCase):
    def test_empty_record_is_rejected(self):
        path = ROOT / "data/capture/records/2020-chevrolet-corvette-stingray-coupe.json"
        record = json.loads(path.read_text())
        errors = vcr.validate(record)
        self.assertTrue(any("game_version" in e for e in errors))
        self.assertTrue(any("second_check" in e for e in errors))

    def test_complete_confirmed_record_passes(self):
        record = {
            "record_type": "capture_record",
            "game_version": "build-1",
            "observer": "tester",
            "observed_date": "2026-12-23",
            "garage": {k: cell(1) for k in ("pi", "power", "weight", "drivetrain")},
            "data_out": {k: cell(1) for k in ("power_w", "torque_nm", "car_performance_index")},
            "second_check": {"reviewer": "other", "date": "2026-12-23", "result": "confirmed"},
            "promotion_allowed": False,
        }
        self.assertEqual(vcr.validate(record), [])


if __name__ == "__main__":
    unittest.main()
