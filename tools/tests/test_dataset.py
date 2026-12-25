import copy
import json
import pathlib
import sys
import tempfile
import unittest

ROOT = pathlib.Path(__file__).resolve().parents[2]
sys.path.insert(0, str(ROOT / "tools"))
import dataset as ds
import validate_data as vd

VALID = ROOT / "data" / "fixtures" / "valid"


class DatasetTests(unittest.TestCase):

    def test_existing_valid_fixtures_still_pass(self):
        self.assertEqual(vd.validate_dir(VALID), [])

    def test_manifest_is_deterministic_and_version_checked(self):
        first = ds.build_manifest(VALID)
        second = ds.build_manifest(VALID)
        self.assertEqual(first, second)
        self.assertEqual(first["content_hash"], second["content_hash"])
        manifest, issues = ds.import_dataset(VALID, expected_version=first["dataset_version"])
        self.assertEqual(issues, [])
        self.assertEqual(manifest["dataset_version"], first["dataset_version"])
        _, issues = ds.import_dataset(VALID, expected_version="wrong-version")
        self.assertIn("VER-001", {issue["rule"] for issue in issues})

    def test_export_import_round_trip(self):
        records = [doc for _, doc in ds.load_records(VALID)]
        with tempfile.TemporaryDirectory() as directory:
            manifest, issues = ds.export_dataset(records, directory, "synth-export-1")
            self.assertEqual(issues, [])
            self.assertEqual(manifest["dataset_version"], "synth-export-1")
            imported, import_issues = ds.import_dataset(directory, expected_version="synth-export-1")
            self.assertEqual(import_issues, [])
            self.assertEqual(imported["dataset_version"], "synth-export-1")
            self.assertEqual(len(imported["records"]), len(records))
            self.assertTrue((pathlib.Path(directory) / "dataset-manifest.json").exists())

    def test_completeness_report_identifies_missing_fields(self):
        report = ds.completeness_report(ds.load_records(VALID))
        self.assertEqual(report["summary"]["vehicles"], 2)
        vehicle = next(item for item in report["vehicles"] if item["vehicle_id"] == "synth-car-01")
        full_vehicle = next(item for item in report["vehicles"] if item["vehicle_id"] == "synth-car-full")
        self.assertTrue(full_vehicle["complete"])
        self.assertFalse(vehicle["complete"])
        self.assertIn("torque_nm", vehicle["missing_fields"])
        self.assertIn("power_curve", vehicle["missing_fields"])
        self.assertEqual(vehicle["calculations"]["gearing"]["support"], "partial")
        self.assertEqual(vehicle["calculations"]["tires"]["support"], "partial")

    def test_extended_catalog_metadata_conforms_to_schemas(self):
        game = json.loads((VALID / "game_synth.json").read_text())
        vehicle = json.loads((VALID / "vehicle_synth.json").read_text())
        upgrade = json.loads((VALID / "upgrade_synth.json").read_text())
        range_doc = json.loads((VALID / "range_synth.json").read_text())
        numeric_cell = copy.deepcopy(vehicle["stock"]["weight_kg"])
        numeric_cell["value"] = 400.0
        string_cell = {
            "value": "sport",
            "unit": "text",
            "provenance": copy.deepcopy(numeric_cell["provenance"]),
        }
        vehicle.update({
            "torque_nm": numeric_cell,
            "front_tire_size": string_cell,
            "rear_tire_size": string_cell,
            "gear_count": numeric_cell,
            "gear_ratios": [numeric_cell],
            "power_curve": [{"rpm": 6000, "value": numeric_cell}],
            "torque_curve": [{"rpm": 6000, "value": numeric_cell}],
        })
        upgrade.update({
            "compatibility": "selected_vehicles",
            "compatible_vehicle_ids": ["synth-car-01"],
            "effects": {
                "power_w": numeric_cell,
                "drivetrain": {"value": "RWD", "unit": "text", "provenance": string_cell["provenance"]},
                "tuning_parameter_changes": ["power_delivery"],
            },
        })
        range_doc.update({
            "range_known": True,
            "default_known": True,
            "default_value": 50,
            "compatibility": "selected_vehicles",
            "compatible_vehicle_ids": ["synth-car-01"],
            "required_upgrades": ["race-brakes"],
        })
        with tempfile.TemporaryDirectory() as directory:
            path = pathlib.Path(directory)
            for name, doc in (("game", game), ("vehicle", vehicle), ("upgrade", upgrade), ("range", range_doc)):
                (path / f"{name}.json").write_text(json.dumps(doc))
            self.assertEqual(vd.validate_dir(path), [])

    def test_unknown_range_is_explicit_and_not_a_numeric_error(self):
        game = json.loads((VALID / "game_synth.json").read_text())
        range_doc = json.loads((VALID / "range_synth.json").read_text())
        range_doc.update({"min": None, "max": None, "step": None, "range_known": False})
        with tempfile.TemporaryDirectory() as directory:
            path = pathlib.Path(directory)
            (path / "game.json").write_text(json.dumps(game))
            (path / "range.json").write_text(json.dumps(range_doc))
            issues = vd.validate_dir(path)
            self.assertNotIn("RNG-004", {issue["rule"] for issue in issues})
            self.assertEqual(issues, [])
            ship_issues = vd.validate_dir(path, ship=True)
            self.assertIn("SHIP-001", {issue["rule"] for issue in ship_issues})

    def test_manifest_detects_content_tampering(self):
        records = [doc for _, doc in ds.load_records(VALID)]
        with tempfile.TemporaryDirectory() as directory:
            ds.export_dataset(records, directory, "synth-export-1")
            game_path = next(pathlib.Path(directory).glob("game_*.json"))
            game = json.loads(game_path.read_text())
            game["title"] = "tampered"
            game_path.write_text(json.dumps(game))
            _, issues = ds.import_dataset(directory, expected_version="synth-export-1")
            self.assertIn("VER-002", {issue["rule"] for issue in issues})

    def test_cross_record_references_are_checked(self):
        game = json.loads((VALID / "game_synth.json").read_text())
        vehicle = json.loads((VALID / "vehicle_synth.json").read_text())
        vehicle["upgrades"] = ["missing-upgrade"]
        upgrade = json.loads((VALID / "upgrade_synth.json").read_text())
        upgrade["dependencies"] = ["missing-dependency"]
        range_doc = json.loads((VALID / "range_synth.json").read_text())
        range_doc["required_upgrades"] = ["missing-requirement"]
        with tempfile.TemporaryDirectory() as directory:
            path = pathlib.Path(directory)
            for name, doc in (("game", game), ("vehicle", vehicle), ("upgrade", upgrade), ("range", range_doc)):
                (path / f"{name}.json").write_text(json.dumps(doc))
            rules = {issue["rule"] for issue in vd.validate_dir(path)}
            self.assertIn("REF-002", rules)
            self.assertIn("REF-004", rules)
            self.assertIn("REF-006", rules)


if __name__ == "__main__":
    unittest.main()
