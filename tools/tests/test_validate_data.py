import json
import pathlib
import subprocess
import sys
import tempfile
import unittest

ROOT = pathlib.Path(__file__).resolve().parents[2]
sys.path.insert(0, str(ROOT / "tools"))
import validate_data as vd  # noqa: E402

VALID = ROOT / "data" / "fixtures" / "valid"
INVALID = ROOT / "data" / "fixtures" / "invalid"

PROV_OK = {
    "source_id": "SRC-TEST-001", "source_type": "synthetic_test", "source_date": "2026-12-22",
    "game_id": "SYNTH_TEST", "game_version": "synthetic-0", "verification_status": "estimate",
    "confidence": "low", "recorded_by": "team", "second_check": None, "revision": 1,
}
GAME = {
    "record_type": "game", "schema_version": 1, "revision": 1, "game_id": "SYNTH_TEST", "title": "t",
    "data_out": {"packet_sizes_bytes": [324], "avoid_port_range": [5200, 5300]}, "provenance": [PROV_OK],
}
RANGE = {
    "record_type": "range", "schema_version": 1, "revision": 1, "game_id": "SYNTH_TEST",
    "control_id": "brake_balance", "unit": "percent", "min": 40, "max": 70, "step": 1,
    "provenance": [PROV_OK],
}


def write(dirpath, name, doc):
    p = pathlib.Path(dirpath) / name
    p.write_text(json.dumps(doc))
    return p


class ValidatorTests(unittest.TestCase):

    def rules(self, issues):
        return {i["rule"] for i in issues}

    def test_valid_fixtures_pass_dev_mode(self):
        self.assertEqual(vd.validate_dir(VALID, ship=False), [])

    def test_valid_fixtures_are_rejected_in_ship_mode(self):
        issues = vd.validate_dir(VALID, ship=True)
        self.assertIn("SHIP-001", self.rules(issues))
        # Every synthetic record must be blocked, not just some.
        files = {i["file"] for i in issues if i["rule"] == "SHIP-001"}
        self.assertGreaterEqual(len(files), 4)

    def test_manifest_expectations_hold(self):
        manifest = json.loads((INVALID / "MANIFEST.json").read_text())
        for name, rule in manifest.items():
            with self.subTest(fixture=name):
                issues = vd.validate_paths([INVALID / name], ship=False)
                self.assertIn(rule, self.rules(issues), f"expected {rule}, got {issues}")

    def test_missing_game_reference(self):
        with tempfile.TemporaryDirectory() as d:
            doc = dict(RANGE, game_id="OTHER_GAME")
            write(d, "r.json", doc)
            self.assertIn("REF-001", self.rules(vd.validate_dir(d)))

    def test_duplicate_records_detected(self):
        with tempfile.TemporaryDirectory() as d:
            write(d, "g.json", GAME)
            write(d, "r1.json", RANGE)
            write(d, "r2.json", RANGE)
            self.assertIn("DUP-001", self.rules(vd.validate_dir(d)))

    def test_unresolved_conflict_blocked_in_ship_mode_only(self):
        verified = dict(PROV_OK, verification_status="verified_official", source_type="official_document",
                        conflict_with=["SRC-OTHER-002"])
        with tempfile.TemporaryDirectory() as d:
            write(d, "g.json", dict(GAME, provenance=[verified]))
            self.assertNotIn("CONF-001", self.rules(vd.validate_dir(d, ship=False)))
            self.assertIn("CONF-001", self.rules(vd.validate_dir(d, ship=True)))

    def test_verified_official_passes_ship_mode(self):
        verified = dict(PROV_OK, verification_status="verified_official", source_type="official_document")
        with tempfile.TemporaryDirectory() as d:
            write(d, "g.json", dict(GAME, provenance=[verified]))
            self.assertEqual(vd.validate_dir(d, ship=True), [])

    def test_range_step_larger_than_span(self):
        with tempfile.TemporaryDirectory() as d:
            write(d, "g.json", GAME)
            write(d, "r.json", dict(RANGE, step=50))
            self.assertIn("RNG-003", self.rules(vd.validate_dir(d)))

    def test_cli_exit_codes(self):
        script = ROOT / "tools" / "validate_data.py"
        ok = subprocess.run([sys.executable, str(script), str(VALID)], capture_output=True)
        bad = subprocess.run([sys.executable, str(script), str(INVALID)], capture_output=True)
        self.assertEqual(ok.returncode, 0, ok.stdout)
        self.assertEqual(bad.returncode, 1)


if __name__ == "__main__":
    unittest.main()
