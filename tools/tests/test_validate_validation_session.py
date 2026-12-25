import json
import pathlib
import unittest

ROOT = pathlib.Path(__file__).resolve().parents[2]
import sys
sys.path.insert(0, str(ROOT / "tools"))
import validate_validation_session as vvs  # noqa: E402


class ValidationSessionTests(unittest.TestCase):
    def test_template_is_rejected(self):
        record = json.loads((ROOT / "data/validation/template.json").read_text())
        errors = vvs.validate(record)
        self.assertTrue(any("vehicle_id" in e or "recorded" in e for e in errors))

    def test_improvement_without_observations_is_rejected(self):
        record = {
            "record_type": "validation_session",
            "game_version": "build",
            "vehicle_id": "x",
            "status": "recorded",
            "baseline_observed": False,
            "proposed_applied": False,
            "result_improved": True,
            "verification": "observed_unchecked",
        }
        errors = vvs.validate(record)
        self.assertTrue(any("improvement" in e for e in errors))

    def test_verified_without_second_check_is_rejected(self):
        record = {
            "record_type": "validation_session",
            "game_version": "build",
            "vehicle_id": "x",
            "status": "recorded",
            "baseline_observed": True,
            "proposed_applied": True,
            "result_improved": None,
            "verification": "independently_verified",
        }
        errors = vvs.validate(record)
        self.assertTrue(any("second_checked" in e for e in errors))


if __name__ == "__main__":
    unittest.main()
