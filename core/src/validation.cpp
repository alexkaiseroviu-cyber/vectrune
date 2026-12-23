#include "vectrune/validation.hpp"

#include <algorithm>
#include <cmath>
#include <iomanip>
#include <locale>
#include <sstream>

namespace vectrune {
namespace {

bool contains(const std::vector<std::string>& values, const std::string& value) {
    return std::find(values.begin(), values.end(), value) != values.end();
}

void add_unique(std::vector<std::string>* values, const std::string& value) {
    if (!contains(*values, value)) values->push_back(value);
}

bool valid_measurements(const std::vector<Measurement>& measurements, std::vector<std::string>* errors,
                        const std::string& label) {
    bool valid = true;
    for (std::size_t i = 0; i < measurements.size(); ++i) {
        const Measurement& measurement = measurements[i];
        if (measurement.name.empty()) {
            errors->push_back(label + " measurement name is empty");
            valid = false;
        }
        if (measurement.unit.empty()) {
            errors->push_back(label + " measurement unit is empty: " + measurement.name);
            valid = false;
        }
        if (!std::isfinite(measurement.value)) {
            errors->push_back(label + " measurement is not finite: " + measurement.name);
            valid = false;
        }
        for (std::size_t j = i + 1; j < measurements.size(); ++j) {
            if (measurement.name == measurements[j].name) {
                errors->push_back(label + " duplicate measurement: " + measurement.name);
                valid = false;
            }
        }
    }
    return valid;
}

const TuneValue* find_tune(const std::vector<TuneValue>& tune, const std::string& id) {
    for (const TuneValue& value : tune) {
        if (value.parameter_id == id) return &value;
    }
    return nullptr;
}

const Measurement* find_measurement(const std::vector<Measurement>& measurements,
                                    const std::string& name) {
    for (const Measurement& measurement : measurements) {
        if (measurement.name == name) return &measurement;
    }
    return nullptr;
}

}  // namespace

bool validate_validation_record(const ValidationRecord& record, std::vector<std::string>* errors) {
    std::vector<std::string> local_errors;
    std::vector<std::string>* out = errors ? errors : &local_errors;
    out->clear();

    if (record.test_id.empty()) out->push_back("test_id is required");
    if (record.game_id.empty()) out->push_back("game_id is required");
    if (record.vehicle_id.empty()) out->push_back("vehicle_id is required");
    if (record.engine_version.empty()) out->push_back("engine_version is required");
    if (record.dataset_version.empty()) out->push_back("dataset_version is required");
    if (record.objective.empty()) out->push_back("objective is required");
    if (record.track_or_location.empty() && record.objective.empty()) out->push_back("track_or_location or objective context required");
    if (record.source.empty()) out->push_back("source is required");
    if (record.revision < 1) out->push_back("revision must be at least 1");

    for (std::size_t i = 0; i < record.tune.size(); ++i) {
        const TuneValue& value = record.tune[i];
        if (value.parameter_id.empty()) out->push_back("tune parameter id is empty");
        if (value.unit.empty()) out->push_back("tune unit is empty: " + value.parameter_id);
        if (!std::isfinite(value.value)) out->push_back("tune value is not finite: " + value.parameter_id);
        for (std::size_t j = i + 1; j < record.tune.size(); ++j) {
            if (value.parameter_id == record.tune[j].parameter_id) {
                out->push_back("duplicate tune parameter: " + value.parameter_id);
            }
        }
    }
    valid_measurements(record.baseline_results, out, "baseline");
    valid_measurements(record.generated_results, out, "generated");
    return out->empty();
}

TuneComparison compare_validation_records(const ValidationRecord& baseline,
                                          const ValidationRecord& generated) {
    TuneComparison comparison;
    if (baseline.game_id != generated.game_id) {
        comparison.configuration_differences.push_back("game_id");
    }
    if (baseline.vehicle_id != generated.vehicle_id) {
        comparison.configuration_differences.push_back("vehicle_id");
    }
    if (baseline.engine_version != generated.engine_version) {
        comparison.configuration_differences.push_back("engine_version");
    }
    if (baseline.dataset_version != generated.dataset_version) {
        comparison.configuration_differences.push_back("dataset_version");
    }
    if (baseline.objective != generated.objective) {
        comparison.unresolved_discrepancies.push_back("driving objective differs");
    }
    if (baseline.track_or_location != generated.track_or_location) {
        comparison.unresolved_discrepancies.push_back("test environment differs");
    }
    if (baseline.verification == Verification::unknown ||
        generated.verification == Verification::unknown) {
        comparison.unresolved_discrepancies.push_back("verification status is unknown");
    }

    std::vector<std::string> upgrade_ids = baseline.installed_upgrades;
    for (const std::string& id : generated.installed_upgrades) add_unique(&upgrade_ids, id);
    std::sort(upgrade_ids.begin(), upgrade_ids.end());
    for (const std::string& id : upgrade_ids) {
        const bool in_baseline = contains(baseline.installed_upgrades, id);
        const bool in_generated = contains(generated.installed_upgrades, id);
        if (in_baseline != in_generated) {
            comparison.configuration_differences.push_back("installed_upgrades:" + id);
        }
    }

    std::vector<std::string> parameter_ids;
    for (const TuneValue& value : baseline.tune) add_unique(&parameter_ids, value.parameter_id);
    for (const TuneValue& value : generated.tune) add_unique(&parameter_ids, value.parameter_id);
    std::sort(parameter_ids.begin(), parameter_ids.end());
    for (const std::string& id : parameter_ids) {
        const TuneValue* before = find_tune(baseline.tune, id);
        const TuneValue* after = find_tune(generated.tune, id);
        ParameterDifference difference;
        difference.parameter_id = id;
        difference.present_in_baseline = before != nullptr;
        difference.present_in_generated = after != nullptr;
        if (before) difference.baseline_value = before->value;
        if (after) difference.generated_value = after->value;
        comparison.parameter_differences.push_back(difference);
    }

    std::vector<std::string> measurement_names;
    for (const Measurement& measurement : baseline.baseline_results) {
        add_unique(&measurement_names, measurement.name);
    }
    for (const Measurement& measurement : baseline.generated_results) {
        add_unique(&measurement_names, measurement.name);
    }
    for (const Measurement& measurement : generated.baseline_results) {
        add_unique(&measurement_names, measurement.name);
    }
    for (const Measurement& measurement : generated.generated_results) {
        add_unique(&measurement_names, measurement.name);
    }
    std::sort(measurement_names.begin(), measurement_names.end());
    for (const std::string& name : measurement_names) {
        const Measurement* before = find_measurement(baseline.baseline_results, name);
        const Measurement* after = find_measurement(generated.generated_results, name);
        MeasurementDifference difference;
        difference.name = name;
        difference.present_in_baseline = before != nullptr;
        difference.present_in_generated = after != nullptr;
        if (before) difference.baseline_value = before->value;
        if (after) difference.generated_value = after->value;
        difference.measured = before && after && before->verification != Verification::unknown &&
                              after->verification != Verification::unknown;
        if (difference.measured) difference.delta = after->value - before->value;
        else add_unique(&comparison.unresolved_discrepancies, "measurement not comparable: " + name);
        comparison.measurement_differences.push_back(difference);
    }
    return comparison;
}

std::string serialize_validation_record(const ValidationRecord& record) {
    std::ostringstream out;
    out.imbue(std::locale::classic());
    out << "test=" << record.test_id << ';'
        << "game=" << record.game_id << ';'
        << "vehicle=" << record.vehicle_id << ';'
        << "engine=" << record.engine_version << ';'
        << "dataset=" << record.dataset_version << ';'
        << "objective=" << record.objective << ';'
        << "environment=" << record.track_or_location << ';'
        << "source=" << record.source << ';'
        << "revision=" << record.revision << ';'
        << "verification=" << static_cast<int>(record.verification) << ';'
        << "confidence=" << static_cast<int>(record.confidence) << ';';

    std::vector<std::string> upgrades = record.installed_upgrades;
    std::sort(upgrades.begin(), upgrades.end());
    for (const std::string& id : upgrades) out << "upgrade=" << id << ';';
    std::vector<std::string> expected = record.expected_effects;
    std::sort(expected.begin(), expected.end());
    for (const std::string& effect : expected) out << "expected=" << effect << ';';

    std::vector<TuneValue> tune = record.tune;
    std::sort(tune.begin(), tune.end(), [](const TuneValue& a, const TuneValue& b) {
        return a.parameter_id < b.parameter_id;
    });
    for (const TuneValue& value : tune) {
        out << "tune=" << value.parameter_id << ':' << value.unit << ':'
            << std::setprecision(17) << value.value << ';';
    }
    const auto append_measurements = [&out](const std::string& label, std::vector<Measurement> values) {
        std::sort(values.begin(), values.end(), [](const Measurement& a, const Measurement& b) {
            return a.name < b.name;
        });
        for (const Measurement& measurement : values) {
            out << label << '=' << measurement.name << ':' << measurement.unit << ':'
                << std::setprecision(17) << measurement.value << ':'
                << static_cast<int>(measurement.verification) << ';';
        }
    };
    append_measurements("baseline", record.baseline_results);
    append_measurements("generated", record.generated_results);
    return out.str();
}

bool validate_calibration_record(const CalibrationRecord& record, std::vector<std::string>* errors) {
    std::vector<std::string> local_errors;
    std::vector<std::string>* out = errors ? errors : &local_errors;
    out->clear();
    if (record.calibration_id.empty()) out->push_back("calibration_id is required");
    if (record.baseline_test_id.empty()) out->push_back("baseline_test_id is required");
    if (record.generated_test_id.empty()) out->push_back("generated_test_id is required");
    if (record.baseline_test_id == record.generated_test_id) {
        out->push_back("baseline and generated test ids must differ");
    }
    if (!record.manual_test_id.empty() && record.manual_test_id == record.generated_test_id) {
        out->push_back("manual and generated test ids must differ");
    }
    if (record.objective.empty()) out->push_back("objective is required");
    if (record.revision.empty()) out->push_back("revision is required");
    return out->empty();
}

}  // namespace vectrune
