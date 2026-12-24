#include "vectrune/benchmark.hpp"

#include <cmath>
#include <iostream>
#include <string>
#include <vector>

using namespace vectrune;

namespace {

int g_failures = 0;

#define CHECK(cond)                                                                 \
    do {                                                                            \
        if (!(cond)) {                                                              \
            std::cerr << "FAIL: " << #cond << " at " << __FILE__ << ":" << __LINE__ \
                      << "\n";                                                      \
            ++g_failures;                                                           \
        }                                                                           \
    } while (0)

Attempt make_attempt(const std::string& id, int run, double value) {
    Attempt attempt;
    attempt.attempt_id = id;
    attempt.run_number = run;
    attempt.valid = true;
    attempt.measurements.push_back({"time_0_100_kmh", value});
    return attempt;
}

BenchmarkRecord make_record() {
    BenchmarkRecord record;
    record.benchmark_record_id = "bm-test-synthetic";
    record.protocol_id = "accel-0-100-kmh";
    record.discipline = BenchmarkDiscipline::acceleration;
    record.record_class = RecordClass::synthetic_fixture;
    record.verification = Verification::estimate;
    record.source_id = "test-source";
    record.source_date = "2026-12-24";
    record.recorded_by = "test";
    record.primary_metric = {"time_0_100_kmh", "s", MetricDirection::lower_is_better, 0.05};

    record.baseline_configuration = {"test-vehicle", "SYNTH", {}, "cfg-synth-1"};
    record.candidate_configuration = {"test-vehicle", "SYNTH", {}, "cfg-synth-1"};
    record.baseline_tune = {"tune-base", "tune-hash-base", "heuristics-v2", "data-v1", {{"tire_pressure_psi", 32.0, "psi"}}};
    record.candidate_tune = {"tune-cand", "tune-hash-cand", "heuristics-v2", "data-v1", {{"tire_pressure_psi", 31.0, "psi"}}};

    record.environment.game_version = "synthetic-build";
    record.environment.track_or_location = "synthetic-track";
    record.environment.route_or_corner = "synthetic-straight";
    record.environment.weather = "synthetic-dry";
    record.environment.surface = "synthetic-asphalt";
    record.environment.driving_assists = "none";
    record.environment.controller_configuration = "synthetic-wheel";
    record.environment.driver_id = "synthetic-driver";
    record.environment.measurement_source = "synthetic-fixture";
    record.environment.test_procedure_version = "1";

    record.baseline_attempts = {
        make_attempt("b1", 1, 5.42),
        make_attempt("b2", 2, 5.43),
        make_attempt("b3", 3, 5.45),
    };
    record.candidate_attempts = {
        make_attempt("c1", 1, 5.21),
        make_attempt("c2", 2, 5.22),
        make_attempt("c3", 3, 5.23),
    };
    record.limitations = {"Synthetic fixture for software tests; not real-game evidence."};
    return record;
}

void test_enum_roundtrips() {
    CHECK(benchmark_discipline_from_string(
              benchmark_discipline_to_string(BenchmarkDiscipline::off_road)) == BenchmarkDiscipline::off_road);
    CHECK(metric_direction_from_string("higher_is_better") == MetricDirection::higher_is_better);
    CHECK(record_class_from_string("independently_verified") == RecordClass::independently_verified);
    CHECK(benchmark_discipline_from_string("unknown") == BenchmarkDiscipline::unknown);
}

void test_stable_hash_and_fingerprint() {
    CHECK(stable_hash_hex("") == "cbf29ce484222325");
    CHECK(stable_hash_hex("abc") == "e71fa2190541574b");
    std::vector<TuneValue> a = {{"b", 2.0, "psi"}, {"a", 1.0, "deg"}};
    std::vector<TuneValue> b = {{"a", 1.0, "deg"}, {"b", 2.0, "psi"}};
    CHECK(tune_parameters_fingerprint(a) == tune_parameters_fingerprint(b));
    b[1].value = 3.0;
    CHECK(tune_parameters_fingerprint(a) != tune_parameters_fingerprint(b));
}

void test_statistics() {
    StatisticalPolicy policy;
    std::vector<Attempt> attempts = {
        make_attempt("a1", 1, 10.0),
        make_attempt("a2", 2, 10.0),
        make_attempt("a3", 3, 10.0),
    };
    SampleStatistics stats = analyze_attempts(attempts, "time_0_100_kmh", policy);
    CHECK(stats.valid == 3);
    CHECK(stats.used == 3);
    CHECK(std::fabs(stats.mean - 10.0) < 1e-12);
    CHECK(std::fabs(stats.median - 10.0) < 1e-12);
    CHECK(stats.stddev == 0.0);
    CHECK(stats.cv_valid);

    attempts = {
        make_attempt("b1", 1, 2.0),
        make_attempt("b2", 2, 4.0),
        make_attempt("b3", 3, 4.0),
        make_attempt("b4", 4, 4.0),
        make_attempt("b5", 5, 5.0),
        make_attempt("b6", 6, 5.0),
        make_attempt("b7", 7, 7.0),
        make_attempt("b8", 8, 9.0),
    };
    stats = analyze_attempts(attempts, "time_0_100_kmh", policy);
    CHECK(std::fabs(stats.mean - 5.0) < 1e-12);
    CHECK(std::fabs(stats.median - 4.5) < 1e-12);
    CHECK(std::fabs(stats.stddev - std::sqrt(32.0 / 7.0)) < 1e-9);
    CHECK(stats.minimum == 2.0);
    CHECK(stats.maximum == 9.0);
    CHECK(stats.range == 7.0);

    attempts = {
        make_attempt("c1", 1, 1.0),
        make_attempt("c2", 2, 2.0),
        make_attempt("c3", 3, 3.0),
        make_attempt("c4", 4, 4.0),
        make_attempt("c5", 5, 100.0),
    };
    stats = analyze_attempts(attempts, "time_0_100_kmh", policy);
    CHECK(stats.outlier_indices.size() == 1);
    CHECK(stats.outlier_indices[0] == 4);
    policy.exclude_outliers = true;
    stats = analyze_attempts(attempts, "time_0_100_kmh", policy);
    CHECK(stats.used == 4);
    CHECK(stats.maximum == 4.0);
}

void test_validation() {
    BenchmarkRecord record = make_record();
    std::vector<std::string> errors;
    CHECK(validate_benchmark_record(record, &errors));
    CHECK(errors.empty());

    BenchmarkRecord bad = make_record();
    bad.record_class = RecordClass::independently_verified;
    bad.verification = Verification::verified_in_game;
    CHECK(!validate_benchmark_record(bad, &errors));
    CHECK(!errors.empty());

    bad = make_record();
    bad.verification = Verification::verified_in_game;
    CHECK(!validate_benchmark_record(bad, &errors));

    bad = make_record();
    bad.baseline_attempts[0].valid = false;
    bad.baseline_attempts[0].exclusion_reason.clear();
    CHECK(!validate_benchmark_record(bad, &errors));

    bad = make_record();
    bad.candidate_attempts.clear();
    CHECK(!validate_benchmark_record(bad, &errors));

    bad = make_record();
    bad.baseline_attempts[0].measurements[0].value = std::nan("");
    CHECK(!validate_benchmark_record(bad, &errors));

    bad = make_record();
    bad.primary_metric.minimum_practical_difference = -0.1;
    CHECK(!validate_benchmark_record(bad, &errors));
}

void test_comparison_and_repeatability() {
    StatisticalPolicy policy;
    BenchmarkRecord record = make_record();
    BenchmarkComparison comparison = compare_benchmark_record(record, policy);
    CHECK(comparison.comparable);
    CHECK(comparison.decision == BenchmarkDecision::improvement);
    CHECK(comparison.practical_significance);
    CHECK(comparison.difference_ci.valid);
    CHECK(comparison.difference_ci.lower < 0.0);
    CHECK(comparison.difference_ci.upper < 0.0);
    CHECK(comparison.confidence == Confidence::low);
    CHECK(comparison.evidence == EvidenceLevel::mathematically_feasible);
    CHECK(!is_release_eligible(record, comparison));

    BenchmarkRecord internal = make_record();
    internal.record_class = RecordClass::internal_observation;
    internal.verification = Verification::observed_unchecked;
    comparison = compare_benchmark_record(internal, policy);
    CHECK(comparison.decision == BenchmarkDecision::improvement);
    CHECK(comparison.confidence == Confidence::medium);
    CHECK(comparison.evidence == EvidenceLevel::empirically_evaluated);

    BenchmarkRecord independent = make_record();
    independent.record_class = RecordClass::independently_verified;
    independent.verification = Verification::verified_in_game;
    independent.second_check = "second observer, synthetic test fixture";
    comparison = compare_benchmark_record(independent, policy);
    CHECK(comparison.decision == BenchmarkDecision::improvement);
    CHECK(comparison.confidence == Confidence::high);
    CHECK(is_release_eligible(independent, comparison));

    BenchmarkRecord threshold = make_record();
    threshold.primary_metric.minimum_practical_difference = 1.0;
    comparison = compare_benchmark_record(threshold, policy);
    CHECK(comparison.decision == BenchmarkDecision::no_practical_difference);
    CHECK(!comparison.practical_significance);

    BenchmarkRecord no_threshold = make_record();
    no_threshold.primary_metric.minimum_practical_difference.reset();
    comparison = compare_benchmark_record(no_threshold, policy);
    CHECK(comparison.decision == BenchmarkDecision::inconclusive);

    BenchmarkRecord insufficient = make_record();
    insufficient.baseline_attempts.resize(1);
    comparison = compare_benchmark_record(insufficient, policy);
    CHECK(comparison.decision == BenchmarkDecision::insufficient_data);

    BenchmarkRecord noisy = make_record();
    noisy.baseline_attempts = {
        make_attempt("n1", 1, 4.5),
        make_attempt("n2", 2, 5.5),
        make_attempt("n3", 3, 6.5),
    };
    comparison = compare_benchmark_record(noisy, policy);
    CHECK(comparison.baseline_repeatability == RepeatabilityClass::high_variability);
    CHECK(comparison.decision == BenchmarkDecision::inconclusive);

    BenchmarkRecord mismatch = make_record();
    mismatch.candidate_configuration.installed_upgrades = {"upgrade-a"};
    comparison = compare_benchmark_record(mismatch, policy);
    CHECK(!comparison.comparable);
    CHECK(comparison.decision == BenchmarkDecision::not_comparable);
    CHECK(!comparison.configuration_mismatches.empty());
}

void test_calibration_dataset() {
    StatisticalPolicy policy;
    std::vector<BenchmarkRecord> records;
    BenchmarkRecord synthetic = make_record();
    records.push_back(synthetic);

    BenchmarkRecord internal = make_record();
    internal.benchmark_record_id = "bm-test-internal";
    internal.record_class = RecordClass::internal_observation;
    internal.verification = Verification::observed_unchecked;
    records.push_back(internal);

    BenchmarkRecord independent = make_record();
    independent.benchmark_record_id = "bm-test-independent";
    independent.record_class = RecordClass::independently_verified;
    independent.verification = Verification::verified_in_game;
    independent.second_check = "second observer, in-memory unit test fixture only";
    records.push_back(independent);

    CalibrationDataset dataset = build_calibration_dataset(records, policy);
    CHECK(dataset.included_benchmark_ids.size() == 1);
    CHECK(dataset.included_benchmark_ids[0] == "bm-test-independent");
    CHECK(dataset.excluded_benchmark_ids.size() == 2);
    CHECK(dataset.release_eligible);
    CHECK(!dataset.dataset_version.empty());
    CHECK(!dataset.exclusion_reasons.empty());

    CalibrationDataset empty = build_calibration_dataset({synthetic}, policy);
    CHECK(empty.included_benchmark_ids.empty());
    CHECK(!empty.release_eligible);
    CHECK(!empty.dataset_version.empty());
}

void test_record_id_and_serialization() {
    BenchmarkRecord record = make_record();
    const std::string id1 = make_benchmark_record_id(record);
    const std::string id2 = make_benchmark_record_id(record);
    CHECK(id1 == id2);
    CHECK(id1.rfind("bm-", 0) == 0);
    record.candidate_attempts[0].measurements[0].value = 5.0;
    CHECK(make_benchmark_record_id(record) != id1);

    BenchmarkRecord report_record = make_record();
    StatisticalPolicy policy;
    BenchmarkComparison comparison = compare_benchmark_record(report_record, policy);
    const std::string report = serialize_benchmark_report(report_record, comparison);
    CHECK(report.find("\"record_type\": \"benchmark_report\"") != std::string::npos);
    CHECK(report.find("\"decision\": \"improvement\"") != std::string::npos);
    CHECK(report.find("\"attempt_id\": \"b1\"") != std::string::npos);
    CHECK(report.find("NaN") == std::string::npos);
    CHECK(report.find("inf") == std::string::npos);

    CalibrationDataset dataset;
    dataset.dataset_version = "cal-test";
    dataset.included_benchmark_ids = {"bm-test"};
    const std::string dataset_json = serialize_calibration_dataset(dataset);
    CHECK(dataset_json.find("\"dataset_version\": \"cal-test\"") != std::string::npos);
}

void test_tune_regression() {
    TuneResult previous;
    previous.vehicle_id = "v";
    previous.game_id = "g";
    previous.algorithm_version = "heuristics-v2";
    TuneParameter p;
    p.parameter_id = "tire_pressure_psi";
    p.value = 32.0;
    p.unit = "psi";
    p.support = Support::partial;
    p.confidence = Confidence::medium;
    previous.parameters.push_back(p);

    TuneResult current = previous;
    CHECK(!compare_tune_results(previous, current).regression_detected);

    current.parameters[0].value = 31.0;
    current.parameters[0].support = Support::unsupported;
    current.parameters[0].confidence = Confidence::low;
    current.missing_inputs.push_back("gear_ratios");
    current.violations.push_back({"tire_pressure_psi", "out of band", 31.0, 10.0, 60.0});
    current.algorithm_version = "heuristics-v3";
    TuneRegressionReport report = compare_tune_results(previous, current);
    CHECK(report.regression_detected);
    CHECK(report.parameter_changes.size() == 1);
    CHECK(report.parameter_changes[0].delta == -1.0);
    CHECK(report.support_changes.size() == 1);
    CHECK(report.confidence_changes.size() == 1);
    CHECK(report.new_violations.size() == 1);
    CHECK(!report.missing_input_changes.empty());
    CHECK(!report.notes.empty());
    const std::string json = serialize_tune_regression_report(report);
    CHECK(json.find("\"regression_detected\": true") != std::string::npos);
}

void test_calibration_profile() {
    TuneResult base;
    base.vehicle_id = "veh-1";
    base.game_id = "FM2023";
    base.algorithm_version = "heuristics-v2";
    base.calculation_version = 2;
    TuneParameter p;
    p.parameter_id = "tire_pressure_psi";
    p.value = 32.0;
    p.unit = "psi";
    p.support = Support::estimated;
    p.confidence = Confidence::low;
    base.parameters.push_back(p);

    Vehicle vehicle;
    vehicle.vehicle_id = "veh-1";
    vehicle.game_id = "FM2023";

    CalibrationProfile profile;
    profile.profile_id = "test-profile";
    profile.algorithm_id = "heuristics.tire_pressure";
    profile.base_algorithm_version = "heuristics-v2";
    profile.calibrated_algorithm_version = "heuristics-v2-cal1";
    profile.calibration_dataset_version = "cal-test";
    profile.evidence_class = RecordClass::independently_verified;
    profile.verification = Verification::verified_in_game;
    profile.second_check = "in-memory unit test fixture";
    profile.applies_to_vehicle_ids = {"veh-1"};
    profile.applies_to_game_ids = {"FM2023"};
    profile.applies_to_upgrade_sets = {{}};
    CalibrationAdjustment adjustment;
    adjustment.parameter_id = "tire_pressure_psi";
    adjustment.delta = -1.0;
    adjustment.unit = "psi";
    adjustment.evidence_benchmark_ids = {"bm-test"};
    profile.adjustments.push_back(adjustment);

    CalibrationApplyResult applied = apply_calibration_profile(base, vehicle, {}, profile);
    CHECK(applied.applied);
    CHECK(applied.errors.empty());
    CHECK(std::fabs(base.parameters[0].value - 32.0) < 1e-12);
    CHECK(std::fabs(applied.tune.parameters[0].value - 31.0) < 1e-12);
    CHECK(applied.tune.algorithm_version == "heuristics-v2-cal1");
    CHECK(applied.tune.calculation_version == 3);

    CalibrationProfile unverified = profile;
    unverified.evidence_class = RecordClass::synthetic_fixture;
    unverified.verification = Verification::estimate;
    CalibrationApplyResult rejected = apply_calibration_profile(base, vehicle, {}, unverified);
    CHECK(!rejected.applied);
    CHECK(!rejected.errors.empty());
    CHECK(std::fabs(rejected.tune.parameters[0].value - 32.0) < 1e-12);

    CalibrationApplyResult wrong_upgrades =
        apply_calibration_profile(base, vehicle, {"upgrade-a"}, profile);
    CHECK(!wrong_upgrades.applied);
    CHECK(!wrong_upgrades.errors.empty());
}

}  // namespace

int main() {
    test_enum_roundtrips();
    test_stable_hash_and_fingerprint();
    test_statistics();
    test_validation();
    test_comparison_and_repeatability();
    test_calibration_dataset();
    test_record_id_and_serialization();
    test_tune_regression();
    test_calibration_profile();

    if (g_failures == 0) {
        std::cout << "benchmark tests: all passed\n";
        return 0;
    }
    std::cerr << "benchmark tests: " << g_failures << " failures\n";
    return 1;
}
