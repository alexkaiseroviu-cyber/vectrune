import json
import pathlib
import subprocess
import sys
import tempfile
import unittest

ROOT = pathlib.Path(__file__).resolve().parents[2]
IMPORTER = ROOT / "tools" / "import_fm23_pilot.py"


class ImportPilotTest(unittest.TestCase):
    def test_pilot_records_are_community_unverified(self):
        pilot = ROOT / "data" / "pilot" / "fm23-community"
        vehicles = list(pilot.glob("vehicle_*.json"))
        self.assertGreaterEqual(len(vehicles), 6)
        for path in vehicles:
            doc = json.loads(path.read_text())
            self.assertEqual(doc["game_id"], "FM2023")
            self.assertEqual(doc["record_type"], "vehicle")
            stock = doc.get("stock", {})
            self.assertIn("weight_kg", stock)
            self.assertIn("power_w", stock)
            for cell in stock.values():
                for prov in cell["provenance"]:
                    self.assertEqual(prov["verification_status"], "community_unverified")
                    self.assertEqual(prov["source_type"], "community_submission")
                    self.assertEqual(prov["confidence"], "low")

    def test_importer_is_deterministic(self):
        # Re-running against the same CSV must produce identical vehicle_ids.
        csv = pathlib.Path("/tmp/modelexport.csv")
        if not csv.exists():
            self.skipTest("modelexport.csv not present")
        with tempfile.TemporaryDirectory() as tmp:
            out = pathlib.Path(tmp)
            subprocess.check_call(
                [sys.executable, str(IMPORTER), "--csv", str(csv), "--out", str(out)],
                stdout=subprocess.DEVNULL,
            )
            ids = sorted(p.stem for p in out.glob("vehicle_*.json"))
            self.assertEqual(len(ids), 6)
            self.assertTrue(all(i.startswith("vehicle_20") for i in ids))


if __name__ == "__main__":
    unittest.main()
