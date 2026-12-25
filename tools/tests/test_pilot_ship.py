import pathlib
import sys
import unittest

ROOT = pathlib.Path(__file__).resolve().parents[2]
sys.path.insert(0, str(ROOT / "tools"))
import validate_data as vd  # noqa: E402

PILOT = ROOT / "data" / "pilot" / "fm23-community"


class PilotShipTests(unittest.TestCase):
    def test_pilot_passes_dev_mode(self):
        self.assertEqual(vd.validate_dir(PILOT, ship=False), [])

    def test_pilot_is_rejected_in_ship_mode(self):
        issues = vd.validate_dir(PILOT, ship=True)
        self.assertTrue(issues)
        self.assertTrue(all(i["rule"] == "SHIP-001" for i in issues))
        files = {i["file"] for i in issues}
        self.assertTrue(any("vehicle_2020-chevrolet-corvette" in f for f in files))


if __name__ == "__main__":
    unittest.main()
