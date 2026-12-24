#include "vectrune/catalog.hpp"

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <iomanip>
#include <limits>
#include <locale>
#include <sstream>
#include <utility>

namespace vectrune {
namespace {

bool contains(const std::vector<std::string>& values, const std::string& value) {
    return std::find(values.begin(), values.end(), value) != values.end();
}
void add_unique(std::vector<std::string>* values, const std::string& value) {
    if (!contains(*values, value)) values->push_back(value);
}
const Vehicle* find_vehicle(const Catalog& catalog, const std::string& id) {
    for (const Vehicle& v : catalog.vehicles) if (v.vehicle_id == id) return &v;
    return nullptr;
}
const Upgrade* find_upgrade(const Catalog& catalog, const std::string& id) {
    for (const Upgrade& u : catalog.upgrades) if (u.upgrade_id == id) return &u;
    return nullptr;
}
bool compatibility_matches(Compatibility c, const std::string& id,
                           const std::vector<std::string>& ids) {
    return c == Compatibility::all_vehicles ||
           (c == Compatibility::selected_vehicles && contains(ids, id));
}
bool field_known(const Field<double>& f) {
    return f.present && f.verification != Verification::unknown && std::isfinite(f.value);
}
bool field_known(const Field<std::string>& f) {
    return f.present && !f.value.empty() && f.verification != Verification::unknown;
}
bool field_known(const Field<int>& f) {
    return f.present && f.verification != Verification::unknown;
}
bool verification_estimated(Verification v) {
    return v != Verification::verified_in_game && v != Verification::verified_official;
}
template <typename T> bool field_estimated(const Field<T>& f) {
    return verification_estimated(f.verification) || f.confidence != Confidence::high;
}
// Legacy source classifications are not ordered by enum ordinal.
// If either contributor is unverified, the derived field is unverified.
Verification combine_verification(Verification a, Verification b) {
    if (a == Verification::unknown || b == Verification::unknown) return Verification::unknown;
    if (a == Verification::estimate || b == Verification::estimate) return Verification::estimate;
    if (a == Verification::community_unverified || b == Verification::community_unverified)
        return Verification::community_unverified;
    if (a == Verification::licensed_unverified || b == Verification::licensed_unverified)
        return Verification::licensed_unverified;
    if (a == Verification::observed_unchecked || b == Verification::observed_unchecked)
        return Verification::observed_unchecked;
    return a == b ? a : Verification::observed_unchecked;
}
Confidence combine_confidence(Confidence a, Confidence b) {
    return static_cast<int>(a) < static_cast<int>(b) ? a : b;
}
struct InputState { std::string name; bool present = false; bool estimated = false; };
template <typename T> InputState state(const std::string& name, const Field<T>& f) {
    return {name, field_known(f), field_estimated(f)};
}
InputState state(const std::string& name, bool present, bool estimated = false) {
    return {name, present, estimated};
}
bool curve_known(const std::vector<CurvePoint>& curve) {
    if (curve.empty()) return false;
    for (const auto& p : curve) if (!field_known(p.value) || !std::isfinite(p.rpm)) return false;
    return true;
}
bool curve_estimated(const std::vector<CurvePoint>& curve) {
    for (const auto& p : curve) if (field_estimated(p.value)) return true;
    return false;
}
bool curve_covers(const std::vector<CurvePoint>& curve, double rpm) {
    if (!curve_known(curve) || !std::isfinite(rpm)) return false;
    double lo = curve.front().rpm, hi = lo;
    for (const auto& p : curve) { lo = std::min(lo, p.rpm); hi = std::max(hi, p.rpm); }
    return rpm >= lo && rpm <= hi;
}
bool ratios_known(const Vehicle& v) {
    if (!field_known(v.gear_count) || v.gear_count.value <= 0 ||
        v.gear_ratios.size() != static_cast<std::size_t>(v.gear_count.value)) return false;
    for (const auto& ratio : v.gear_ratios)
        if (!field_known(ratio) || ratio.value <= 0.0) return false;
    return true;
}
bool ratios_estimated(const Vehicle& v) {
    for (const auto& ratio : v.gear_ratios) if (field_estimated(ratio)) return true;
    return false;
}
CalculationAssessment assess(const std::string& name, const std::vector<InputState>& inputs) {
    CalculationAssessment result;
    result.calculation = name;
    std::size_t present_count = 0;
    bool estimated = false;
    for (const auto& input : inputs) {
        if (input.present) ++present_count;
        else add_unique(&result.missing_fields, input.name);
        estimated = estimated || input.estimated;
    }
    if (!result.missing_fields.empty()) {
        result.support = present_count == 0 ? Support::unsupported : Support::partial;
        result.explanation = "missing required inputs:";
        for (const auto& field : result.missing_fields) result.explanation += " " + field;
    } else if (estimated) {
        result.support = Support::estimated;
        result.explanation = "all required inputs are present, but at least one is estimated or unverified";
    } else {
        result.support = Support::full;
        result.explanation = "all required inputs carry verified legacy labels; provenance not assessed";
    }
    return result;
}
Support worst_support(Support a, Support b) {
    if (a == Support::unsupported || b == Support::unsupported) return Support::unsupported;
    if (a == Support::partial || b == Support::partial) return Support::partial;
    if (a == Support::estimated || b == Support::estimated) return Support::estimated;
    return Support::full;
}
void apply_additive_effect(Field<double>* target, const Field<double>& effect,
                           std::vector<std::string>* unknown, const std::string& id,
                           const std::string& name) {
    if (!field_known(effect)) {
        target->verification = Verification::unknown;
        target->confidence = Confidence::low;
        add_unique(unknown, id + ":" + name);
        return;
    }
    if (!field_known(*target)) {
        add_unique(unknown, id + ":" + name + ":derived-base-missing");
        return;
    }
    const double sum = target->value + effect.value;
    if (!std::isfinite(sum) || ((name == "weight_kg" || name == "power_w" ||
                                 name == "torque_nm") && sum <= 0.0)) {
        target->verification = Verification::unknown;
        target->confidence = Confidence::low;
        add_unique(unknown, id + ":" + name + ":invalid-derived-value");
        return;
    }
    const Verification combined = combine_verification(target->verification, effect.verification);
    const Confidence confidence = combine_confidence(target->confidence, effect.confidence);
    target->value = sum;
    target->verification = combined;
    target->confidence = confidence;
}
// Avoid rounding outside representable int range; calculate in long double.
bool checked_pi_add(int base, double effect, int* output) {
    if (!std::isfinite(effect)) return false;
    const long double rounded = std::round(static_cast<long double>(effect));
    const long double result = static_cast<long double>(base) + rounded;
    if (result < static_cast<long double>(std::numeric_limits<int>::min()) ||
        result > static_cast<long double>(std::numeric_limits<int>::max())) return false;
    *output = static_cast<int>(result);
    return true;
}
template <typename T> void append_field(std::ostringstream*, const std::string&, const Field<T>&);
template <> void append_field<double>(std::ostringstream* out, const std::string& name,
                                      const Field<double>& f) {
    *out << name << ':' << f.present << ':' << static_cast<int>(f.verification) << ':'
         << std::setprecision(17) << f.value << ';';
}
template <> void append_field<std::string>(std::ostringstream* out, const std::string& name,
                                           const Field<std::string>& f) {
    *out << name << ':' << f.present << ':' << static_cast<int>(f.verification) << ':' << f.value << ';';
}
template <> void append_field<int>(std::ostringstream* out, const std::string& name,
                                   const Field<int>& f) {
    *out << name << ':' << f.present << ':' << static_cast<int>(f.verification) << ':' << f.value << ';';
}
std::string hash_bytes(const std::string& bytes) {
    std::uint64_t hash = 1469598103934665603ULL;
    for (unsigned char byte : bytes) { hash ^= byte; hash *= 1099511628211ULL; }
    std::ostringstream out;
    out << std::hex << std::setfill('0') << std::setw(16) << hash;
    return out.str();
}
} // namespace

Engine::Engine(Catalog catalog, std::string engine_version)
    : catalog_(std::move(catalog)), engine_version_(std::move(engine_version)) {}

bool Engine::validate_configuration(const std::string& vehicle_id,
                                    const std::vector<std::string>& selected_upgrades,
                                    std::vector<std::string>* errors) const {
    std::vector<std::string> local_errors;
    std::vector<std::string>* out = errors ? errors : &local_errors;
    out->clear();
    const Vehicle* vehicle = find_vehicle(catalog_, vehicle_id);
    if (!vehicle) { out->push_back("unknown vehicle: " + vehicle_id); return false; }
    std::vector<std::string> selected = selected_upgrades;
    std::sort(selected.begin(), selected.end());
    if (std::adjacent_find(selected.begin(), selected.end()) != selected.end())
        out->push_back("duplicate upgrade selected");
    for (const auto& id : selected) {
        const Upgrade* upgrade = find_upgrade(catalog_, id);
        if (!upgrade) { out->push_back("unknown upgrade: " + id); continue; }
        if (upgrade->game_id != vehicle->game_id)
            out->push_back("game mismatch for upgrade: " + id);
        if (upgrade->compatibility == Compatibility::unknown)
            out->push_back("compatibility unknown for upgrade: " + id);
        else if (!compatibility_matches(upgrade->compatibility, vehicle_id,
                                         upgrade->compatible_vehicle_ids))
            out->push_back("vehicle incompatible with upgrade: " + id);
        if (!vehicle->available_upgrade_ids.empty() && !contains(vehicle->available_upgrade_ids, id))
            out->push_back("upgrade not listed for vehicle: " + id);
        for (const auto& dependency : upgrade->dependencies) {
            if (!contains(selected, dependency))
                out->push_back("missing dependency " + dependency + " for upgrade: " + id);
            if (!find_upgrade(catalog_, dependency))
                out->push_back("unknown dependency " + dependency + " for upgrade: " + id);
        }
        for (const auto& conflict : upgrade->conflicts) {
            if (!find_upgrade(catalog_, conflict))
                out->push_back("unknown conflict " + conflict + " for upgrade: " + id);
            if (contains(selected, conflict))
                out->push_back("conflicting upgrades: " + id + " and " + conflict);
        }
        for (const auto& requirement : upgrade->unlock_requirements) {
            const std::string prefix = "upgrade:";
            if (requirement.compare(0, prefix.size(), prefix) == 0) {
                const std::string required = requirement.substr(prefix.size());
                if (!contains(selected, required))
                    out->push_back("missing unlock requirement " + required + " for upgrade: " + id);
            } else out->push_back("unrecognized unlock requirement for upgrade " + id + ": " + requirement);
        }
    }
    return out->empty();
}

ConfigurationSnapshot Engine::resolve_configuration(const std::string& vehicle_id,
                                                     const std::vector<std::string>& selected_upgrades) const {
    ConfigurationSnapshot snapshot;
    snapshot.engine_version = engine_version_;
    snapshot.dataset_version = catalog_.dataset_version;
    snapshot.vehicle_id = vehicle_id;
    const Vehicle* vehicle = find_vehicle(catalog_, vehicle_id);
    if (!vehicle) { snapshot.errors.push_back("unknown vehicle: " + vehicle_id); return snapshot; }
    snapshot.original = *vehicle;
    snapshot.derived = *vehicle;
    snapshot.game_id = vehicle->game_id;
    snapshot.installed_upgrades = selected_upgrades;
    std::sort(snapshot.installed_upgrades.begin(), snapshot.installed_upgrades.end());
    if (!validate_configuration(vehicle_id, selected_upgrades, &snapshot.errors)) return snapshot;
    snapshot.valid = true;
    for (const auto& id : snapshot.installed_upgrades) {
        const Upgrade* upgrade = find_upgrade(catalog_, id);
        if (!upgrade) continue;
        apply_additive_effect(&snapshot.derived.power_w, upgrade->effects.power_w,
                              &snapshot.unknown_upgrade_effects, id, "power_w");
        apply_additive_effect(&snapshot.derived.torque_nm, upgrade->effects.torque_nm,
                              &snapshot.unknown_upgrade_effects, id, "torque_nm");
        apply_additive_effect(&snapshot.derived.weight_kg, upgrade->effects.weight_kg,
                              &snapshot.unknown_upgrade_effects, id, "weight_kg");
        int adjusted_pi = 0;
        if (field_known(upgrade->effects.performance_index) &&
            checked_pi_add(snapshot.derived.performance_index,
                           upgrade->effects.performance_index.value, &adjusted_pi)) {
            snapshot.derived.performance_index = adjusted_pi;
        } else {
            add_unique(&snapshot.unknown_upgrade_effects, id + ":performance_index");
            add_unique(&snapshot.missing_required_data, "derived:performance_index");
        }
        if (field_known(upgrade->effects.drivetrain)) {
            const Verification combined = combine_verification(snapshot.derived.drivetrain.verification,
                                                               upgrade->effects.drivetrain.verification);
            const Confidence confidence = combine_confidence(snapshot.derived.drivetrain.confidence,
                                                              upgrade->effects.drivetrain.confidence);
            snapshot.derived.drivetrain = upgrade->effects.drivetrain;
            snapshot.derived.drivetrain.verification = combined;
            snapshot.derived.drivetrain.confidence = confidence;
        } else {
            snapshot.derived.drivetrain.verification = Verification::unknown;
            snapshot.derived.drivetrain.confidence = Confidence::low;
            add_unique(&snapshot.unknown_upgrade_effects, id + ":drivetrain");
        }
        for (const auto& parameter : upgrade->effects.tuning_parameter_changes)
            add_unique(&snapshot.missing_required_data, "upgrade-effect:" + id + ":" + parameter);
        for (const auto& range : upgrade->effects.tuning_range_changes)
            add_unique(&snapshot.missing_required_data, "upgrade-range-effect:" + id + ":" + range);
    }
    for (const auto& parameter : catalog_.parameters) {
        if (parameter.game_id != snapshot.game_id) continue;
        if (!compatibility_matches(parameter.compatibility, vehicle_id, parameter.compatible_vehicle_ids)) {
            if (parameter.compatibility == Compatibility::unknown)
                add_unique(&snapshot.missing_required_data, "parameter-compatibility:" + parameter.parameter_id);
            continue;
        }
        bool available = true;
        for (const auto& required : parameter.required_upgrades)
            if (!contains(snapshot.installed_upgrades, required)) { available = false; break; }
        if (available) snapshot.available_parameters.push_back(parameter);
    }
    std::sort(snapshot.available_parameters.begin(), snapshot.available_parameters.end(),
              [](const ParameterRange& a, const ParameterRange& b) { return a.parameter_id < b.parameter_id; });
    snapshot.calculations = assess_calculations(snapshot);
    snapshot.support = Support::full;
    for (const auto& calculation : snapshot.calculations) {
        for (const auto& field : calculation.missing_fields)
            add_unique(&snapshot.missing_required_data, calculation.calculation + ":" + field);
        snapshot.support = worst_support(snapshot.support, calculation.support);
    }
    if (snapshot.calculations.empty()) snapshot.support = Support::unsupported;
    snapshot.configuration_hash = configuration_hash(snapshot);
    return snapshot;
}

std::vector<CalculationAssessment> Engine::assess_calculations(const ConfigurationSnapshot& snapshot) {
    const Vehicle& v = snapshot.derived;
    std::vector<CalculationAssessment> results;
    results.push_back(assess("tires", {
        state("weight_kg", v.weight_kg), state("front_weight_pct", v.front_weight_pct),
        state("drivetrain", v.drivetrain), state("front_tire_size", v.front_tire_size),
        state("rear_tire_size", v.rear_tire_size), state("front_tire_compound", v.front_tire_compound),
        state("rear_tire_compound", v.rear_tire_compound)}));
    results.push_back(assess("gearing", {
        state("power_curve", curve_covers(v.power_curve, v.redline_rpm.value), curve_estimated(v.power_curve)),
        state("torque_curve", curve_covers(v.torque_curve, v.redline_rpm.value), curve_estimated(v.torque_curve)),
        state("redline_rpm", v.redline_rpm), state("gear_count", v.gear_count),
        state("gear_ratios", ratios_known(v), ratios_estimated(v)),
        state("final_drive_ratio", v.final_drive_ratio), state("tire_diameter_m", v.tire_diameter_m),
        state("weight_kg", v.weight_kg)}));
    results.push_back(assess("springs", {state("weight_kg", v.weight_kg),
        state("front_weight_pct", v.front_weight_pct), state("suspension", v.suspension)}));
    results.push_back(assess("damping", {state("weight_kg", v.weight_kg),
        state("front_weight_pct", v.front_weight_pct), state("suspension", v.suspension)}));
    results.push_back(assess("alignment", {state("front_tire_size", v.front_tire_size),
        state("rear_tire_size", v.rear_tire_size), state("suspension", v.suspension)}));
    results.push_back(assess("anti_roll_bars", {state("front_weight_pct", v.front_weight_pct),
        state("suspension", v.suspension), state("drivetrain", v.drivetrain)}));
    results.push_back(assess("aero", {state("aero", v.aero),
        state("front_weight_pct", v.front_weight_pct)}));
    results.push_back(assess("brakes", {state("weight_kg", v.weight_kg),
        state("front_weight_pct", v.front_weight_pct), state("drivetrain", v.drivetrain),
        state("brakes", v.brakes)}));
    results.push_back(assess("differential", {state("drivetrain", v.drivetrain),
        state("differential", v.differential)}));
    return results;
}

std::string Engine::configuration_serialization(const ConfigurationSnapshot& snapshot) {
    std::ostringstream out;
    out.imbue(std::locale::classic());
    out << "engine=" << snapshot.engine_version << ';' << "dataset=" << snapshot.dataset_version << ';'
        << "vehicle=" << snapshot.vehicle_id << ';' << "game=" << snapshot.game_id << ';';
    for (const auto& id : snapshot.installed_upgrades) out << "upgrade=" << id << ';';
    const Vehicle& v = snapshot.derived;
    append_field(&out, "weight_kg", v.weight_kg);
    append_field(&out, "front_weight_pct", v.front_weight_pct);
    append_field(&out, "power_w", v.power_w);
    append_field(&out, "torque_nm", v.torque_nm);
    append_field(&out, "displacement_l", v.displacement_l);
    append_field(&out, "engine_type", v.engine_type);
    append_field(&out, "aspiration", v.aspiration);
    append_field(&out, "wheelbase_m", v.wheelbase_m);
    append_field(&out, "front_track_m", v.front_track_m);
    append_field(&out, "rear_track_m", v.rear_track_m);
    append_field(&out, "tire_diameter_m", v.tire_diameter_m);
    append_field(&out, "redline_rpm", v.redline_rpm);
    append_field(&out, "final_drive_ratio", v.final_drive_ratio);
    append_field(&out, "front_tire_size", v.front_tire_size);
    append_field(&out, "rear_tire_size", v.rear_tire_size);
    append_field(&out, "front_tire_compound", v.front_tire_compound);
    append_field(&out, "rear_tire_compound", v.rear_tire_compound);
    append_field(&out, "gear_count", v.gear_count);
    for (std::size_t i = 0; i < v.gear_ratios.size(); ++i)
        append_field(&out, "gear_ratio_" + std::to_string(i), v.gear_ratios[i]);
    append_field(&out, "gearbox", v.gearbox);
    append_field(&out, "differential", v.differential);
    append_field(&out, "suspension", v.suspension);
    append_field(&out, "brakes", v.brakes);
    append_field(&out, "aero", v.aero);
    append_field(&out, "drivetrain", v.drivetrain);
    out << "pi=" << v.performance_index << ';';
    std::vector<std::string> unknown = snapshot.unknown_upgrade_effects;
    std::sort(unknown.begin(), unknown.end());
    for (const auto& effect : unknown) out << "unknown_effect=" << effect << ';';
    std::vector<std::string> missing = snapshot.missing_required_data;
    std::sort(missing.begin(), missing.end());
    for (const auto& field : missing) out << "missing=" << field << ';';
    std::vector<const ParameterRange*> parameters;
    for (const auto& parameter : snapshot.available_parameters) parameters.push_back(&parameter);
    std::sort(parameters.begin(), parameters.end(), [](const ParameterRange* a, const ParameterRange* b) {
        return a->parameter_id < b->parameter_id;
    });
    for (const auto* parameter : parameters)
        out << "parameter=" << parameter->parameter_id << ':' << parameter->range_known << ':'
            << std::setprecision(17) << parameter->minimum << ':' << parameter->maximum << ':'
            << parameter->step << ':' << parameter->default_known << ':' << parameter->default_value << ';';
    return out.str();
}
std::string Engine::configuration_hash(const ConfigurationSnapshot& snapshot) {
    return hash_bytes(configuration_serialization(snapshot));
}
} // namespace vectrune
