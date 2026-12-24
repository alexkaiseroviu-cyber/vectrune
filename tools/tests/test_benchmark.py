import contextlib
import copy
import io
import json
import math
import pathlib
import sys
import tempfile
import unittest

ROOT = pathlib.Path(__file__).resolve().parents[2]
sys.path.insert(0, str(ROOT / "tools"))
import benchmark  # noqa: E402
import benchmark_core as core  # noqa: E402

FIXTURE = ROOT / "data" / "benchmarks" / "synthetic" / "benchmark_synthetic_accel.json"
PROTOCOLS_DIR = ROOT / "data" / "benchmarks" / "protocols"


def load_fixture():
    return copy.deepcopy(json.loads(FIXTURE.read_text()))


def make_internal(record):
    record["record_class"] = "internal_observation"
    record["verification_status"] = "observed_unchecked"
    record["provenance"]["source_type"] = "internal_test"
    record["provenance"]["second_check"] = None
    return record


def make_independent(record, second_check="independent second-check note (unit test fixture)"):
    record["record_class"] = "independently_verified"
    record["verification_status"] = "independently_verified"
    record["provenance"]["source_type"] = "independent_verification"
    record["provenance"]["second_check"] = second_check
    return record


class BenchmarkValidationTests(unittest.TestCase):
    def setUp(self):
        self.protocols = benchmark.load_protocols(PROTOCOLS_DIR)
        self.assertIn("accel-0-100-kmh", self.protocols)

    def test_all_protocols_validate(self):
        self.assertEqual(len(self.protocols), 7)
        for protocol in self.protocols.values():
            self.assertEqual(core.validate_protocol(protocol), [], protocol["protocol_id"])
            self.assertEqual(protocol["status"], "procedure_only_untested")

    def test_synthetic_fixture_validates_against_protocol(self):
        record = load_fixture()
        protocol = self.protocols["accel-0-100-kmh"]
        self.assertEqual(core.validate_record(record, protocol), [])

    def test_synthetic_cannot_claim_verified(self):
        record = load_fixture()
        record["verification_status"] = "verified_in_game"
        errors = core.validate_record(record)
        self.assertTrue(any("verification_status" in e for e in errors))

    def test_independently_verified_requires_second_check(self):
        record = make_independent(load_fixture(), second_check=None)
        errors = core.validate_record(record)
        self.assertTrue(any("second_check" in e for e in errors))
        record = make_independent(load_fixture(), second_check="   ")
        errors = core.validate_record(record)
        self.assertTrue(any("second_check" in e for e in errors))

    def test_missing_limitations_is_rejected(self):
        record = load_fixture()
        del record["limitations"]
        errors = core.validate_record(record)
        self.assertTrue(any("limitations" in e for e in errors))

    def test_duplicate_attempt_id_is_rejected(self):
        record = load_fixture()
        record["baseline_attempts"][1]["attempt_id"] = "b1"
        errors = core.validate_record(record)
        self.assertTrue(any("duplicate attempt_id" in e for e in errors))

    def test_valid_attempt_requires_primary_metric_and_finite_values(self):
        record = load_fixture()
        record["baseline_attempts"][0]["measurements"] = {"other_metric": 1.0}
        errors = core.validate_record(record)
        self.assertTrue(any("lacks primary metric" in e for e in errors))

        record = load_fixture()
        record["baseline_attempts"][0]["measurements"]["time_0_100_kmh"] = float("nan")
        errors = core.validate_record(record)
        self.assertTrue(any("not finite" in e for e in errors))

    def test_invalid_attempt_requires_exclusion_reason(self):
        record = load_fixture()
        record["baseline_attempts"][3]["exclusion_reason"] = None
        errors = core.validate_record(record)
        self.assertTrue(any("exclusion_reason" in e for e in errors))

    def test_protocol_mismatches_are_rejected(self):
        protocol = self.protocols["accel-0-100-kmh"]
        record = load_fixture()
        record["primary_metric"]["minimum_practical_difference"] = 0.5
        self.assertTrue(any("minimum_practical_difference" in e
                            for e in core.validate_record(record, protocol)))

        record = load_fixture()
        record["minimum_attempts"] = 5
        self.assertTrue(any("minimum_attempts" in e
                            for e in core.validate_record(record, protocol)))

        record = load_fixture()
        record["discipline"] = "circuit"
        self.assertTrue(any("discipline" in e for e in core.validate_record(record, protocol)))

    def test_protocol_must_not_contain_results(self):
        protocol = copy.deepcopy(self.protocols["accel-0-100-kmh"])
        protocol["baseline_attempts"] = []
        errors = core.validate_protocol(protocol)
        self.assertTrue(any("baseline_attempts" in e for e in errors))

    def test_validate_cli_rejects_unknown_protocol(self):
        record = load_fixture()
        record["protocol_id"] = "missing-protocol"
        with tempfile.TemporaryDirectory() as tmp:
            path = pathlib.Path(tmp) / "bad.json"
            path.write_text(json.dumps(record))
            report = benchmark.validate_paths([path], PROTOCOLS_DIR)
            self.assertEqual(report["errors"], 1)
            self.assertTrue(any("unknown protocol_id" in e
                                for issue in report["issues"] for e in issue["errors"]))


class BenchmarkStatisticsTests(unittest.TestCase):
    def test_sample_statistics_and_outliers(self):
        attempts = [
            {"attempt_id": f"a{i}", "run_number": i + 1, "valid": True,
             "measurements": {"m": value}, "exclusion_reason": None}
            for i, value in enumerate([2.0, 4.0, 4.0, 4.0, 5.0, 5.0, 7.0, 9.0])
        ]
        stats = core.analyze_attempts(attempts, "m", core.policy_from())
        self.assertEqual(stats["valid"], 8)
        self.assertAlmostEqual(stats["mean"], 5.0)
        self.assertAlmostEqual(stats["median"], 4.5)
        self.assertAlmostEqual(stats["stddev"], math.sqrt(32.0 / 7.0), places=9)
        self.assertAlmostEqual(stats["range"], 7.0)

        attempts = [
            {"attempt_id": f"b{i}", "run_number": i + 1, "valid": True,
             "measurements": {"m": value}, "exclusion_reason": None}
            for i, value in enumerate([1.0, 2.0, 3.0, 4.0, 100.0])
        ]
        stats = core.analyze_attempts(attempts, "m", core.policy_from())
        self.assertEqual(stats["outlier_indices"], [4])
        stats = core.analyze_attempts(attempts, "m", core.policy_from({"exclude_outliers": True}))
        self.assertEqual(stats["used"], 4)
        self.assertAlmostEqual(stats["maximum"], 4.0)

    def test_invalid_and_missing_attempts_are_excluded(self):
        attempts = [
            {"attempt_id": "a", "run_number": 1, "valid": True, "measurements": {"m": 1.0}},
            {"attempt_id": "b", "run_number": 2, "valid": False, "measurements": {"m": 100.0}},
            {"attempt_id": "c", "run_number": 3, "valid": True, "measurements": {}},
            {"attempt_id": "d", "run_number": 4, "valid": True, "measurements": {"m": 3.0}},
        ]
        stats = core.analyze_attempts(attempts, "m", core.policy_from())
        self.assertEqual(stats["total"], 4)
        self.assertEqual(stats["valid"], 2)
        self.assertEqual(stats["used"], 2)
        self.assertAlmostEqual(stats["mean"], 2.0)

    def test_confidence_intervals(self):
        baseline = {"used": 3, "mean": 5.43, "stddev": 0.01}
        candidate = {"used": 3, "mean": 5.22, "stddev": 0.01}
        mean_ci = core.mean_confidence_interval(baseline, 0.95)
        self.assertTrue(mean_ci["valid"])
        self.assertLess(mean_ci["lower"], 5.43)
        self.assertGreater(mean_ci["upper"], 5.43)
        diff = core.difference_confidence_interval(baseline, candidate, 0.95)
        self.assertTrue(diff["valid"])
        self.assertLess(diff["upper"], 0.0)
        self.assertAlmostEqual(diff["lower"], -0.21 - diff["upper"] + 5.22 - 5.43, places=9)

        zero = core.difference_confidence_interval(
            {"used": 3, "mean": 5.0, "stddev": 0.0},
            {"used": 3, "mean": 4.9, "stddev": 0.0}, 0.95)
        self.assertTrue(zero["valid"])
        self.assertAlmostEqual(zero["lower"], -0.1)
        self.assertIn("zero observed variance", zero["note"])
        unsupported = core.mean_confidence_interval(baseline, 0.85)
        self.assertFalse(unsupported["valid"])

    def test_repeatability_classes_and_policy_override(self):
        stats = {"used": 3, "cv": 0.01, "cv_valid": True}
        self.assertEqual(core.classify_repeatability(stats, core.policy_from()), "repeatable")
        self.assertEqual(core.classify_repeatability(stats, core.policy_from({"cv_repeatable_max": 0.005})),
                         "moderate_variability")
        stats_high = {"used": 3, "cv": 0.2, "cv_valid": True}
        self.assertEqual(core.classify_repeatability(stats_high, core.policy_from()), "high_variability")
        stats_short = {"used": 2, "cv": 0.01, "cv_valid": True}
        self.assertEqual(core.classify_repeatability(stats_short, core.policy_from()),
                         "insufficient_samples")


class BenchmarkComparisonTests(unittest.TestCase):
    def test_synthetic_comparison_stays_synthetic(self):
        record = load_fixture()
        analysis = core.compare_record(record)
        self.assertTrue(analysis["comparable"])
        self.assertEqual(analysis["decision"], "improvement")
        self.assertTrue(analysis["practical_significance"])
        self.assertEqual(analysis["confidence"], "low")
        self.assertEqual(analysis["evidence"], "mathematically_feasible")
        self.assertAlmostEqual(analysis["delta"], -0.21, places=9)
        self.assertEqual(analysis["baseline"]["used"], 3)
        self.assertEqual(analysis["baseline"]["total"], 4)
        self.assertLess(analysis["difference_ci"]["upper"], 0.0)
        self.assertFalse(core.is_release_eligible(record, analysis))

    def test_internal_observation_is_empirically_evaluated_but_not_verified(self):
        record = make_internal(load_fixture())
        analysis = core.compare_record(record)
        self.assertEqual(analysis["decision"], "improvement")
        self.assertEqual(analysis["confidence"], "medium")
        self.assertEqual(analysis["evidence"], "empirically_evaluated")
        self.assertFalse(core.is_release_eligible(record, analysis))

    def test_independent_verified_can_be_release_eligible(self):
        record = make_independent(load_fixture())
        analysis = core.compare_record(record)
        self.assertEqual(analysis["confidence"], "high")
        self.assertEqual(analysis["evidence"], "release_eligible")
        self.assertTrue(core.is_release_eligible(record, analysis))

    def test_practical_threshold_and_missing_threshold(self):
        record = load_fixture()
        record["primary_metric"]["minimum_practical_difference"] = 1.0
        analysis = core.compare_record(record)
        self.assertEqual(analysis["decision"], "no_practical_difference")
        self.assertFalse(analysis["practical_significance"])

        record = load_fixture()
        record["primary_metric"]["minimum_practical_difference"] = None
        analysis = core.compare_record(record)
        self.assertEqual(analysis["decision"], "inconclusive")
        self.assertEqual(analysis["evidence"], "mathematically_feasible")

    def test_insufficient_attempts_and_high_variability(self):
        record = load_fixture()
        record["baseline_attempts"] = record["baseline_attempts"][:1]
        analysis = core.compare_record(record)
        self.assertEqual(analysis["decision"], "insufficient_data")

        record = load_fixture()
        record["baseline_attempts"] = [
            {"attempt_id": f"n{i}", "run_number": i + 1, "valid": True,
             "exclusion_reason": None, "measurements": {"time_0_100_kmh": value}, "notes": ""}
            for i, value in enumerate([4.5, 5.5, 6.5])
        ]
        analysis = core.compare_record(record)
        self.assertEqual(analysis["baseline_repeatability"], "high_variability")
        self.assertEqual(analysis["decision"], "inconclusive")

    def test_configuration_mismatch_is_not_comparable(self):
        record = load_fixture()
        record["vehicle"]["candidate"]["installed_upgrades"] = ["upgrade-a"]
        analysis = core.compare_record(record)
        self.assertFalse(analysis["comparable"])
        self.assertEqual(analysis["decision"], "not_comparable")
        self.assertIn("installed_upgrades", analysis["configuration_mismatches"])

        record = load_fixture()
        record["vehicle"]["candidate"]["configuration_hash"] = "other-hash"
        analysis = core.compare_record(record)
        self.assertEqual(analysis["decision"], "not_comparable")
        self.assertIn("configuration_hash", analysis["configuration_mismatches"])

    def test_invalid_record_yields_validation_errors(self):
        record = load_fixture()
        record["baseline_attempts"][0]["measurements"] = {}
        analysis = core.compare_record(record)
        self.assertEqual(analysis["decision"], "not_comparable")
        self.assertTrue(analysis["validation_errors"])


class BenchmarkReportTests(unittest.TestCase):
    def test_json_report_contains_required_sections(self):
        record = load_fixture()
        protocol = benchmark.load_protocols(PROTOCOLS_DIR)["accel-0-100-kmh"]
        report = core.make_report(record, protocol=protocol)
        self.assertEqual(report["record_type"], "benchmark_report")
        self.assertIn("SYNTHETIC", report["evidence_notice"])
        self.assertEqual(report["analysis"]["decision"], "improvement")
        self.assertEqual(len(report["baseline_attempts"]), 4)
        self.assertEqual(len(report["candidate_attempts"]), 3)
        self.assertIn("objective", report["protocol"])
        self.assertEqual(report["tunes"]["baseline"]["algorithm_version"], "heuristics-v2")
        self.assertEqual(report["content_sha256"], core.content_hash(record))

    def test_markdown_report_distinguishes_synthetic_and_measured(self):
        record = load_fixture()
        protocol = benchmark.load_protocols(PROTOCOLS_DIR)["accel-0-100-kmh"]
        markdown = core.render_markdown(core.make_report(record, protocol=protocol))
        self.assertIn("SYNTHETIC FIXTURE - NOT REAL-GAME EVIDENCE", markdown)
        self.assertIn("Individual test runs", markdown)
        self.assertIn("Aggregate results and variability", markdown)
        self.assertIn("Measured results versus model estimates", markdown)
        self.assertIn("heuristics-v2", markdown)
        self.assertIn("Known limitations", markdown)
        self.assertIn("Validation status", markdown)
        self.assertIn("b1", markdown)
        self.assertIn("c3", markdown)

    def test_calibration_dataset_excludes_unverified(self):
        synthetic = load_fixture()
        internal = make_internal(load_fixture())
        internal["benchmark_record_id"] = "bm-test-internal"
        independent = make_independent(load_fixture())
        independent["benchmark_record_id"] = "bm-test-independent"
        dataset = core.build_calibration_dataset([synthetic, internal, independent])
        self.assertEqual(dataset["included_benchmark_ids"], ["bm-test-independent"])
        self.assertEqual(sorted(dataset["excluded_benchmark_ids"]), ["bm-synthetic-accel-0001", "bm-test-internal"])
        self.assertTrue(dataset["release_eligible"])
        self.assertEqual(core.schema_errors(dataset, "calibration-dataset.schema.json"), [])
        self.assertEqual(dataset["source_records"][0]["benchmark_record_id"], "bm-test-independent")
        self.assertEqual(len(dataset["source_records"][0]["content_sha256"]), 64)
        self.assertTrue(any("synthetic fixture" in reason for reason in dataset["exclusion_reasons"]))

    def test_calibration_dataset_empty_and_versioning(self):
        synthetic = load_fixture()
        empty = core.build_calibration_dataset([synthetic])
        self.assertEqual(empty["included_benchmark_ids"], [])
        self.assertFalse(empty["release_eligible"])
        self.assertTrue(any("empty" in item for item in empty["limitations"]))
        self.assertEqual(core.schema_errors(empty, "calibration-dataset.schema.json"), [])

        record_a = make_independent(load_fixture())
        record_a["benchmark_record_id"] = "bm-a"
        record_b = copy.deepcopy(record_a)
        dataset_a = core.build_calibration_dataset([record_a])
        dataset_b = core.build_calibration_dataset([record_b])
        self.assertEqual(dataset_a["dataset_version"], dataset_b["dataset_version"])
        record_b["candidate_attempts"][0]["measurements"]["time_0_100_kmh"] = 5.25
        dataset_c = core.build_calibration_dataset([record_b])
        self.assertNotEqual(dataset_a["dataset_version"], dataset_c["dataset_version"])


def make_telemetry_session(complete=True, launch_available=True):
    return {
        "record_type": "telemetry_session",
        "schema_version": 1,
        "source": {
            "packet_count": 2,
            "valid_packet_count": 2,
            "invalid_packet_count": 0,
            "layouts": ["dash_fm2023"],
            "layout_statuses": ["official_field_order_size_community"],
            "invalid_packet_errors": [],
        },
        "completeness": {
            "complete": complete,
            "flags": [] if complete else ["timestamp_gap_exceeds_threshold"],
            "duration_s": 1.0,
            "max_gap_ms": 100.0,
            "max_gap_threshold_ms": 500.0,
            "race_on_samples": 2,
            "race_off_samples": 0,
            "timestamp_wrap_events": 0,
            "non_monotonic_timestamps": 0,
            "duplicate_timestamps": 0,
        },
        "signals": {"available": {}, "unavailable": []},
        "derived_metrics": {
            "launch_0_100_kmh_s": {
                "available": launch_available,
                "value": 5.3 if launch_available else None,
                "unit": "s",
                "source": "telemetry Speed + TimestampMS",
                "unit_status": "community_unverified",
                "note": "synthetic fixture summary",
            }
        },
        "notes": ["synthetic fixture summary for link validation tests"],
    }


class BenchmarkTelemetryLinkTests(unittest.TestCase):
    def _run(self, argv):
        stdout = io.StringIO()
        stderr = io.StringIO()
        with contextlib.redirect_stdout(stdout), contextlib.redirect_stderr(stderr):
            code = benchmark.main(argv)
        return code, stdout.getvalue(), stderr.getvalue()

    def test_telemetry_link_requires_complete_session_and_available_metric(self):
        record = load_fixture()
        record["environment"]["measurement_source"] = "Data Out telemetry"
        link = core.validate_telemetry_link(record, make_telemetry_session())
        self.assertTrue(link["valid"])
        self.assertTrue(link["uses_telemetry"])
        self.assertEqual(link["derived_metric_checked"], "launch_0_100_kmh_s")
        self.assertTrue(any("community-documented" in warning for warning in link["warnings"]))

        link = core.validate_telemetry_link(record, make_telemetry_session(complete=False))
        self.assertFalse(link["valid"])
        self.assertTrue(any("incomplete" in error for error in link["errors"]))

        link = core.validate_telemetry_link(record, make_telemetry_session(launch_available=False))
        self.assertFalse(link["valid"])
        self.assertTrue(any("unavailable" in error for error in link["errors"]))

    def test_manual_or_synthetic_source_link_is_informational(self):
        record = load_fixture()
        link = core.validate_telemetry_link(record, make_telemetry_session())
        self.assertTrue(link["valid"])
        self.assertFalse(link["uses_telemetry"])
        self.assertTrue(any("informational" in warning for warning in link["warnings"]))

    def test_invalid_telemetry_summary_is_rejected(self):
        record = load_fixture()
        session = make_telemetry_session()
        del session["signals"]
        link = core.validate_telemetry_link(record, session)
        self.assertFalse(link["valid"])
        self.assertTrue(link["errors"])

    def test_link_check_cli(self):
        with tempfile.TemporaryDirectory() as tmp:
            record = load_fixture()
            record["environment"]["measurement_source"] = "Data Out telemetry"
            record_path = pathlib.Path(tmp) / "record.json"
            session_path = pathlib.Path(tmp) / "session.json"
            record_path.write_text(json.dumps(record))
            session_path.write_text(json.dumps(make_telemetry_session()))
            code, stdout, _ = self._run(["link-check", "--record", str(record_path),
                                         "--telemetry", str(session_path)])
            self.assertEqual(code, 0)
            self.assertTrue(json.loads(stdout)["valid"])

            session_path.write_text(json.dumps(make_telemetry_session(complete=False)))
            code, stdout, _ = self._run(["link-check", "--record", str(record_path),
                                         "--telemetry", str(session_path)])
            self.assertEqual(code, 1)
            self.assertFalse(json.loads(stdout)["valid"])


class BenchmarkRegressionTests(unittest.TestCase):
    def test_tune_snapshot_regression_detection(self):
        previous = {
            "algorithm_version": "heuristics-v2",
            "parameters": [
                {"parameter_id": "p", "value": 10.0, "unit": "u",
                 "support": "full", "confidence": "high"}
            ],
            "missing_inputs": [],
            "violations": [],
        }
        current = copy.deepcopy(previous)
        self.assertFalse(core.compare_tune_snapshots(previous, current)["regression_detected"])

        current["parameters"][0].update({"value": 12.0, "support": "estimated", "confidence": "low"})
        current["missing_inputs"] = ["gear_ratios"]
        current["violations"] = [{"parameter_id": "p", "reason": "out of range"}]
        current["algorithm_version"] = "heuristics-v3"
        report = core.compare_tune_snapshots(previous, current)
        self.assertTrue(report["regression_detected"])
        self.assertEqual(len(report["parameter_changes"]), 1)
        self.assertAlmostEqual(report["parameter_changes"][0]["delta"], 2.0)
        self.assertEqual(report["support_changes"], ["p"])
        self.assertEqual(report["confidence_changes"], ["p"])
        self.assertEqual(len(report["new_violations"]), 1)
        self.assertIn("added_missing:gear_ratios", report["missing_input_changes"])
        self.assertTrue(any("algorithm version changed" in note for note in report["notes"]))

    def test_support_improvement_is_not_a_regression(self):
        previous = {"parameters": [{"parameter_id": "p", "value": 1.0, "unit": "u",
                                    "support": "estimated", "confidence": "low"}]}
        current = {"parameters": [{"parameter_id": "p", "value": 1.0, "unit": "u",
                                   "support": "partial", "confidence": "medium"}]}
        self.assertFalse(core.compare_tune_snapshots(previous, current)["regression_detected"])

    def test_engine_integer_enum_regression(self):
        previous = {"parameters": [{"parameter_id": "p", "value": 1.0, "unit": "u", "support": 0, "confidence": 2}]}
        current = {"parameters": [{"parameter_id": "p", "value": 1.0, "unit": "u", "support": 2, "confidence": 1}]}
        report = core.compare_tune_snapshots(previous, current)
        self.assertEqual(report["support_changes"], ["p"])
        self.assertEqual(report["confidence_changes"], ["p"])

    def test_stored_analysis_check_is_not_a_fresh_run(self):
        record = load_fixture()
        report = core.check_stored_analysis(record)
        self.assertFalse(report["stored_analysis_present"])
        self.assertFalse(report["regression_detected"])
        self.assertTrue(any("not a fresh in-game run" in note for note in report["notes"]))

        record["analysis"] = {
            "decision": "regression",
            "confidence": "low",
            "delta": 0.5,
            "comparable": True,
        }
        report = core.check_stored_analysis(record)
        self.assertTrue(report["regression_detected"])
        self.assertTrue(any("decision:" in change for change in report["changes"]))


class BenchmarkCliTests(unittest.TestCase):
    def _run(self, argv):
        stdout = io.StringIO()
        stderr = io.StringIO()
        with contextlib.redirect_stdout(stdout), contextlib.redirect_stderr(stderr):
            code = benchmark.main(argv)
        return code, stdout.getvalue(), stderr.getvalue()

    def test_validate_cli(self):
        code, stdout, _ = self._run(["validate", str(PROTOCOLS_DIR), str(FIXTURE)])
        self.assertEqual(code, 0)
        report = json.loads(stdout)
        self.assertEqual(report["protocols_checked"], 7)
        self.assertEqual(report["records_checked"], 1)
        self.assertEqual(report["errors"], 0)

    def test_analyze_and_report_cli(self):
        with tempfile.TemporaryDirectory() as tmp:
            out_json = pathlib.Path(tmp) / "report.json"
            code, _, _ = self._run(["analyze", str(FIXTURE), "--out", str(out_json)])
            self.assertEqual(code, 0)
            report = json.loads(out_json.read_text())
            self.assertEqual(report["record_type"], "benchmark_report")
            self.assertEqual(report["analysis"]["decision"], "improvement")

            out_md = pathlib.Path(tmp) / "report.md"
            code, _, _ = self._run(["report", str(FIXTURE), "--out", str(out_md)])
            self.assertEqual(code, 0)
            markdown = out_md.read_text()
            self.assertIn("SYNTHETIC FIXTURE - NOT REAL-GAME EVIDENCE", markdown)
            self.assertIn("Decision: `improvement`", markdown)

    def test_calibrate_cli_strict_empty(self):
        with tempfile.TemporaryDirectory() as tmp:
            out = pathlib.Path(tmp) / "cal.json"
            code, _, _ = self._run(["calibrate", str(FIXTURE), "--out", str(out)])
            self.assertEqual(code, 0)
            dataset = json.loads(out.read_text())
            self.assertEqual(dataset["included_benchmark_ids"], [])
            self.assertFalse(dataset["release_eligible"])
            code, _, _ = self._run(["calibrate", str(FIXTURE), "--out", str(out), "--strict"])
            self.assertEqual(code, 1)

    def test_regress_cli(self):
        with tempfile.TemporaryDirectory() as tmp:
            previous = {
                "algorithm_version": "heuristics-v2",
                "parameters": [{"parameter_id": "p", "value": 10.0, "unit": "u",
                                "support": "full", "confidence": "high"}],
                "missing_inputs": [], "violations": [],
            }
            current = copy.deepcopy(previous)
            path_prev = pathlib.Path(tmp) / "prev.json"
            path_curr = pathlib.Path(tmp) / "curr.json"
            path_prev.write_text(json.dumps(previous))
            path_curr.write_text(json.dumps(current))
            code, stdout, _ = self._run(["regress", "--previous", str(path_prev),
                                         "--current", str(path_curr)])
            self.assertEqual(code, 0)
            self.assertFalse(json.loads(stdout)["regression_detected"])

            current["parameters"][0]["value"] = 12.0
            path_curr.write_text(json.dumps(current))
            code, stdout, _ = self._run(["regress", "--previous", str(path_prev),
                                         "--current", str(path_curr)])
            self.assertEqual(code, 1)
            self.assertTrue(json.loads(stdout)["regression_detected"])

            record = load_fixture()
            record["analysis"] = {"decision": "regression", "confidence": "low",
                                  "delta": 1.0, "comparable": True}
            path_record = pathlib.Path(tmp) / "record.json"
            path_record.write_text(json.dumps(record))
            code, stdout, _ = self._run(["regress", "--record", str(path_record)])
            self.assertEqual(code, 1)
            self.assertTrue(json.loads(stdout)["regression_detected"])


if __name__ == "__main__":
    unittest.main()
