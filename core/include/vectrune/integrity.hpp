#ifndef VECTRUNE_INTEGRITY_HPP
#define VECTRUNE_INTEGRITY_HPP

#include "vectrune/catalog.hpp"
#include "vectrune/provenance.hpp"
#include <cmath>
#include <set>
#include <string>
#include <vector>

namespace vectrune {

enum class IntegritySeverity { error, warning, low_confidence };
struct IntegrityIssue {
    IntegritySeverity severity;
    std::string code;
    std::string path;
};
struct IntegrityReport {
    std::vector<IntegrityIssue> issues;
    bool structurally_valid() const {
        for (const auto& issue : issues)
            if (issue.severity == IntegritySeverity::error) return false;
        return true;
    }
    bool production_ready() const {
        if (!structurally_valid()) return false;
        for (const auto& issue : issues)
            if (issue.severity == IntegritySeverity::low_confidence) return false;
        return true;
    }
};
inline bool valid_retrieval_date(const std::string& s) {
    if (s.size() != 10 || s[4] != '-' || s[7] != '-') return false;
    for (std::size_t i = 0; i < s.size(); ++i)
        if (i != 4 && i != 7 && (s[i] < '0' || s[i] > '9')) return false;
    const int y = std::stoi(s.substr(0, 4));
    const int m = std::stoi(s.substr(5, 2));
    const int d = std::stoi(s.substr(8, 2));
    if (y < 2000 || m < 1 || m > 12 || d < 1) return false;
    const int days[] = {31, 28 + ((y % 4 == 0 && y % 100 != 0) || y % 400 == 0),
                        31, 30, 31, 30, 31, 31, 30, 31, 30, 31};
    return d <= days[m - 1];
}
inline IntegrityReport validate_vehicle_evidence(const Vehicle& vehicle,
                                                  const VehicleEvidence& evidence) {
    IntegrityReport result;
    const auto add = [&](IntegritySeverity severity, const std::string& code,
                         const std::string& path) {
        result.issues.push_back({severity, code, path});
    };
    if (vehicle.vehicle_id.empty() || vehicle.game_id.empty() || vehicle.make.empty() ||
        vehicle.model.empty() || vehicle.model_year <= 0)
        add(IntegritySeverity::error, "missing_identity", "vehicle");
    if (vehicle.vehicle_id != evidence.vehicle_id)
        add(IntegritySeverity::error, "identity_mismatch", "evidence.vehicle_id");
    if (evidence.game_version.empty())
        add(IntegritySeverity::error, "missing_game_version", "evidence.game_version");
    if (evidence.schema_version != 1)
        add(IntegritySeverity::error, "unsupported_schema", "evidence.schema_version");
    if (vehicle.drivetrain.present && vehicle.drivetrain.value != "FWD" &&
        vehicle.drivetrain.value != "RWD" && vehicle.drivetrain.value != "AWD")
        add(IntegritySeverity::error, "invalid_drivetrain", "drivetrain");
    const auto positive = [&](const Field<double>& field, const std::string& name) {
        if (field.present && (!std::isfinite(field.value) || field.value <= 0.0))
            add(IntegritySeverity::error, "invalid_numeric", name);
    };
    positive(vehicle.weight_kg, "weight_kg");
    positive(vehicle.power_w, "power_w");
    positive(vehicle.torque_nm, "torque_nm");
    positive(vehicle.wheelbase_m, "wheelbase_m");
    positive(vehicle.tire_diameter_m, "tire_diameter_m");
    positive(vehicle.final_drive_ratio, "final_drive_ratio");
    positive(vehicle.redline_rpm, "redline_rpm");
    if (vehicle.front_weight_pct.present &&
        (!std::isfinite(vehicle.front_weight_pct.value) ||
         vehicle.front_weight_pct.value < 0.0 || vehicle.front_weight_pct.value > 100.0))
        add(IntegritySeverity::error, "invalid_percentage", "front_weight_pct");
    if (vehicle.gear_count.present && (vehicle.gear_count.value < 1 ||
        static_cast<std::size_t>(vehicle.gear_count.value) != vehicle.gear_ratios.size()))
        add(IntegritySeverity::error, "gear_count_mismatch", "gear_ratios");
    for (std::size_t i = 0; i < vehicle.gear_ratios.size(); ++i)
        positive(vehicle.gear_ratios[i], "gear_ratios." + std::to_string(i));

    // A field's source must describe the actual field and canonical storage unit.
    std::set<std::string> required;
    const auto require = [&](bool present, const std::string& name) {
        if (present) required.insert(name);
    };
    require(vehicle.drivetrain.present, "drivetrain");
    require(vehicle.weight_kg.present, "weight_kg");
    require(vehicle.front_weight_pct.present, "front_weight_pct");
    require(vehicle.power_w.present, "power_w");
    require(vehicle.torque_nm.present, "torque_nm");
    require(vehicle.displacement_l.present, "displacement_l");
    require(vehicle.engine_type.present, "engine_type");
    require(vehicle.aspiration.present, "aspiration");
    require(vehicle.wheelbase_m.present, "wheelbase_m");
    require(vehicle.front_track_m.present, "front_track_m");
    require(vehicle.rear_track_m.present, "rear_track_m");
    require(vehicle.tire_diameter_m.present, "tire_diameter_m");
    require(vehicle.redline_rpm.present, "redline_rpm");
    require(vehicle.final_drive_ratio.present, "final_drive_ratio");
    require(vehicle.front_tire_size.present, "front_tire_size");
    require(vehicle.rear_tire_size.present, "rear_tire_size");
    require(vehicle.front_tire_compound.present, "front_tire_compound");
    require(vehicle.rear_tire_compound.present, "rear_tire_compound");
    require(vehicle.gear_count.present, "gear_count");
    require(vehicle.gearbox.present, "gearbox");
    require(vehicle.differential.present, "differential");
    require(vehicle.suspension.present, "suspension");
    require(vehicle.brakes.present, "brakes");
    require(vehicle.aero.present, "aero");
    for (std::size_t i = 0; i < vehicle.gear_ratios.size(); ++i)
        require(vehicle.gear_ratios[i].present, "gear_ratios." + std::to_string(i));
    for (std::size_t i = 0; i < vehicle.power_curve.size(); ++i)
        require(vehicle.power_curve[i].value.present, "power_curve." + std::to_string(i));
    for (std::size_t i = 0; i < vehicle.torque_curve.size(); ++i)
        require(vehicle.torque_curve[i].value.present, "torque_curve." + std::to_string(i));

    std::set<std::string> sourced;
    for (const auto& source : evidence.sources) {
        if (source.field_name.empty() || !sourced.insert(source.field_name).second)
            add(IntegritySeverity::error, "duplicate_or_missing_field_source", source.field_name);
        if (source.source_id.empty() || source.source_type.empty() ||
            source.verification_method.empty() || !valid_retrieval_date(source.retrieved_on))
            add(IntegritySeverity::error, "incomplete_provenance", source.field_name);
        if ((source.status == EvidenceStatus::verified ||
             source.status == EvidenceStatus::corroborated) && source.reference.empty())
            add(IntegritySeverity::error, "untraceable_claim", source.field_name);
        if (source.status == EvidenceStatus::conflicting && source.conflict_notes.empty())
            add(IntegritySeverity::error, "missing_conflict_notes", source.field_name);
        if (source.confidence_level < 0 || source.confidence_level > 2)
            add(IntegritySeverity::error, "invalid_source_confidence", source.field_name);
        const auto unit_is = [&](const std::string& name, const std::string& unit) {
            if (source.field_name == name && source.unit != unit)
                add(IntegritySeverity::error, "invalid_unit", source.field_name);
        };
        unit_is("weight_kg", "kg");
        unit_is("front_weight_pct", "percent");
        unit_is("power_w", "W");
        unit_is("torque_nm", "Nm");
        unit_is("displacement_l", "L");
        unit_is("wheelbase_m", "m");
        unit_is("front_track_m", "m");
        unit_is("rear_track_m", "m");
        unit_is("tire_diameter_m", "m");
        unit_is("redline_rpm", "rpm");
        unit_is("final_drive_ratio", "ratio");
        unit_is("gear_count", "count");
        if (source.status != EvidenceStatus::verified || source.confidence_level != 2)
            add(IntegritySeverity::low_confidence, "field_not_verified", source.field_name);
    }
    if (evidence.sources.empty())
        add(IntegritySeverity::error, "missing_provenance", "evidence.sources");
    for (const auto& name : required)
        if (!sourced.count(name))
            add(IntegritySeverity::low_confidence, "missing_field_provenance", name);
    // Coverage is necessary, not sufficient: no independent authenticity validation exists yet.
    add(IntegritySeverity::low_confidence, "independent_verification_pending", "evidence");
    if (evidence.status != EvidenceStatus::verified)
        add(IntegritySeverity::low_confidence, "vehicle_not_verified", "evidence.status");
    return result;
}
inline IntegrityReport validate_catalog_integrity(const Catalog& catalog,
                                                   const std::vector<VehicleEvidence>& evidence) {
    IntegrityReport result;
    std::set<std::string> ids;
    for (const auto& vehicle : catalog.vehicles) {
        if (!ids.insert(vehicle.vehicle_id).second)
            result.issues.push_back({IntegritySeverity::error, "duplicate_vehicle_id", vehicle.vehicle_id});
        const VehicleEvidence* found = nullptr;
        for (const auto& item : evidence)
            if (item.vehicle_id == vehicle.vehicle_id) {
                if (found)
                    result.issues.push_back({IntegritySeverity::error, "duplicate_evidence", vehicle.vehicle_id});
                found = &item;
            }
        if (!found) {
            result.issues.push_back({IntegritySeverity::error, "missing_evidence", vehicle.vehicle_id});
            continue;
        }
        const auto report = validate_vehicle_evidence(vehicle, *found);
        result.issues.insert(result.issues.end(), report.issues.begin(), report.issues.end());
    }
    for (const auto& item : evidence)
        if (ids.count(item.vehicle_id) == 0)
            result.issues.push_back({IntegritySeverity::warning, "orphan_evidence", item.vehicle_id});
    return result;
}
} // namespace vectrune
#endif
