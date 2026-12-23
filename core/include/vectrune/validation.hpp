#ifndef VECTRUNE_VALIDATION_HPP
#define VECTRUNE_VALIDATION_HPP

#include "vectrune/catalog.hpp"

#include <string>
#include <vector>

namespace vectrune {

struct TuneValue {
    std::string parameter_id;
    double value = 0.0;
    std::string unit;
};

struct Measurement {
    std::string name;
    double value = 0.0;
    std::string unit;
    Verification verification = Verification::unknown;
    double variance = 0.0;
    int repetitions = 1;
};

struct ValidationRecord {
    std::string test_id;
    std::string game_id;
    std::string game_version;
    std::string vehicle_id;
    std::string engine_version;
    std::string dataset_version;
    std::vector<std::string> installed_upgrades;
    int performance_index = 0;
    Field<double> vehicle_mass_kg;
    Field<std::string> drivetrain;
    std::string tire_configuration;
    std::vector<TuneValue> tune;
    std::string objective;
    std::string track_or_location;
    std::string weather_and_surface;
    std::string driving_assists;
    std::string controller_configuration;
    std::string test_methodology;
    std::vector<Measurement> baseline_results;
    std::vector<Measurement> generated_results;
    std::vector<Measurement> manual_results;
    std::vector<std::string> expected_effects;
    Verification verification = Verification::unknown;
    Confidence confidence = Confidence::low;
    std::string source;
    int revision = 1;
    std::string known_limitations;
};

bool validate_validation_record(const ValidationRecord& record, std::vector<std::string>* errors);

struct ParameterDifference {
    std::string parameter_id;
    bool present_in_baseline = false;
    bool present_in_generated = false;
    double baseline_value = 0.0;
    double generated_value = 0.0;
};

struct MeasurementDifference {
    std::string name;
    bool present_in_baseline = false;
    bool present_in_generated = false;
    double baseline_value = 0.0;
    double generated_value = 0.0;
    double delta = 0.0;
    bool measured = false;
    double variance = 0.0;
};

struct TuneComparison {
    std::vector<ParameterDifference> parameter_differences;
    std::vector<MeasurementDifference> measurement_differences;
    std::vector<std::string> configuration_differences;
    std::vector<std::string> unresolved_discrepancies;
    std::string recommendation_note;
};

TuneComparison compare_validation_records(const ValidationRecord& baseline,
                                          const ValidationRecord& generated);

std::string serialize_validation_record(const ValidationRecord& record);

struct CalibrationRecord {
    std::string calibration_id;
    std::string baseline_test_id;
    std::string generated_test_id;
    std::string manual_test_id;
    std::string objective;
    std::string revision;
    Verification verification = Verification::unknown;
    std::string parameter_adjustment_history;
    std::string error_metrics;
    std::string tradeoffs;
};

bool validate_calibration_record(const CalibrationRecord& record, std::vector<std::string>* errors);

}  // namespace vectrune

#endif  // VECTRUNE_VALIDATION_HPP
