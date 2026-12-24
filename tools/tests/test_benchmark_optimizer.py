import copy
import json
import pathlib
import sys
import unittest

ROOT = pathlib.Path(__file__).resolve().parents[2]
sys.path.insert(0, str(ROOT / "tools"))
import benchmark_core as core  # noqa: E402
import benchmark_optimizer as optimizer  # noqa: E402

FIXTURE = ROOT / "data" / "benchmarks" / "synthetic" / "benchmark_synthetic_accel.json"


def load_fixture():
    return copy.deepcopy(json.loads(FIXTURE.read_text()))


def make_range(control_id="tire_pressure_psi", unit="psi", minimum=28.0, maximum=36.0,
               step=0.5, status="verified_in_game", second_check=None):
    if second_check is None and status == "verified_in_game":
        second_check = {"reviewer": "unit test fixture", "date": "2026-12-24"}
    return {
        "record_type": "range",
        "schema_version": 1,
        "revision": 1,
        "game_id": "SYNTH_FM2023",
        "control_id": control_id,
        "unit": unit,
        "min": minimum,
        "max": maximum,
        "step": step,
        "range_known": True,
        "provenance": [
            {
                "source_id": "SRC-UNIT-TEST-1",
                "source_type": "in_game_observation",
                "source_date": "2026-12-24",
                "game_id": "SYNTH_FM2023",
                "game_version": "synthetic-build-1",
                "verification_status": status,
                "confidence": "high" if status == "verified_in_game" else "low",
                "recorded_by": "unit test fixture",
                "second_check": second_check,
                "revision": 1,
                "notes": "Synthetic range fixture for software tests only.",
            }
        ],
        "notes": "Synthetic range fixture; not game data.",
    }


def fixture_baseline_tune():
    return load_fixture()["tunes"]["baseline"]


class CandidateGenerationTests(unittest.TestCase):
    def test_range_fixture_is_schema_valid(self):
        for status in ("verified_in_game", "estimate"):
            doc = make_range(status=status)
            self.assertEqual(core.schema_errors(doc, "range.schema.json"), [])
            self.assertEqual(optimizer.range_is_verified(doc), status == "verified_in_game")

    def test_generates_candidates_only_with_verified_ranges(self):
        ranges = [
            make_range("tire_pressure_psi", "psi", 28.0, 36.0, 0.5),
            make_range("arb_front", "abstract unit", 1.0, 65.0, 1.0),
        ]
        generation = optimizer.generate_candidates(
            fixture_baseline_tune(), ranges, "time_0_100_kmh", step_offsets=[-1, 1],
        )
        self.assertEqual(generation["missing_verified_ranges"], [])
        self.assertEqual(len(generation["candidates"]), 5)
        ids = [c["candidate_id"] for c in generation["candidates"]]
        self.assertEqual(len(ids), len(set(ids)))
        self.assertEqual(generation["candidates"][0]["kind"], "baseline")
        tire_values = sorted(
            c["parameters"]["tire_pressure_psi"]["value"]
            for c in generation["candidates"] if c["kind"] == "single_parameter_change"
        )
        self.assertEqual(tire_values.count(31.5), 1)
        self.assertEqual(tire_values.count(32.5), 1)
        for candidate in generation["candidates"][1:]:
            self.assertEqual(candidate["constraint_basis"], "verified_range")
            self.assertTrue(candidate["constraints_satisfied"])
            for pid, value in candidate["parameter_changes"].items():
                if pid == "tire_pressure_psi":
                    self.assertGreaterEqual(value["after"], 28.0)
                    self.assertLessEqual(value["after"], 36.0)
                if pid == "arb_front":
                    self.assertGreaterEqual(value["after"], 1.0)
                    self.assertLessEqual(value["after"], 65.0)
        self.assertIsNone(generation["model_predicted_scores"])
        self.assertTrue(generation["requires_empirical_evaluation"])

    def test_candidates_stay_inside_bounds(self):
        baseline = fixture_baseline_tune()
        for param in baseline["parameters"]:
            if param["parameter_id"] == "tire_pressure_psi":
                param["value"] = 28.0
        ranges = [make_range("tire_pressure_psi", "psi", 28.0, 36.0, 0.5)]
        generation = optimizer.generate_candidates(
            baseline, ranges, "time_0_100_kmh", selected_parameters=["tire_pressure_psi"],
            step_offsets=[-2, -1, 0, 1, 2],
        )
        values = [c["parameters"]["tire_pressure_psi"]["value"]
                  for c in generation["candidates"] if c["kind"] == "single_parameter_change"]
        self.assertEqual(sorted(values), [28.5, 29.0])

    def test_unverified_range_blocks_or_flags_candidates(self):
        ranges = [make_range("tire_pressure_psi", "psi", 28.0, 36.0, 0.5, status="estimate", second_check=None)]
        strict = optimizer.generate_candidates(
            fixture_baseline_tune(), ranges, "time_0_100_kmh",
            selected_parameters=["tire_pressure_psi"], require_verified_range=True,
        )
        self.assertEqual(len(strict["candidates"]), 1)
        self.assertEqual(strict["missing_verified_ranges"], ["tire_pressure_psi"])
        self.assertTrue(any("not verified" in item for item in strict["diagnostics"]))

        allowed = optimizer.generate_candidates(
            fixture_baseline_tune(), ranges, "time_0_100_kmh",
            selected_parameters=["tire_pressure_psi"], require_verified_range=False,
        )
        self.assertGreater(len(allowed["candidates"]), 1)
        self.assertTrue(all(c["constraint_basis"] in ("baseline", "tentative_unverified_range")
                            for c in allowed["candidates"]))

    def test_missing_range_and_unit_mismatch_are_diagnosed(self):
        generation = optimizer.generate_candidates(
            fixture_baseline_tune(), [], "time_0_100_kmh", selected_parameters=["tire_pressure_psi"],
        )
        self.assertEqual(len(generation["candidates"]), 1)
        self.assertTrue(any("no range record" in item for item in generation["diagnostics"]))

        ranges = [make_range("tire_pressure_psi", "kPa", 28.0, 36.0, 0.5)]
        generation = optimizer.generate_candidates(
            fixture_baseline_tune(), ranges, "time_0_100_kmh", selected_parameters=["tire_pressure_psi"],
        )
        self.assertTrue(any("unit" in item for item in generation["diagnostics"]))

    def test_max_candidates_is_respected(self):
        ranges = [make_range("tire_pressure_psi", "psi", 20.0, 45.0, 0.5)]
        generation = optimizer.generate_candidates(
            fixture_baseline_tune(), ranges, "time_0_100_kmh",
            selected_parameters=["tire_pressure_psi"], step_offsets=list(range(-10, 11)),
            max_candidates=4,
        )
        self.assertEqual(len(generation["candidates"]), 4)
        self.assertTrue(any("max_candidates" in item for item in generation["diagnostics"]))


class CandidateRankingTests(unittest.TestCase):
    def _candidate_and_record(self):
        ranges = [make_range("tire_pressure_psi", "psi", 28.0, 36.0, 0.5)]
        generation = optimizer.generate_candidates(
            fixture_baseline_tune(), ranges, "time_0_100_kmh",
            selected_parameters=["tire_pressure_psi"], step_offsets=[-1, 1],
        )
        target = next(
            c for c in generation["candidates"]
            if c["kind"] == "single_parameter_change"
            and c["parameters"]["tire_pressure_psi"]["value"] == 31.5
        )
        record = load_fixture()
        record["tunes"]["candidate"]["parameters"] = [
            {
                "parameter_id": pid,
                "value": param["value"],
                "unit": param["unit"],
                "support": param.get("support"),
                "confidence": param.get("confidence"),
            }
            for pid, param in sorted(target["parameters"].items())
        ]
        return generation, target, record

    def test_ranking_uses_only_matching_empirical_records(self):
        generation, target, record = self._candidate_and_record()
        self.assertGreater(len(generation["candidates"]), 1)
        ranking = optimizer.rank_candidates(generation["candidates"], [record], "time_0_100_kmh")
        self.assertEqual(len(ranking["ranked_improvements"]), 1)
        ranked = ranking["ranked_improvements"][0]
        self.assertEqual(ranked["candidate_id"], target["candidate_id"])
        self.assertEqual(ranked["empirical_outcomes"][0]["decision"], "improvement")
        self.assertEqual(ranked["evidence_level"], "mathematically_feasible")
        self.assertFalse(ranking["model_predicted_available"])
        self.assertEqual(ranking["ranking_basis"], "empirical_benchmark_records_only")
        for entry in ranking["unevaluated"]:
            self.assertIsNone(entry["ranking_metric"])
            self.assertEqual(entry["status"], "awaiting_empirical_evaluation")

    def test_independent_record_raises_candidate_evidence(self):
        generation, target, record = self._candidate_and_record()
        record["record_class"] = "independently_verified"
        record["verification_status"] = "independently_verified"
        record["provenance"]["source_type"] = "independent_verification"
        record["provenance"]["second_check"] = "unit test fixture second check"
        ranking = optimizer.rank_candidates(generation["candidates"], [record], "time_0_100_kmh")
        self.assertEqual(ranking["ranked_improvements"][0]["evidence_level"], "release_eligible")

    def test_regression_rejects_candidate(self):
        generation, target, record = self._candidate_and_record()
        regression = copy.deepcopy(record)
        regression["benchmark_record_id"] = "bm-regression"
        regression["candidate_attempts"] = [
            {"attempt_id": f"r{i}", "run_number": i + 1, "valid": True, "exclusion_reason": None,
             "measurements": {"time_0_100_kmh": value}, "notes": ""}
            for i, value in enumerate([5.55, 5.56, 5.57])
        ]
        ranking = optimizer.rank_candidates(
            [target], [record, regression], "time_0_100_kmh",
        )
        self.assertEqual(ranking["ranked_improvements"], [])
        rejected = ranking["rejected"][0]
        self.assertEqual(rejected["candidate_id"], target["candidate_id"])
        self.assertTrue(any("regression" in reason for reason in rejected["rejection_reasons"]))

    def test_unverified_range_candidate_is_rejected_when_evidence_exists(self):
        ranges = [make_range("tire_pressure_psi", "psi", 28.0, 36.0, 0.5, status="estimate", second_check=None)]
        generation = optimizer.generate_candidates(
            fixture_baseline_tune(), ranges, "time_0_100_kmh",
            selected_parameters=["tire_pressure_psi"], step_offsets=[-1],
            require_verified_range=False,
        )
        target = generation["candidates"][1]
        record = load_fixture()
        record["tunes"]["candidate"]["parameters"] = [
            {"parameter_id": pid, "value": param["value"], "unit": param["unit"],
             "support": param.get("support"), "confidence": param.get("confidence")}
            for pid, param in sorted(target["parameters"].items())
        ]
        ranking = optimizer.rank_candidates([target], [record], "time_0_100_kmh")
        self.assertEqual(ranking["ranked_improvements"], [])
        self.assertTrue(any("range is not verified" in reason
                            for reason in ranking["rejected"][0]["rejection_reasons"]))

    def test_optimize_combines_generation_and_ranking_diagnostics(self):
        ranges = [make_range("tire_pressure_psi", "psi", 28.0, 36.0, 0.5)]
        report = optimizer.optimize(
            fixture_baseline_tune(), ranges, [], "time_0_100_kmh",
            selected_parameters=["tire_pressure_psi"],
        )
        self.assertEqual(report["record_type"], "optimization_report")
        self.assertEqual(report["strategy"]["strategy_version"], "optimizer-v1")
        self.assertIn("generation", report)
        self.assertTrue(report["unevaluated"])
        self.assertIn("No candidate receives a fabricated performance score", report["limitations"][1])


if __name__ == "__main__":
    unittest.main()
