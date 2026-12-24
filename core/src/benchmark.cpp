#include "vectrune/benchmark.hpp"

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <iomanip>
#include <limits>
#include <locale>
#include <sstream>
#include <utility>

namespace vectrune {

std::string benchmark_discipline_to_string(BenchmarkDiscipline discipline) {
    switch (discipline) {
        case BenchmarkDiscipline::acceleration: return "acceleration";
        case BenchmarkDiscipline::braking: return "braking";
        case BenchmarkDiscipline::cornering: return "cornering";
        case BenchmarkDiscipline::circuit: return "circuit";
        case BenchmarkDiscipline::drag: return "drag";
        case BenchmarkDiscipline::drift: return "drift";
        case BenchmarkDiscipline::off_road: return "off_road";
        default: return "unknown";
    }
}

BenchmarkDiscipline benchmark_discipline_from_string(const std::string& value) {
    if (value == "acceleration") return BenchmarkDiscipline::acceleration;
    if (value == "braking") return BenchmarkDiscipline::braking;
    if (value == "cornering") return BenchmarkDiscipline::cornering;
    if (value == "circuit") return BenchmarkDiscipline::circuit;
    if (value == "drag") return BenchmarkDiscipline::drag;
    if (value == "drift") return BenchmarkDiscipline::drift;
    if (value == "off_road") return BenchmarkDiscipline::off_road;
    return BenchmarkDiscipline::unknown;
}

std::string metric_direction_to_string(MetricDirection direction) {
    switch (direction) {
        case MetricDirection::lower_is_better: return "lower_is_better";
        case MetricDirection::higher_is_better: return "higher_is_better";
        default: return "not_ordered";
    }
}

MetricDirection metric_direction_from_string(const std::string& value) {
    if (value == "lower_is_better") return MetricDirection::lower_is_better;
    if (value == "higher_is_better") return MetricDirection::higher_is_better;
    return MetricDirection::not_ordered;
}

std::string record_class_to_string(RecordClass value) {
    switch (value) {
        case RecordClass::synthetic_fixture: return "synthetic_fixture";
        case RecordClass::community_observation: return "community_observation";
        case RecordClass::unverified_user_submission: return "unverified_user_submission";
        case RecordClass::internal_observation: return "internal_observation";
        case RecordClass::independently_verified: return "independently_verified";
    }
    return "unverified_user_submission";
}

RecordClass record_class_from_string(const std::string& value) {
    if (value == "synthetic_fixture") return RecordClass::synthetic_fixture;
    if (value == "community_observation") return RecordClass::community_observation;
    if (value == "internal_observation") return RecordClass::internal_observation;
    if (value == "independently_verified") return RecordClass::independently_verified;
    return RecordClass::unverified_user_submission;
}

std::string evidence_level_to_string(EvidenceLevel value) {
    switch (value) {
        case EvidenceLevel::mathematically_feasible: return "mathematically_feasible";
        case EvidenceLevel::model_predicted: return "model_predicted";
        case EvidenceLevel::empirically_evaluated: return "empirically_evaluated";
        case EvidenceLevel::independently_validated: return "independently_validated";
        case EvidenceLevel::release_eligible: return "release_eligible";
    }
    return "mathematically_feasible";
}

std::string repeatability_to_string(RepeatabilityClass value) {
    switch (value) {
        case RepeatabilityClass::insufficient_samples: return "insufficient_samples";
        case RepeatabilityClass::high_variability: return "high_variability";
        case RepeatabilityClass::moderate_variability: return "moderate_variability";
        case RepeatabilityClass::repeatable: return "repeatable";
        case RepeatabilityClass::not_applicable: return "not_applicable";
    }
    return "not_applicable";
}

std::string benchmark_decision_to_string(BenchmarkDecision value) {
    switch (value) {
        case BenchmarkDecision::insufficient_data: return "insufficient_data";
        case BenchmarkDecision::not_comparable: return "not_comparable";
        case BenchmarkDecision::inconclusive: return "inconclusive";
        case BenchmarkDecision::improvement: return "improvement";
        case BenchmarkDecision::regression: return "regression";
        case BenchmarkDecision::no_practical_difference: return "no_practical_difference";
    }
    return "inconclusive";
}

namespace {

bool contains(const std::vector<std::string>& values, const std::string& value) {
    return std::find(values.begin(), values.end(), value) != values.end();
}

void add_unique(std::vector<std::string>* values, const std::string& value) {
    if (!contains(*values, value)) values->push_back(value);
}

bool finite(double value) { return std::isfinite(value); }

bool same_string(const std::string& a, const std::string& b) { return a == b; }

std::vector<std::string> sorted(std::vector<std::string> values) {
    std::sort(values.begin(), values.end());
    return values;
}

double percentile(const std::vector<double>& sorted_values, double p) {
    if (sorted_values.empty()) return 0.0;
    const double position = p * static_cast<double>(sorted_values.size() - 1);
    const std::size_t lower = static_cast<std::size_t>(std::floor(position));
    const std::size_t upper = static_cast<std::size_t>(std::ceil(position));
    if (lower == upper) return sorted_values[lower];
    const double fraction = position - static_cast<double>(lower);
    return sorted_values[lower] + fraction * (sorted_values[upper] - sorted_values[lower]);
}

double median_of(const std::vector<double>& sorted_values) {
    if (sorted_values.empty()) return 0.0;
    const std::size_t n = sorted_values.size();
    if (n % 2 == 1) return sorted_values[n / 2];
    return 0.5 * (sorted_values[n / 2 - 1] + sorted_values[n / 2]);
}

double t_critical(int degrees_of_freedom, double confidence_level) {
    static const double k90[30] = {
        6.314, 2.920, 2.353, 2.132, 2.015, 1.943, 1.895, 1.860, 1.833, 1.812,
        1.796, 1.782, 1.771, 1.761, 1.753, 1.746, 1.740, 1.734, 1.729, 1.725,
        1.721, 1.717, 1.714, 1.711, 1.708, 1.706, 1.703, 1.701, 1.699, 1.697
    };
    static const double k95[30] = {
        12.706, 4.303, 3.182, 2.776, 2.571, 2.447, 2.365, 2.306, 2.262, 2.228,
        2.201, 2.179, 2.160, 2.145, 2.131, 2.120, 2.110, 2.101, 2.093, 2.086,
        2.080, 2.074, 2.069, 2.064, 2.060, 2.056, 2.052, 2.048, 2.045, 2.042
    };
    static const double k99[30] = {
        63.657, 9.925, 5.841, 4.604, 4.032, 3.707, 3.499, 3.355, 3.250, 3.169,
        3.106, 3.055, 3.012, 2.977, 2.947, 2.921, 2.898, 2.878, 2.861, 2.845,
        2.831, 2.819, 2.807, 2.797, 2.787, 2.779, 2.771, 2.763, 2.756, 2.750
    };
    const bool c90 = std::fabs(confidence_level - 0.90) < 1e-9;
    const bool c95 = std::fabs(confidence_level - 0.95) < 1e-9;
    const bool c99 = std::fabs(confidence_level - 0.99) < 1e-9;
    if (!c90 && !c95 && !c99) return 0.0;
    if (degrees_of_freedom > 30) return c90 ? 1.645 : (c95 ? 1.96 : 2.576);
    if (degrees_of_freedom < 1) return 0.0;
    const int index = degrees_of_freedom - 1;
    if (c90) return k90[index];
    if (c95) return k95[index];
    return k99[index];
}

const AttemptMeasurement* find_measurement(const Attempt& attempt, const std::string& metric_id) {
    for (const AttemptMeasurement& m : attempt.measurements) {
        if (m.metric_id == metric_id) return &m;
    }
    return nullptr;
}

std::string json_escape(const std::string& value) {
    std::ostringstream out;
    for (unsigned char c : value) {
        switch (c) {
            case '"': out << "\\\""; break;
            case '\\': out << "\\\\"; break;
            case '\b': out << "\\b"; break;
            case '\f': out << "\\f"; break;
            case '\n': out << "\\n"; break;
            case '\r': out << "\\r"; break;
            case '\t': out << "\\t"; break;
            default:
                if (c < 0x20) {
                    out << "\\u00" << std::hex << std::setw(2) << std::setfill('0')
                        << static_cast<int>(c) << std::dec;
                } else {
                    out << static_cast<char>(c);
                }
        }
    }
    return out.str();
}

void append_string(std::ostringstream& out, const std::string& value) {
    out << '"' << json_escape(value) << '"';
}

void append_number(std::ostringstream& out, double value) {
    if (!finite(value)) {
        out << "null";
        return;
    }
    out << std::setprecision(17) << value;
}

void append_bool(std::ostringstream& out, bool value) {
    out << (value ? "true" : "false");
}

void append_string_array(std::ostringstream& out, const std::vector<std::string>& values) {
    out << '[';
    for (std::size_t i = 0; i < values.size(); ++i) {
        if (i) out << ", ";
        append_string(out, values[i]);
    }
    out << ']';
}

void append_numbers(std::ostringstream& out, const std::vector<int>& values) {
    out << '[';
    for (std::size_t i = 0; i < values.size(); ++i) {
        if (i) out << ", ";
        out << values[i];
    }
    out << ']';
}

void append_attempts(std::ostringstream& out, const std::vector<Attempt>& attempts) {
    out << '[';
    for (std::size_t i = 0; i < attempts.size(); ++i) {
        if (i) out << ", ";
        const Attempt& a = attempts[i];
        out << "{\"attempt_id\": ";
        append_string(out, a.attempt_id);
        out << ", \"run_number\": " << a.run_number << ", \"valid\": ";
        append_bool(out, a.valid);
        out << ", \"exclusion_reason\": ";
        if (a.exclusion_reason.empty()) out << "null"; else append_string(out, a.exclusion_reason);
        out << ", \"measurements\": {";
        for (std::size_t j = 0; j < a.measurements.size(); ++j) {
            if (j) out << ", ";
            append_string(out, a.measurements[j].metric_id);
            out << ": ";
            append_number(out, a.measurements[j].value);
        }
        out << "}, \"notes\": ";
        append_string(out, a.notes);
        out << '}';
    }
    out << ']';
}

void append_stats(std::ostringstream& out, const SampleStatistics& stats) {
    out << "{\"total\": " << stats.total << ", \"valid\": " << stats.valid
        << ", \"used\": " << stats.used << ", \"mean\": ";
    append_number(out, stats.mean);
    out << ", \"median\": ";
    append_number(out, stats.median);
    out << ", \"stddev\": ";
    append_number(out, stats.stddev);
    out << ", \"minimum\": ";
    append_number(out, stats.minimum);
    out << ", \"maximum\": ";
    append_number(out, stats.maximum);
    out << ", \"range\": ";
    append_number(out, stats.range);
    out << ", \"cv\": ";
    append_number(out, stats.cv);
    out << ", \"cv_valid\": ";
    append_bool(out, stats.cv_valid);
    out << ", \"outlier_indices\": ";
    append_numbers(out, stats.outlier_indices);
    out << '}';
}

void append_ci(std::ostringstream& out, const ConfidenceInterval& ci) {
    out << "{\"valid\": ";
    append_bool(out, ci.valid);
    out << ", \"lower\": ";
    append_number(out, ci.lower);
    out << ", \"upper\": ";
    append_number(out, ci.upper);
    out << ", \"confidence_level\": ";
    append_number(out, ci.confidence_level);
    out << ", \"method\": ";
    append_string(out, ci.method);
    out << ", \"note\": ";
    append_string(out, ci.note);
    out << '}';
}

void append_metric_spec(std::ostringstream& out, const MetricSpec& spec) {
    out << "{\"metric_id\": ";
    append_string(out, spec.metric_id);
    out << ", \"unit\": ";
    append_string(out, spec.unit);
    out << ", \"direction\": ";
    append_string(out, metric_direction_to_string(spec.direction));
    out << ", \"minimum_practical_difference\": ";
    if (spec.minimum_practical_difference.has_value() && finite(*spec.minimum_practical_difference)) {
        append_number(out, *spec.minimum_practical_difference);
    } else {
        out << "null";
    }
    out << '}';
}

void append_tune_snapshot(std::ostringstream& out, const TuneSnapshot& tune) {
    out << "{\"tune_id\": ";
    append_string(out, tune.tune_id);
    out << ", \"tune_hash\": ";
    append_string(out, tune.tune_hash);
    out << ", \"algorithm_version\": ";
    append_string(out, tune.algorithm_version);
    out << ", \"dataset_version\": ";
    append_string(out, tune.dataset_version);
    out << ", \"parameters\": [";
    for (std::size_t i = 0; i < tune.parameters.size(); ++i) {
        if (i) out << ", ";
        const TuneValue& p = tune.parameters[i];
        out << "{\"parameter_id\": ";
        append_string(out, p.parameter_id);
        out << ", \"value\": ";
        append_number(out, p.value);
        out << ", \"unit\": ";
        append_string(out, p.unit);
        out << '}';
    }
    out << "]}";
}

std::string verification_to_string(Verification v) {
    switch (v) {
        case Verification::unknown: return "unknown";
        case Verification::verified_in_game: return "verified_in_game";
        case Verification::verified_official: return "verified_official";
        case Verification::observed_unchecked: return "observed_unchecked";
        case Verification::licensed_unverified: return "licensed_unverified";
        case Verification::community_unverified: return "community_unverified";
        case Verification::estimate: return "estimate";
    }
    return "unknown";
}

}  // namespace

std::string stable_hash_hex(const std::string& input) {
    std::uint64_t hash = 1469598103934665603ULL;
    for (unsigned char byte : input) {
        hash ^= static_cast<std::uint64_t>(byte);
        hash *= 1099511628211ULL;
    }
    std::ostringstream out;
    out << std::hex << std::setfill('0') << std::setw(16) << hash;
    return out.str();
}

std::string tune_parameters_fingerprint(const std::vector<TuneValue>& parameters) {
    std::vector<TuneValue> values = parameters;
    std::sort(values.begin(), values.end(), [](const TuneValue& a, const TuneValue& b) {
        return a.parameter_id < b.parameter_id;
    });
    std::ostringstream out;
    out.imbue(std::locale::classic());
    out << std::setprecision(17);
    for (const TuneValue& p : values) {
        out << "param=" << p.parameter_id << ':' << p.unit << ':';
        append_number(out, p.value);
        out << ';';
    }
    return stable_hash_hex(out.str());
}

TuneSnapshot snapshot_from_tune(const TuneResult& result,
                                const std::string& tune_id,
                                const std::string& tune_hash) {
    TuneSnapshot snapshot;
    snapshot.tune_id = tune_id;
    snapshot.tune_hash = tune_hash;
    snapshot.algorithm_version = result.algorithm_version;
    snapshot.dataset_version = "data-v" + std::to_string(result.data_version);
    for (const TuneParameter& p : result.parameters) {
        TuneValue value;
        value.parameter_id = p.parameter_id;
        value.value = p.value;
        value.unit = p.unit;
        snapshot.parameters.push_back(value);
    }
    std::sort(snapshot.parameters.begin(), snapshot.parameters.end(),
              [](const TuneValue& a, const TuneValue& b) {
                  return a.parameter_id < b.parameter_id;
              });
    if (snapshot.tune_hash.empty()) {
        snapshot.tune_hash = tune_parameters_fingerprint(snapshot.parameters);
    }
    return snapshot;
}

std::string make_benchmark_record_id(const BenchmarkRecord& record) {
    std::ostringstream out;
    out.imbue(std::locale::classic());
    out << std::setprecision(17);
    out << "protocol=" << record.protocol_id << ';'
        << "discipline=" << benchmark_discipline_to_string(record.discipline) << ';'
        << "class=" << record_class_to_string(record.record_class) << ';'
        << "game=" << record.baseline_configuration.game_id << ":"
        << record.environment.game_version << ';'
        << "vehicle=" << record.baseline_configuration.vehicle_id << ';';
    for (const std::string& upgrade : sorted(record.baseline_configuration.installed_upgrades)) {
        out << "baseline_upgrade=" << upgrade << ';';
    }
    for (const std::string& upgrade : sorted(record.candidate_configuration.installed_upgrades)) {
        out << "candidate_upgrade=" << upgrade << ';';
    }
    out << "baseline_config=" << record.baseline_configuration.vehicle_configuration_hash << ';'
        << "candidate_config=" << record.candidate_configuration.vehicle_configuration_hash << ';'
        << "baseline_tune=" << record.baseline_tune.tune_hash << ';'
        << "candidate_tune=" << record.candidate_tune.tune_hash << ';'
        << "track=" << record.environment.track_or_location << ';'
        << "route=" << record.environment.route_or_corner << ';'
        << "weather=" << record.environment.weather << ';'
        << "surface=" << record.environment.surface << ';'
        << "assists=" << record.environment.driving_assists << ';'
        << "controller=" << record.environment.controller_configuration << ';'
        << "driver=" << record.environment.driver_id << ';'
        << "source=" << record.environment.measurement_source << ';'
        << "procedure=" << record.environment.test_procedure_version << ';'
        << "metric=" << record.primary_metric.metric_id << ':'
        << record.primary_metric.unit << ':' << metric_direction_to_string(record.primary_metric.direction) << ';';
    const auto append_arm = [&out](const char* label, const std::vector<Attempt>& attempts) {
        std::vector<const Attempt*> ordered;
        for (const Attempt& a : attempts) ordered.push_back(&a);
        std::sort(ordered.begin(), ordered.end(), [](const Attempt* a, const Attempt* b) {
            return a->attempt_id < b->attempt_id;
        });
        for (const Attempt* a : ordered) {
            out << label << '_' << a->attempt_id << ':' << a->run_number << ':'
                << (a->valid ? 1 : 0) << ':';
            std::vector<AttemptMeasurement> measurements = a->measurements;
            std::sort(measurements.begin(), measurements.end(),
                      [](const AttemptMeasurement& x, const AttemptMeasurement& y) {
                          return x.metric_id < y.metric_id;
                      });
            for (const AttemptMeasurement& m : measurements) {
                out << m.metric_id << '=';
                append_number(out, m.value);
                out << ',';
            }
            out << ';';
        }
    };
    append_arm("b", record.baseline_attempts);
    append_arm("c", record.candidate_attempts);
    return "bm-" + stable_hash_hex(out.str());
}

bool validate_benchmark_record(const BenchmarkRecord& record,
                               std::vector<std::string>* errors) {
    std::vector<std::string> local;
    std::vector<std::string>* out = errors ? errors : &local;
    out->clear();

    if (record.benchmark_record_id.empty()) out->push_back("benchmark_record_id is required");
    if (record.protocol_id.empty()) out->push_back("protocol_id is required");
    if (record.discipline == BenchmarkDiscipline::unknown) out->push_back("discipline is required");
    if (record.revision < 1) out->push_back("revision must be at least 1");
    if (record.source_id.empty()) out->push_back("source_id is required");
    if (record.source_date.empty()) out->push_back("source_date is required");
    if (record.recorded_by.empty()) out->push_back("recorded_by is required");

    switch (record.record_class) {
        case RecordClass::synthetic_fixture:
            if (record.verification != Verification::unknown && record.verification != Verification::estimate) {
                out->push_back("synthetic_fixture cannot carry a verified status");
            }
            break;
        case RecordClass::community_observation:
            if (record.verification != Verification::community_unverified &&
                record.verification != Verification::observed_unchecked) {
                out->push_back("community_observation requires community_unverified or observed_unchecked");
            }
            break;
        case RecordClass::unverified_user_submission:
            if (record.verification != Verification::unknown && record.verification != Verification::estimate) {
                out->push_back("unverified_user_submission cannot be verified");
            }
            break;
        case RecordClass::internal_observation:
            if (record.verification != Verification::observed_unchecked &&
                record.verification != Verification::verified_in_game) {
                out->push_back("internal_observation requires observed_unchecked or verified_in_game");
            }
            break;
        case RecordClass::independently_verified:
            if (record.verification != Verification::verified_in_game) {
                out->push_back("independently_verified requires verified_in_game");
            }
            if (record.second_check.empty()) {
                out->push_back("independently_verified requires a second_check");
            }
            break;
    }
    if (record.verification == Verification::verified_in_game && record.second_check.empty()) {
        out->push_back("verified_in_game requires a second_check");
    }

    if (record.primary_metric.metric_id.empty()) out->push_back("primary_metric.metric_id is required");
    if (record.primary_metric.unit.empty()) out->push_back("primary_metric.unit is required");
    if (record.primary_metric.direction == MetricDirection::not_ordered) {
        out->push_back("primary_metric.direction must be ordered");
    }
    if (record.primary_metric.minimum_practical_difference.has_value()) {
        const double threshold = *record.primary_metric.minimum_practical_difference;
        if (!finite(threshold) || threshold < 0.0) {
            out->push_back("primary_metric.minimum_practical_difference must be finite and non-negative");
        }
    }
    for (const MetricSpec& spec : record.auxiliary_metrics) {
        if (spec.metric_id.empty()) out->push_back("auxiliary metric_id is required");
        if (spec.unit.empty()) out->push_back("auxiliary metric unit is required");
        if (spec.minimum_practical_difference.has_value() &&
            (!finite(*spec.minimum_practical_difference) || *spec.minimum_practical_difference < 0.0)) {
            out->push_back("auxiliary minimum_practical_difference must be finite and non-negative");
        }
    }

    const auto validate_config = [out](const VehicleConfigurationRef& config, const char* label) {
        if (config.vehicle_id.empty()) out->push_back(std::string(label) + ".vehicle_id is required");
        if (config.game_id.empty()) out->push_back(std::string(label) + ".game_id is required");
    };
    validate_config(record.baseline_configuration, "baseline_configuration");
    validate_config(record.candidate_configuration, "candidate_configuration");

    const auto validate_tune = [out](const TuneSnapshot& tune, const char* label) {
        if (tune.tune_id.empty()) out->push_back(std::string(label) + ".tune_id is required");
        if (tune.tune_hash.empty()) out->push_back(std::string(label) + ".tune_hash is required");
        if (tune.algorithm_version.empty()) out->push_back(std::string(label) + ".algorithm_version is required");
        if (tune.dataset_version.empty()) out->push_back(std::string(label) + ".dataset_version is required");
        for (std::size_t i = 0; i < tune.parameters.size(); ++i) {
            const TuneValue& p = tune.parameters[i];
            if (p.parameter_id.empty()) out->push_back(std::string(label) + " parameter_id is required");
            if (p.unit.empty()) out->push_back(std::string(label) + " parameter unit is required: " + p.parameter_id);
            if (!finite(p.value)) out->push_back(std::string(label) + " parameter value is not finite: " + p.parameter_id);
            for (std::size_t j = i + 1; j < tune.parameters.size(); ++j) {
                if (p.parameter_id == tune.parameters[j].parameter_id) {
                    out->push_back(std::string(label) + " duplicate parameter: " + p.parameter_id);
                }
            }
        }
    };
    validate_tune(record.baseline_tune, "baseline_tune");
    validate_tune(record.candidate_tune, "candidate_tune");

    const BenchmarkEnvironment& env = record.environment;
    const std::pair<const char*, const std::string*> required_env[] = {
        {"game_version", &env.game_version},
        {"track_or_location", &env.track_or_location},
        {"weather", &env.weather},
        {"surface", &env.surface},
        {"driving_assists", &env.driving_assists},
        {"controller_configuration", &env.controller_configuration},
        {"driver_id", &env.driver_id},
        {"measurement_source", &env.measurement_source},
        {"test_procedure_version", &env.test_procedure_version},
    };
    for (const auto& item : required_env) {
        if (item.second->empty()) out->push_back(std::string("environment.") + item.first + " is required");
    }

    const auto validate_attempts = [&record, out](const std::vector<Attempt>& attempts, const char* label) {
        if (attempts.empty()) {
            out->push_back(std::string(label) + " attempts are required; protocol files hold procedures without results");
            return;
        }
        for (std::size_t i = 0; i < attempts.size(); ++i) {
            const Attempt& a = attempts[i];
            if (a.attempt_id.empty()) out->push_back(std::string(label) + " attempt_id is required");
            if (a.run_number < 1) out->push_back(std::string(label) + " run_number must be at least 1");
            for (std::size_t j = i + 1; j < attempts.size(); ++j) {
                if (a.attempt_id == attempts[j].attempt_id) {
                    out->push_back(std::string(label) + " duplicate attempt_id: " + a.attempt_id);
                }
            }
            if (!a.valid) {
                if (a.exclusion_reason.empty()) {
                    out->push_back(std::string(label) + " invalid attempt requires exclusion_reason: " + a.attempt_id);
                }
                continue;
            }
            if (a.measurements.empty()) {
                out->push_back(std::string(label) + " valid attempt has no measurements: " + a.attempt_id);
            }
            bool has_primary = false;
            for (std::size_t j = 0; j < a.measurements.size(); ++j) {
                const AttemptMeasurement& m = a.measurements[j];
                if (m.metric_id.empty()) out->push_back(std::string(label) + " measurement metric_id is required");
                if (!finite(m.value)) {
                    out->push_back(std::string(label) + " measurement is not finite: " + m.metric_id);
                }
                if (m.metric_id == record.primary_metric.metric_id) has_primary = true;
                for (std::size_t k = j + 1; k < a.measurements.size(); ++k) {
                    if (m.metric_id == a.measurements[k].metric_id) {
                        out->push_back(std::string(label) + " duplicate measurement: " + m.metric_id);
                    }
                }
            }
            if (!has_primary) {
                out->push_back(std::string(label) + " valid attempt lacks primary metric: " + a.attempt_id);
            }
        }
    };
    validate_attempts(record.baseline_attempts, "baseline");
    validate_attempts(record.candidate_attempts, "candidate");

    bool has_limitation = false;
    for (const std::string& limitation : record.limitations) {
        if (!limitation.empty()) has_limitation = true;
    }
    if (!has_limitation) out->push_back("at least one known limitation is required");
    return out->empty();
}

SampleStatistics analyze_attempts(const std::vector<Attempt>& attempts,
                                  const std::string& metric_id,
                                  const StatisticalPolicy& policy) {
    SampleStatistics stats;
    stats.total = static_cast<int>(attempts.size());
    std::vector<double> values;
    for (const Attempt& attempt : attempts) {
        if (!attempt.valid) continue;
        const AttemptMeasurement* measurement = find_measurement(attempt, metric_id);
        if (!measurement || !finite(measurement->value)) continue;
        values.push_back(measurement->value);
    }
    stats.valid = static_cast<int>(values.size());
    if (values.empty()) {
        stats.used = 0;
        return stats;
    }

    std::vector<double> ordered = values;
    std::sort(ordered.begin(), ordered.end());
    if (ordered.size() >= 4) {
        const double q1 = percentile(ordered, 0.25);
        const double q3 = percentile(ordered, 0.75);
        const double iqr = q3 - q1;
        const double low = q1 - policy.outlier_iqr_multiplier * iqr;
        const double high = q3 + policy.outlier_iqr_multiplier * iqr;
        for (std::size_t i = 0; i < values.size(); ++i) {
            if (values[i] < low || values[i] > high) {
                stats.outlier_indices.push_back(static_cast<int>(i));
            }
        }
    }

    std::vector<double> used_values;
    for (std::size_t i = 0; i < values.size(); ++i) {
        const bool outlier = std::find(stats.outlier_indices.begin(), stats.outlier_indices.end(),
                                       static_cast<int>(i)) != stats.outlier_indices.end();
        if (policy.exclude_outliers && outlier) continue;
        used_values.push_back(values[i]);
    }
    stats.used = static_cast<int>(used_values.size());
    if (used_values.empty()) return stats;

    std::sort(used_values.begin(), used_values.end());
    double sum = 0.0;
    for (double value : used_values) sum += value;
    stats.mean = sum / static_cast<double>(used_values.size());
    stats.median = median_of(used_values);
    stats.minimum = used_values.front();
    stats.maximum = used_values.back();
    stats.range = stats.maximum - stats.minimum;
    if (used_values.size() >= 2) {
        double squared = 0.0;
        for (double value : used_values) {
            const double diff = value - stats.mean;
            squared += diff * diff;
        }
        stats.stddev = std::sqrt(squared / static_cast<double>(used_values.size() - 1));
        if (stats.mean != 0.0) {
            stats.cv = stats.stddev / std::fabs(stats.mean);
            stats.cv_valid = true;
        }
    }
    return stats;
}

ConfidenceInterval mean_confidence_interval(const SampleStatistics& stats,
                                            double confidence_level) {
    ConfidenceInterval ci;
    ci.confidence_level = confidence_level;
    ci.method = "one_sample_t";
    if (stats.used < 2) {
        ci.note = "fewer than two used attempts";
        return ci;
    }
    const double t = t_critical(stats.used - 1, confidence_level);
    if (t <= 0.0) {
        ci.note = "confidence level not supported by the critical-value table";
        return ci;
    }
    const double margin = t * stats.stddev / std::sqrt(static_cast<double>(stats.used));
    ci.lower = stats.mean - margin;
    ci.upper = stats.mean + margin;
    ci.valid = finite(ci.lower) && finite(ci.upper);
    if (stats.stddev == 0.0) {
        ci.note = "zero observed variance; interval does not include measurement resolution uncertainty";
    }
    return ci;
}

ConfidenceInterval difference_confidence_interval(const SampleStatistics& baseline,
                                                  const SampleStatistics& candidate,
                                                  double confidence_level) {
    ConfidenceInterval ci;
    ci.confidence_level = confidence_level;
    ci.method = "welch_t_approx";
    if (baseline.used < 2 || candidate.used < 2) {
        ci.note = "fewer than two used attempts in one arm";
        return ci;
    }
    const double n1 = static_cast<double>(baseline.used);
    const double n2 = static_cast<double>(candidate.used);
    const double v1 = baseline.stddev * baseline.stddev;
    const double v2 = candidate.stddev * candidate.stddev;
    const double term1 = v1 / n1;
    const double term2 = v2 / n2;
    const double se_squared = term1 + term2;
    const double delta = candidate.mean - baseline.mean;
    if (se_squared <= 0.0) {
        const int df = baseline.used + candidate.used - 2;
        const double t = t_critical(df, confidence_level);
        if (t <= 0.0) {
            ci.note = "confidence level not supported by the critical-value table";
            return ci;
        }
        ci.lower = delta;
        ci.upper = delta;
        ci.valid = finite(delta);
        ci.note = "zero observed variance in both arms; interval does not include measurement resolution uncertainty";
        return ci;
    }
    const double denominator =
        (term1 * term1) / static_cast<double>(baseline.used - 1) +
        (term2 * term2) / static_cast<double>(candidate.used - 1);
    if (denominator <= 0.0) {
        ci.note = "invalid Welch degrees of freedom";
        return ci;
    }
    const double df = (se_squared * se_squared) / denominator;
    int df_int = static_cast<int>(std::floor(df));
    if (df_int < 1) df_int = 1;
    const double t = t_critical(df_int, confidence_level);
    if (t <= 0.0) {
        ci.note = "confidence level not supported by the critical-value table";
        return ci;
    }
    const double margin = t * std::sqrt(se_squared);
    ci.lower = delta - margin;
    ci.upper = delta + margin;
    ci.valid = finite(ci.lower) && finite(ci.upper);
    return ci;
}

RepeatabilityClass classify_repeatability(const SampleStatistics& stats,
                                          const StatisticalPolicy& policy) {
    if (stats.used < policy.minimum_attempts) return RepeatabilityClass::insufficient_samples;
    if (!stats.cv_valid) return RepeatabilityClass::not_applicable;
    if (stats.cv <= policy.cv_repeatable_max) return RepeatabilityClass::repeatable;
    if (stats.cv <= policy.cv_moderate_max) return RepeatabilityClass::moderate_variability;
    return RepeatabilityClass::high_variability;
}

BenchmarkComparison compare_benchmark_record(const BenchmarkRecord& record,
                                             const StatisticalPolicy& policy) {
    BenchmarkComparison comparison;
    validate_benchmark_record(record, &comparison.validation_errors);
    if (!comparison.validation_errors.empty()) {
        comparison.decision = BenchmarkDecision::not_comparable;
        comparison.evidence = EvidenceLevel::mathematically_feasible;
        comparison.confidence = Confidence::low;
        comparison.notes.push_back("record failed validation; no comparison was evaluated");
        return comparison;
    }

    const VehicleConfigurationRef& b = record.baseline_configuration;
    const VehicleConfigurationRef& c = record.candidate_configuration;
    if (!same_string(b.game_id, c.game_id)) comparison.configuration_mismatches.push_back("game_id");
    if (!same_string(b.vehicle_id, c.vehicle_id)) comparison.configuration_mismatches.push_back("vehicle_id");
    if (sorted(b.installed_upgrades) != sorted(c.installed_upgrades)) {
        comparison.configuration_mismatches.push_back("installed_upgrades");
    }
    if (!b.vehicle_configuration_hash.empty() && !c.vehicle_configuration_hash.empty()) {
        if (!same_string(b.vehicle_configuration_hash, c.vehicle_configuration_hash)) {
            comparison.configuration_mismatches.push_back("vehicle_configuration_hash");
        }
    } else if (!b.vehicle_configuration_hash.empty() || !c.vehicle_configuration_hash.empty()) {
        comparison.configuration_mismatches.push_back("vehicle_configuration_hash_missing_on_one_arm");
    } else {
        add_unique(&comparison.limitations, "vehicle configuration hash is not recorded on either arm");
    }

    const BenchmarkEnvironment& e = record.environment;
    // The environment is shared by both arms in this schema; check required
    // values exist and are non-empty via validation.
    if (e.game_version.empty()) comparison.environment_mismatches.push_back("game_version_missing");
    if (!same_string(record.baseline_tune.algorithm_version, record.candidate_tune.algorithm_version)) {
        add_unique(&comparison.notes, "baseline and candidate tunes come from different algorithm versions");
    }
    if (!same_string(record.baseline_tune.dataset_version, record.candidate_tune.dataset_version)) {
        add_unique(&comparison.notes, "baseline and candidate tunes come from different dataset versions");
    }

    const std::string metric = record.primary_metric.metric_id;
    comparison.baseline = analyze_attempts(record.baseline_attempts, metric, policy);
    comparison.candidate = analyze_attempts(record.candidate_attempts, metric, policy);
    comparison.baseline_repeatability = classify_repeatability(comparison.baseline, policy);
    comparison.candidate_repeatability = classify_repeatability(comparison.candidate, policy);
    comparison.baseline_mean_ci = mean_confidence_interval(comparison.baseline, policy.confidence_level);
    comparison.candidate_mean_ci = mean_confidence_interval(comparison.candidate, policy.confidence_level);
    comparison.difference_ci = difference_confidence_interval(comparison.baseline, comparison.candidate,
                                                              policy.confidence_level);

    if (comparison.baseline.used > 0 && comparison.candidate.used > 0) {
        comparison.delta = comparison.candidate.mean - comparison.baseline.mean;
        if (comparison.baseline.mean != 0.0 && finite(comparison.delta) && finite(comparison.baseline.mean)) {
            comparison.percent_change = (comparison.delta / comparison.baseline.mean) * 100.0;
            comparison.percent_change_valid = true;
        }
    }

    comparison.comparable = comparison.configuration_mismatches.empty() &&
                            comparison.environment_mismatches.empty();
    const bool threshold_configured = record.primary_metric.minimum_practical_difference.has_value();
    comparison.practical_threshold_configured = threshold_configured;
    const int minimum = policy.minimum_attempts > 0 ? policy.minimum_attempts : 1;

    if (!comparison.comparable) {
        comparison.decision = BenchmarkDecision::not_comparable;
    } else if (comparison.baseline.used < minimum || comparison.candidate.used < minimum) {
        comparison.decision = BenchmarkDecision::insufficient_data;
        comparison.notes.push_back("minimum attempt count not met in one or both arms");
    } else if (comparison.baseline_repeatability == RepeatabilityClass::high_variability ||
               comparison.candidate_repeatability == RepeatabilityClass::high_variability) {
        comparison.decision = BenchmarkDecision::inconclusive;
        comparison.notes.push_back("high run-to-run variability prevents a reliable comparison");
    } else if (!comparison.difference_ci.valid) {
        comparison.decision = BenchmarkDecision::insufficient_data;
        comparison.notes.push_back("difference confidence interval could not be computed");
    } else {
        const bool ci_excludes_zero = comparison.difference_ci.lower > 0.0 ||
                                      comparison.difference_ci.upper < 0.0;
        if (!threshold_configured) {
            comparison.decision = BenchmarkDecision::inconclusive;
            comparison.notes.push_back("no minimum practical difference configured");
        } else if (record.primary_metric.direction == MetricDirection::not_ordered) {
            comparison.decision = BenchmarkDecision::inconclusive;
            comparison.notes.push_back("primary metric has no ordered direction");
        } else {
            const double threshold = *record.primary_metric.minimum_practical_difference;
            const double magnitude = std::fabs(comparison.delta);
            if (magnitude < threshold) {
                comparison.decision = BenchmarkDecision::no_practical_difference;
                comparison.notes.push_back("observed difference is below the practical threshold");
            } else if (!ci_excludes_zero) {
                comparison.decision = BenchmarkDecision::inconclusive;
                comparison.notes.push_back("confidence interval includes zero");
            } else {
                comparison.practical_significance = true;
                const bool better = record.primary_metric.direction == MetricDirection::lower_is_better
                                        ? comparison.delta < 0.0
                                        : comparison.delta > 0.0;
                comparison.decision = better ? BenchmarkDecision::improvement
                                             : BenchmarkDecision::regression;
            }
        }
    }

    const bool independent = record.record_class == RecordClass::independently_verified;
    const bool internal_or_independent = independent ||
                                         record.record_class == RecordClass::internal_observation;
    const bool both_repeatable = comparison.baseline_repeatability == RepeatabilityClass::repeatable &&
                                 comparison.candidate_repeatability == RepeatabilityClass::repeatable;
    const bool evidence_decision = comparison.decision == BenchmarkDecision::improvement ||
                                   comparison.decision == BenchmarkDecision::regression;
    if (record.record_class == RecordClass::synthetic_fixture) {
        comparison.confidence = Confidence::low;
        comparison.evidence = EvidenceLevel::mathematically_feasible;
    } else if (internal_or_independent && evidence_decision && both_repeatable &&
               comparison.difference_ci.valid && comparison.practical_significance) {
        comparison.confidence = Confidence::high;
        comparison.evidence = independent ? EvidenceLevel::release_eligible
                                          : EvidenceLevel::empirically_evaluated;
        if (!independent) comparison.notes.push_back("internal observation is not independently verified");
    } else if (internal_or_independent && comparison.decision != BenchmarkDecision::insufficient_data &&
               comparison.decision != BenchmarkDecision::not_comparable && comparison.difference_ci.valid) {
        comparison.confidence = Confidence::medium;
        comparison.evidence = EvidenceLevel::empirically_evaluated;
    } else {
        comparison.confidence = Confidence::low;
        comparison.evidence = RecordClass::synthetic_fixture == record.record_class
                                  ? EvidenceLevel::mathematically_feasible
                                  : EvidenceLevel::empirically_evaluated;
    }

    if (comparison.decision == BenchmarkDecision::improvement ||
        comparison.decision == BenchmarkDecision::regression) {
        if (independent) {
            if (is_release_eligible(record, comparison)) {
                comparison.evidence = EvidenceLevel::release_eligible;
            } else {
                comparison.evidence = EvidenceLevel::independently_validated;
            }
        }
    }

    for (const std::string& limitation : record.limitations) add_unique(&comparison.limitations, limitation);
    add_unique(&comparison.limitations,
               "t-based intervals assume approximately independent runs; autocorrelation and order effects are not modeled");
    add_unique(&comparison.limitations,
               "repeatability CV thresholds are configurable provisional defaults, not validated universal limits");
    if (policy.exclude_outliers && (!comparison.baseline.outlier_indices.empty() ||
                                    !comparison.candidate.outlier_indices.empty())) {
        add_unique(&comparison.notes, "outlier attempts were excluded according to policy");
    }
    return comparison;
}

bool is_release_eligible(const BenchmarkRecord& record,
                         const BenchmarkComparison& comparison) {
    if (record.record_class != RecordClass::independently_verified) return false;
    if (record.verification != Verification::verified_in_game) return false;
    if (record.second_check.empty()) return false;
    if (!comparison.comparable || !comparison.validation_errors.empty()) return false;
    if (comparison.decision != BenchmarkDecision::improvement &&
        comparison.decision != BenchmarkDecision::regression) {
        return false;
    }
    if (!comparison.practical_significance || !comparison.difference_ci.valid) return false;
    if (comparison.confidence != Confidence::high) return false;
    if (comparison.baseline_repeatability != RepeatabilityClass::repeatable ||
        comparison.candidate_repeatability != RepeatabilityClass::repeatable) {
        return false;
    }
    return true;
}

CalibrationDataset build_calibration_dataset(const std::vector<BenchmarkRecord>& records,
                                             const StatisticalPolicy& policy) {
    CalibrationDataset dataset;
    std::vector<std::string> versions;
    std::vector<std::string> protocols;
    std::string canonical = "calibration-dataset;";
    bool all_release_eligible = true;
    for (const BenchmarkRecord& record : records) {
        const BenchmarkComparison comparison = compare_benchmark_record(record, policy);
        const std::string id = record.benchmark_record_id.empty()
                                   ? make_benchmark_record_id(record)
                                   : record.benchmark_record_id;
        const bool eligible = record.record_class == RecordClass::independently_verified &&
                              record.verification == Verification::verified_in_game &&
                              !record.second_check.empty() &&
                              comparison.comparable && comparison.validation_errors.empty() &&
                              (comparison.decision == BenchmarkDecision::improvement ||
                               comparison.decision == BenchmarkDecision::regression) &&
                              comparison.practical_significance && comparison.difference_ci.valid;
        if (eligible) {
            dataset.included_benchmark_ids.push_back(id);
            add_unique(&versions, record.baseline_tune.algorithm_version);
            add_unique(&versions, record.candidate_tune.algorithm_version);
            add_unique(&protocols, record.protocol_id + "@" + record.environment.test_procedure_version);
            if (!is_release_eligible(record, comparison)) all_release_eligible = false;
        } else {
            dataset.excluded_benchmark_ids.push_back(id);
            std::string reason = "not independently verified";
            if (record.record_class == RecordClass::independently_verified) {
                reason = "comparison is not eligible: " + benchmark_decision_to_string(comparison.decision);
            } else if (record.record_class == RecordClass::synthetic_fixture) {
                reason = "synthetic fixture is never calibration evidence";
            } else if (record.record_class == RecordClass::community_observation) {
                reason = "community observation is not verified calibration evidence";
            } else if (record.record_class == RecordClass::unverified_user_submission) {
                reason = "unverified user submission is not calibration evidence";
            } else if (record.record_class == RecordClass::internal_observation) {
                reason = "internal observation requires independent verification";
            }
            add_unique(&dataset.exclusion_reasons, id + ": " + reason);
        }
    }
    std::sort(dataset.included_benchmark_ids.begin(), dataset.included_benchmark_ids.end());
    std::sort(dataset.excluded_benchmark_ids.begin(), dataset.excluded_benchmark_ids.end());
    std::sort(versions.begin(), versions.end());
    std::sort(protocols.begin(), protocols.end());
    dataset.algorithm_versions = versions;
    dataset.protocol_versions = protocols;
    for (const std::string& id : dataset.included_benchmark_ids) canonical += "include=" + id + ";";
    for (const std::string& version : versions) canonical += "algorithm=" + version + ";";
    for (const std::string& protocol : protocols) canonical += "protocol=" + protocol + ";";
    dataset.dataset_version = "cal-" + stable_hash_hex(canonical);
    dataset.release_eligible = !dataset.included_benchmark_ids.empty() && all_release_eligible;
    if (dataset.included_benchmark_ids.empty()) {
        dataset.limitations.push_back("no independently verified eligible benchmark records; calibration dataset is empty");
    } else if (!dataset.release_eligible) {
        dataset.limitations.push_back("included evidence is not fully release eligible; confidence, repeatability, or second checks are incomplete");
    } else {
        dataset.limitations.push_back("release eligibility still depends on held-out validation and documented limitations");
    }
    return dataset;
}

CalibrationApplyResult apply_calibration_profile(
    const TuneResult& base,
    const Vehicle& vehicle,
    const std::vector<std::string>& installed_upgrades,
    const CalibrationProfile& profile) {
    CalibrationApplyResult result;
    result.tune = base;
    const auto reject = [&result](const std::string& message) {
        result.applied = false;
        result.errors.push_back(message);
        return result;
    };
    if (profile.evidence_class != RecordClass::independently_verified ||
        profile.verification != Verification::verified_in_game ||
        profile.second_check.empty()) {
        return reject("calibration profile requires independently verified evidence and a second_check");
    }
    if (profile.profile_id.empty() || profile.algorithm_id.empty() ||
        profile.base_algorithm_version.empty() || profile.calibrated_algorithm_version.empty() ||
        profile.calibration_dataset_version.empty()) {
        return reject("calibration profile identity and version fields are required");
    }
    if (!contains(profile.applies_to_vehicle_ids, vehicle.vehicle_id) ||
        !contains(profile.applies_to_game_ids, base.game_id) ||
        vehicle.vehicle_id != base.vehicle_id) {
        return reject("calibration profile does not apply to this vehicle or game");
    }
    const std::vector<std::string> sorted_upgrades = sorted(installed_upgrades);
    bool upgrade_match = profile.applies_to_all_upgrade_configurations;
    if (!upgrade_match) {
        for (const std::vector<std::string>& candidate : profile.applies_to_upgrade_sets) {
            if (sorted(candidate) == sorted_upgrades) {
                upgrade_match = true;
                break;
            }
        }
    }
    if (!upgrade_match) {
        return reject("calibration profile does not cover this upgrade configuration");
    }
    if (profile.adjustments.empty()) return reject("calibration profile has no adjustments");

    std::vector<bool> seen(base.parameters.size(), false);
    for (const CalibrationAdjustment& adjustment : profile.adjustments) {
        if (adjustment.parameter_id.empty() || !finite(adjustment.delta) ||
            adjustment.evidence_benchmark_ids.empty()) {
            return reject("calibration adjustment requires a parameter, finite delta, and evidence ids");
        }
        bool found = false;
        for (std::size_t i = 0; i < base.parameters.size(); ++i) {
            const TuneParameter& p = base.parameters[i];
            if (p.parameter_id != adjustment.parameter_id) continue;
            found = true;
            if (seen[i]) return reject("calibration profile contains duplicate parameter: " + p.parameter_id);
            if (!adjustment.unit.empty() && adjustment.unit != p.unit) {
                return reject("calibration unit mismatch for parameter: " + p.parameter_id);
            }
            const double value = p.value + adjustment.delta;
            if (!finite(value)) return reject("calibrated value is not finite: " + p.parameter_id);
            seen[i] = true;
        }
        if (!found) return reject("calibration parameter not present in tune: " + adjustment.parameter_id);
    }

    for (std::size_t i = 0; i < base.parameters.size(); ++i) {
        if (!seen[i]) continue;
        const CalibrationAdjustment* adjustment = nullptr;
        for (const CalibrationAdjustment& candidate : profile.adjustments) {
            if (candidate.parameter_id == base.parameters[i].parameter_id) {
                adjustment = &candidate;
                break;
            }
        }
        if (!adjustment) continue;
        result.tune.parameters[i].value += adjustment->delta;
        result.tune.parameters[i].methodology +=
            " | calibrated by " + profile.profile_id + " using dataset " + profile.calibration_dataset_version;
        result.tune.parameters[i].assumptions.push_back(
            "calibration evidence: " + adjustment->evidence_benchmark_ids.front());
    }
    result.tune.algorithm_version = profile.calibrated_algorithm_version;
    result.tune.calculation_version = base.calculation_version + 1;
    result.tune.explanations.push_back(
        "Calibration profile " + profile.profile_id + " applied from dataset " +
        profile.calibration_dataset_version + "; base algorithm " +
        profile.base_algorithm_version + " preserved for comparison.");
    result.tune.known_limitations += " Calibrated values inherit documented dataset limitations.";
    result.applied = true;
    return result;
}

TuneRegressionReport compare_tune_results(const TuneResult& previous,
                                          const TuneResult& current,
                                          double tolerance) {
    TuneRegressionReport report;
    report.previous_fingerprint = stable_hash_hex(serialize_tune_result(previous));
    report.current_fingerprint = stable_hash_hex(serialize_tune_result(current));

    const auto find_parameter = [](const TuneResult& tune, const std::string& id) -> const TuneParameter* {
        for (const TuneParameter& p : tune.parameters) {
            if (p.parameter_id == id) return &p;
        }
        return nullptr;
    };
    std::vector<std::string> ids;
    for (const TuneParameter& p : previous.parameters) add_unique(&ids, p.parameter_id);
    for (const TuneParameter& p : current.parameters) add_unique(&ids, p.parameter_id);
    std::sort(ids.begin(), ids.end());
    for (const std::string& id : ids) {
        const TuneParameter* before = find_parameter(previous, id);
        const TuneParameter* after = find_parameter(current, id);
        TuneParameterChange change;
        change.parameter_id = id;
        change.present_before = before != nullptr;
        change.present_after = after != nullptr;
        if (before) change.before = before->value;
        if (after) change.after = after->value;
        change.delta = change.after - change.before;
        const bool changed_value = before && after && std::fabs(change.delta) > tolerance;
        const bool changed_presence = change.present_before != change.present_after;
        if (changed_value || changed_presence) report.parameter_changes.push_back(change);
        if (before && after) {
            // Support enumerates best-to-worst: full, partial, estimated, unsupported.
            if (static_cast<int>(after->support) > static_cast<int>(before->support)) {
                add_unique(&report.support_changes, id);
                report.regression_detected = true;
            }
            if (static_cast<int>(after->confidence) < static_cast<int>(before->confidence)) {
                add_unique(&report.confidence_changes, id);
                report.regression_detected = true;
            }
        } else if (changed_presence) {
            report.regression_detected = true;
        }
    }
    std::vector<std::string> previous_missing = previous.missing_inputs;
    std::vector<std::string> current_missing = current.missing_inputs;
    std::sort(previous_missing.begin(), previous_missing.end());
    std::sort(current_missing.begin(), current_missing.end());
    for (const std::string& missing : current_missing) {
        if (!contains(previous_missing, missing)) {
            report.missing_input_changes.push_back("added_missing:" + missing);
            report.regression_detected = true;
        }
    }
    for (const std::string& missing : previous_missing) {
        if (!contains(current_missing, missing)) {
            report.missing_input_changes.push_back("resolved_missing:" + missing);
        }
    }
    std::vector<ConstraintViolation> current_violations = current.violations;
    if (current_violations.empty()) {
        for (const TuneParameter& p : current.parameters) {
            if (!finite(p.value) && p.support != Support::unsupported) {
                ConstraintViolation violation;
                violation.parameter_id = p.parameter_id;
                violation.reason = "non-finite value";
                violation.attempted_value = p.value;
                current_violations.push_back(violation);
            }
        }
    }
    report.new_violations = current_violations;
    if (!current_violations.empty()) report.regression_detected = true;
    if (!report.parameter_changes.empty()) {
        report.notes.push_back("tune parameters changed; check constraint and benchmark evidence before release");
    }
    if (previous.algorithm_version != current.algorithm_version) {
        report.notes.push_back("algorithm version changed: " + previous.algorithm_version + " -> " +
                               current.algorithm_version + "; stored evidence requires manual re-test");
    }
    return report;
}

std::string serialize_benchmark_report(const BenchmarkRecord& record,
                                       const BenchmarkComparison& comparison) {
    std::ostringstream out;
    out.imbue(std::locale::classic());
    out << "{\n";
    out << "  \"record_type\": \"benchmark_report\",\n";
    out << "  \"benchmark_record_id\": ";
    append_string(out, record.benchmark_record_id);
    out << ",\n  \"protocol_id\": ";
    append_string(out, record.protocol_id);
    out << ",\n  \"discipline\": ";
    append_string(out, benchmark_discipline_to_string(record.discipline));
    out << ",\n  \"record_class\": ";
    append_string(out, record_class_to_string(record.record_class));
    out << ",\n  \"verification_status\": ";
    append_string(out, verification_to_string(record.verification));
    out << ",\n  \"revision\": " << record.revision;
    out << ",\n  \"source_id\": ";
    append_string(out, record.source_id);
    out << ",\n  \"source_date\": ";
    append_string(out, record.source_date);
    out << ",\n  \"recorded_by\": ";
    append_string(out, record.recorded_by);
    out << ",\n  \"second_check\": ";
    if (record.second_check.empty()) out << "null"; else append_string(out, record.second_check);
    out << ",\n  \"game\": {\"game_id\": ";
    append_string(out, record.baseline_configuration.game_id);
    out << ", \"game_version\": ";
    append_string(out, record.environment.game_version);
    out << "},\n  \"vehicle\": {\"vehicle_id\": ";
    append_string(out, record.baseline_configuration.vehicle_id);
    out << ", \"installed_upgrades\": ";
    append_string_array(out, sorted(record.baseline_configuration.installed_upgrades));
    out << ", \"vehicle_configuration_hash\": ";
    append_string(out, record.baseline_configuration.vehicle_configuration_hash);
    out << "},\n  \"environment\": {\"track_or_location\": ";
    append_string(out, record.environment.track_or_location);
    out << ", \"route_or_corner\": ";
    append_string(out, record.environment.route_or_corner);
    out << ", \"weather\": ";
    append_string(out, record.environment.weather);
    out << ", \"surface\": ";
    append_string(out, record.environment.surface);
    out << ", \"driving_assists\": ";
    append_string(out, record.environment.driving_assists);
    out << ", \"controller_configuration\": ";
    append_string(out, record.environment.controller_configuration);
    out << ", \"driver_id\": ";
    append_string(out, record.environment.driver_id);
    out << ", \"measurement_source\": ";
    append_string(out, record.environment.measurement_source);
    out << ", \"test_procedure_version\": ";
    append_string(out, record.environment.test_procedure_version);
    out << "},\n  \"primary_metric\": ";
    append_metric_spec(out, record.primary_metric);
    out << ",\n  \"baseline_tune\": ";
    append_tune_snapshot(out, record.baseline_tune);
    out << ",\n  \"candidate_tune\": ";
    append_tune_snapshot(out, record.candidate_tune);
    out << ",\n  \"baseline_attempts\": ";
    append_attempts(out, record.baseline_attempts);
    out << ",\n  \"candidate_attempts\": ";
    append_attempts(out, record.candidate_attempts);
    out << ",\n  \"analysis\": {\n";
    out << "    \"comparable\": ";
    append_bool(out, comparison.comparable);
    out << ",\n    \"configuration_mismatches\": ";
    append_string_array(out, comparison.configuration_mismatches);
    out << ",\n    \"environment_mismatches\": ";
    append_string_array(out, comparison.environment_mismatches);
    out << ",\n    \"validation_errors\": ";
    append_string_array(out, comparison.validation_errors);
    out << ",\n    \"baseline\": ";
    append_stats(out, comparison.baseline);
    out << ",\n    \"candidate\": ";
    append_stats(out, comparison.candidate);
    out << ",\n    \"delta\": ";
    append_number(out, comparison.delta);
    out << ",\n    \"percent_change\": ";
    if (comparison.percent_change_valid) append_number(out, comparison.percent_change);
    else out << "null";
    out << ",\n    \"baseline_mean_ci\": ";
    append_ci(out, comparison.baseline_mean_ci);
    out << ",\n    \"candidate_ci\": ";
    append_ci(out, comparison.candidate_mean_ci);
    out << ",\n    \"difference_ci\": ";
    append_ci(out, comparison.difference_ci);
    out << ",\n    \"baseline_repeatability\": ";
    append_string(out, repeatability_to_string(comparison.baseline_repeatability));
    out << ",\n    \"candidate_repeatability\": ";
    append_string(out, repeatability_to_string(comparison.candidate_repeatability));
    out << ",\n    \"practical_threshold_configured\": ";
    append_bool(out, comparison.practical_threshold_configured);
    out << ",\n    \"practical_significance\": ";
    append_bool(out, comparison.practical_significance);
    out << ",\n    \"decision\": ";
    append_string(out, benchmark_decision_to_string(comparison.decision));
    out << ",\n    \"evidence\": ";
    append_string(out, evidence_level_to_string(comparison.evidence));
    out << ",\n    \"confidence\": ";
    append_string(out, comparison.confidence == Confidence::high ? "high" :
                           (comparison.confidence == Confidence::medium ? "medium" : "low"));
    out << ",\n    \"notes\": ";
    append_string_array(out, comparison.notes);
    out << ",\n    \"limitations\": ";
    append_string_array(out, comparison.limitations);
    out << "\n  },\n  \"limitations\": ";
    append_string_array(out, record.limitations);
    out << "\n}\n";
    return out.str();
}

std::string serialize_calibration_dataset(const CalibrationDataset& dataset) {
    std::ostringstream out;
    out.imbue(std::locale::classic());
    out << "{\n  \"record_type\": \"calibration_dataset\",\n  \"dataset_version\": ";
    append_string(out, dataset.dataset_version);
    out << ",\n  \"release_eligible\": ";
    append_bool(out, dataset.release_eligible);
    out << ",\n  \"included_benchmark_ids\": ";
    append_string_array(out, dataset.included_benchmark_ids);
    out << ",\n  \"excluded_benchmark_ids\": ";
    append_string_array(out, dataset.excluded_benchmark_ids);
    out << ",\n  \"exclusion_reasons\": ";
    append_string_array(out, dataset.exclusion_reasons);
    out << ",\n  \"algorithm_versions\": ";
    append_string_array(out, dataset.algorithm_versions);
    out << ",\n  \"protocol_versions\": ";
    append_string_array(out, dataset.protocol_versions);
    out << ",\n  \"limitations\": ";
    append_string_array(out, dataset.limitations);
    out << "\n}\n";
    return out.str();
}

std::string serialize_tune_regression_report(const TuneRegressionReport& report) {
    std::ostringstream out;
    out.imbue(std::locale::classic());
    out << "{\n  \"record_type\": \"tune_regression_report\",\n  \"previous_fingerprint\": ";
    append_string(out, report.previous_fingerprint);
    out << ",\n  \"current_fingerprint\": ";
    append_string(out, report.current_fingerprint);
    out << ",\n  \"regression_detected\": ";
    append_bool(out, report.regression_detected);
    out << ",\n  \"parameter_changes\": [";
    for (std::size_t i = 0; i < report.parameter_changes.size(); ++i) {
        if (i) out << ", ";
        const TuneParameterChange& c = report.parameter_changes[i];
        out << "{\"parameter_id\": ";
        append_string(out, c.parameter_id);
        out << ", \"present_before\": ";
        append_bool(out, c.present_before);
        out << ", \"present_after\": ";
        append_bool(out, c.present_after);
        out << ", \"before\": ";
        append_number(out, c.before);
        out << ", \"after\": ";
        append_number(out, c.after);
        out << ", \"delta\": ";
        append_number(out, c.delta);
        out << '}';
    }
    out << "],\n  \"support_changes\": ";
    append_string_array(out, report.support_changes);
    out << ",\n  \"confidence_changes\": ";
    append_string_array(out, report.confidence_changes);
    out << ",\n  \"missing_input_changes\": ";
    append_string_array(out, report.missing_input_changes);
    out << ",\n  \"new_violations\": " << report.new_violations.size();
    out << ",\n  \"notes\": ";
    append_string_array(out, report.notes);
    out << "\n}\n";
    return out.str();
}

}  // namespace vectrune
