#ifndef VECTRUNE_BENCHMARK_HPP
#define VECTRUNE_BENCHMARK_HPP

#include "vectrune/catalog.hpp"
#include "vectrune/tuning_engine.hpp"
#include "vectrune/validation.hpp"

#include <optional>
#include <string>
#include <vector>

namespace vectrune {

// ---------------------------------------------------------------------------
// Phase 7: benchmark, repeatability, calibration dataset, and regression core.
//
// This layer never invents observations. Records carry their record class and
// verification state; synthetic fixtures can never become release-eligible
// calibration data.
// ---------------------------------------------------------------------------

enum class BenchmarkDiscipline {
    acceleration,
    braking,
    cornering,
    circuit,
    drag,
    drift,
    off_road,
    unknown
};

std::string benchmark_discipline_to_string(BenchmarkDiscipline discipline);
BenchmarkDiscipline benchmark_discipline_from_string(const std::string& value);

enum class MetricDirection { lower_is_better, higher_is_better, not_ordered };

std::string metric_direction_to_string(MetricDirection direction);
MetricDirection metric_direction_from_string(const std::string& value);

// Strict provenance separation required for calibration datasets.
// release_eligible is a dataset gate, not a record class.
enum class RecordClass {
    synthetic_fixture,
    community_observation,
    unverified_user_submission,
    internal_observation,
    independently_verified
};

std::string record_class_to_string(RecordClass value);
RecordClass record_class_from_string(const std::string& value);

enum class EvidenceLevel {
    mathematically_feasible,
    model_predicted,
    empirically_evaluated,
    independently_validated,
    release_eligible
};

std::string evidence_level_to_string(EvidenceLevel value);

enum class RepeatabilityClass {
    insufficient_samples,
    high_variability,
    moderate_variability,
    repeatable,
    not_applicable
};

std::string repeatability_to_string(RepeatabilityClass value);

enum class BenchmarkDecision {
    insufficient_data,
    not_comparable,
    inconclusive,
    improvement,
    regression,
    no_practical_difference
};

std::string benchmark_decision_to_string(BenchmarkDecision value);

struct MetricSpec {
    std::string metric_id;
    std::string unit;
    MetricDirection direction = MetricDirection::not_ordered;
    // A practical threshold is required before an improvement/regression can be
    // declared. Absence of a threshold forces an inconclusive decision.
    std::optional<double> minimum_practical_difference;
};

struct StatisticalPolicy {
    int minimum_attempts = 3;
    double confidence_level = 0.95;
    // Provisional, configurable defaults. Documented as unvalidated heuristics,
    // not universal truths. Protocols may override them.
    double cv_repeatable_max = 0.015;
    double cv_moderate_max = 0.04;
    bool exclude_outliers = false;
    double outlier_iqr_multiplier = 1.5;
};

struct SampleStatistics {
    int total = 0;
    int valid = 0;
    int used = 0;
    double mean = 0.0;
    double median = 0.0;
    double stddev = 0.0;  // sample standard deviation (n - 1)
    double minimum = 0.0;
    double maximum = 0.0;
    double range = 0.0;
    double cv = 0.0;  // stddev / |mean|
    bool cv_valid = false;
    // Indices into the list of valid values (in attempt order), not attempt ids.
    std::vector<int> outlier_indices;
};

struct ConfidenceInterval {
    bool valid = false;
    double lower = 0.0;
    double upper = 0.0;
    double confidence_level = 0.95;
    std::string method;
    std::string note;
};

struct AttemptMeasurement {
    std::string metric_id;
    double value = 0.0;
};

struct Attempt {
    std::string attempt_id;
    int run_number = 0;
    bool valid = true;
    std::string exclusion_reason;
    std::vector<AttemptMeasurement> measurements;
    std::string notes;
};

struct VehicleConfigurationRef {
    std::string vehicle_id;
    std::string game_id;
    std::vector<std::string> installed_upgrades;
    std::string vehicle_configuration_hash;
};

struct TuneSnapshot {
    std::string tune_id;
    std::string tune_hash;
    std::string algorithm_version;
    std::string dataset_version;
    std::vector<TuneValue> parameters;
};

struct BenchmarkEnvironment {
    std::string game_version;
    std::string track_or_location;
    std::string route_or_corner;
    std::string weather;
    std::string surface;
    std::string driving_assists;
    std::string controller_configuration;
    std::string driver_id;
    std::string measurement_source;
    std::string test_procedure_version;
};

struct BenchmarkRecord {
    std::string benchmark_record_id;
    std::string protocol_id;
    BenchmarkDiscipline discipline = BenchmarkDiscipline::unknown;
    RecordClass record_class = RecordClass::synthetic_fixture;
    Verification verification = Verification::unknown;
    int revision = 1;
    std::string source_id;
    std::string source_date;
    std::string recorded_by;
    std::string second_check;
    MetricSpec primary_metric;
    std::vector<MetricSpec> auxiliary_metrics;
    VehicleConfigurationRef baseline_configuration;
    VehicleConfigurationRef candidate_configuration;
    TuneSnapshot baseline_tune;
    TuneSnapshot candidate_tune;
    BenchmarkEnvironment environment;
    std::vector<Attempt> baseline_attempts;
    std::vector<Attempt> candidate_attempts;
    std::vector<std::string> limitations;
    std::vector<std::string> notes;
};

struct BenchmarkComparison {
    bool comparable = false;
    std::vector<std::string> configuration_mismatches;
    std::vector<std::string> environment_mismatches;
    std::vector<std::string> validation_errors;
    SampleStatistics baseline;
    SampleStatistics candidate;
    double delta = 0.0;  // candidate mean - baseline mean
    double percent_change = 0.0;
    bool percent_change_valid = false;
    ConfidenceInterval baseline_mean_ci;
    ConfidenceInterval candidate_mean_ci;
    ConfidenceInterval difference_ci;
    RepeatabilityClass baseline_repeatability = RepeatabilityClass::not_applicable;
    RepeatabilityClass candidate_repeatability = RepeatabilityClass::not_applicable;
    bool practical_threshold_configured = false;
    bool practical_significance = false;
    BenchmarkDecision decision = BenchmarkDecision::insufficient_data;
    EvidenceLevel evidence = EvidenceLevel::mathematically_feasible;
    Confidence confidence = Confidence::low;
    std::vector<std::string> notes;
    std::vector<std::string> limitations;
};

struct CalibrationDataset {
    std::string dataset_version;
    std::vector<std::string> included_benchmark_ids;
    std::vector<std::string> excluded_benchmark_ids;
    std::vector<std::string> exclusion_reasons;
    bool release_eligible = false;
    std::vector<std::string> algorithm_versions;
    std::vector<std::string> protocol_versions;
    std::vector<std::string> limitations;
};

struct TuneParameterChange {
    std::string parameter_id;
    bool present_before = false;
    bool present_after = false;
    double before = 0.0;
    double after = 0.0;
    double delta = 0.0;
};

struct TuneRegressionReport {
    std::string previous_fingerprint;
    std::string current_fingerprint;
    std::vector<TuneParameterChange> parameter_changes;
    std::vector<std::string> support_changes;
    std::vector<std::string> confidence_changes;
    std::vector<ConstraintViolation> new_violations;
    std::vector<std::string> missing_input_changes;
    bool regression_detected = false;
    std::vector<std::string> notes;
};

struct CalibrationAdjustment {
    std::string parameter_id;
    double delta = 0.0;
    std::string unit;
    std::vector<std::string> evidence_benchmark_ids;
};

struct CalibrationProfile {
    std::string profile_id;
    std::string algorithm_id;
    std::string base_algorithm_version;
    std::string calibrated_algorithm_version;
    std::string calibration_dataset_version;
    RecordClass evidence_class = RecordClass::unverified_user_submission;
    Verification verification = Verification::unknown;
    std::string second_check;
    std::vector<std::string> applies_to_vehicle_ids;
    std::vector<std::string> applies_to_game_ids;
    std::vector<std::vector<std::string>> applies_to_upgrade_sets;
    bool applies_to_all_upgrade_configurations = false;
    std::vector<CalibrationAdjustment> adjustments;
    std::vector<std::string> limitations;
};

struct CalibrationApplyResult {
    bool applied = false;
    TuneResult tune;
    std::vector<std::string> errors;
    std::vector<std::string> notes;
};

// Stable, deterministic FNV-1a 64-bit hex digest used for identifiers. It is
// not a cryptographic integrity hash; file/content integrity uses SHA-256 in
// the dataset tooling.
std::string stable_hash_hex(const std::string& input);

TuneSnapshot snapshot_from_tune(const TuneResult& result,
                                const std::string& tune_id,
                                const std::string& tune_hash);
std::string tune_parameters_fingerprint(const std::vector<TuneValue>& parameters);
std::string make_benchmark_record_id(const BenchmarkRecord& record);

bool validate_benchmark_record(const BenchmarkRecord& record,
                               std::vector<std::string>* errors);

SampleStatistics analyze_attempts(const std::vector<Attempt>& attempts,
                                  const std::string& metric_id,
                                  const StatisticalPolicy& policy);

ConfidenceInterval mean_confidence_interval(const SampleStatistics& stats,
                                            double confidence_level);
ConfidenceInterval difference_confidence_interval(const SampleStatistics& baseline,
                                                  const SampleStatistics& candidate,
                                                  double confidence_level);
RepeatabilityClass classify_repeatability(const SampleStatistics& stats,
                                          const StatisticalPolicy& policy);

BenchmarkComparison compare_benchmark_record(const BenchmarkRecord& record,
                                             const StatisticalPolicy& policy);

bool is_release_eligible(const BenchmarkRecord& record,
                         const BenchmarkComparison& comparison);

CalibrationDataset build_calibration_dataset(const std::vector<BenchmarkRecord>& records,
                                             const StatisticalPolicy& policy);

CalibrationApplyResult apply_calibration_profile(
    const TuneResult& base,
    const Vehicle& vehicle,
    const std::vector<std::string>& installed_upgrades,
    const CalibrationProfile& profile);

TuneRegressionReport compare_tune_results(const TuneResult& previous,
                                          const TuneResult& current,
                                          double tolerance = 1e-9);

// Deterministic JSON report serialization. Contains measured attempts,
// aggregates, variability, confidence, limitations, and validation status.
std::string serialize_benchmark_report(const BenchmarkRecord& record,
                                       const BenchmarkComparison& comparison);

std::string serialize_calibration_dataset(const CalibrationDataset& dataset);

std::string serialize_tune_regression_report(const TuneRegressionReport& report);

}  // namespace vectrune

#endif  // VECTRUNE_BENCHMARK_HPP
