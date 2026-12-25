#ifndef VECTRUNE_INTEGRITY_HPP
#define VECTRUNE_INTEGRITY_HPP
#include "vectrune/catalog.hpp"
#include <cmath>
#include <set>
#include <string>
#include <vector>
namespace vectrune {
enum class IntegritySeverity { error, warning, low_confidence };
struct IntegrityIssue { IntegritySeverity severity; std::string code; std::string path; };
struct IntegrityReport {
    std::vector<IntegrityIssue> issues;
    bool structurally_valid() const {
        for (const auto& i : issues) if (i.severity == IntegritySeverity::error) return false;
        return true;
    }
    bool production_ready() const {
        if (!structurally_valid()) return false;
        for (const auto& i : issues) if (i.severity == IntegritySeverity::low_confidence) return false;
        return true;
    }
};
inline bool valid_retrieval_date(const std::string& s) {
    if (s.size() != 10 || s[4] != '-' || s[7] != '-') return false;
    for (std::size_t i = 0; i < s.size(); ++i)
        if (i != 4 && i != 7 && (s[i] < '0' || s[i] > '9')) return false;
    const int y = std::stoi(s.substr(0, 4)), m = std::stoi(s.substr(5, 2));
    const int d = std::stoi(s.substr(8, 2));
    if (y < 2000 || m < 1 || m > 12 || d < 1) return false;
    const int days[] = {31, 28 + ((y % 4 == 0 && y % 100 != 0) || y % 400 == 0),
                        31, 30, 31, 30, 31, 31, 30, 31, 30, 31};
    return d <= days[m - 1];
}
inline IntegrityReport validate_vehicle_evidence(const Vehicle& v, const VehicleEvidence& e) {
    IntegrityReport r;
    const auto add = [&](IntegritySeverity s, const std::string& code, const std::string& path) {
        r.issues.push_back({s, code, path});
    };
    if (v.vehicle_id.empty() || v.game_id.empty() || v.make.empty() ||
        v.model.empty() || v.model_year <= 0)
        add(IntegritySeverity::error, "missing_identity", "vehicle");
    if (v.vehicle_id != e.vehicle_id)
        add(IntegritySeverity::error, "identity_mismatch", "evidence.vehicle_id");
    if (e.game_version.empty())
        add(IntegritySeverity::error, "missing_game_version", "evidence.game_version");
    if (e.schema_version != 1)
        add(IntegritySeverity::error, "unsupported_schema", "evidence.schema_version");
    if (v.drivetrain.present && v.drivetrain.value != "FWD" &&
        v.drivetrain.value != "RWD" && v.drivetrain.value != "AWD")
        add(IntegritySeverity::error, "invalid_drivetrain", "drivetrain");
    const auto positive = [&](const Field<double>& f, const std::string& name) {
        if (f.present && (!std::isfinite(f.value) || f.value <= 0.0))
            add(IntegritySeverity::error, "invalid_numeric", name);
    };
    positive(v.weight_kg, "weight_kg");
    positive(v.power_w, "power_w");
    positive(v.torque_nm, "torque_nm");
    positive(v.wheelbase_m, "wheelbase_m");
    positive(v.tire_diameter_m, "tire_diameter_m");
    positive(v.final_drive_ratio, "final_drive_ratio");
    positive(v.redline_rpm, "redline_rpm");
    if (v.front_weight_pct.present && (!std::isfinite(v.front_weight_pct.value) ||
        v.front_weight_pct.value < 0.0 || v.front_weight_pct.value > 100.0))
        add(IntegritySeverity::error, "invalid_percentage", "front_weight_pct");
    if (v.gear_count.present && (v.gear_count.value < 1 ||
        static_cast<std::size_t>(v.gear_count.value) != v.gear_ratios.size()))
        add(IntegritySeverity::error, "gear_count_mismatch", "gear_ratios");
    for (std::size_t i = 0; i < v.gear_ratios.size(); ++i)
        positive(v.gear_ratios[i], "gear_ratios." + std::to_string(i));

    std::set<std::string> required;
    const auto require = [&](bool present, const std::string& name) {
        if (present) required.insert(name);
    };
    require(v.drivetrain.present, "drivetrain");
    require(v.weight_kg.present, "weight_kg");
    require(v.front_weight_pct.present, "front_weight_pct");
    require(v.power_w.present, "power_w");
    require(v.torque_nm.present, "torque_nm");
    require(v.displacement_l.present, "displacement_l");
    require(v.engine_type.present, "engine_type");
    require(v.aspiration.present, "aspiration");
    require(v.wheelbase_m.present, "wheelbase_m");
    require(v.front_track_m.present, "front_track_m");
    require(v.rear_track_m.present, "rear_track_m");
    require(v.tire_diameter_m.present, "tire_diameter_m");
    require(v.redline_rpm.present, "redline_rpm");
    require(v.final_drive_ratio.present, "final_drive_ratio");
    require(v.front_tire_size.present, "front_tire_size");
    require(v.rear_tire_size.present, "rear_tire_size");
    require(v.front_tire_compound.present, "front_tire_compound");
    require(v.rear_tire_compound.present, "rear_tire_compound");
    require(v.gear_count.present, "gear_count");
    require(v.gearbox.present, "gearbox");
    require(v.differential.present, "differential");
    require(v.suspension.present, "suspension");
    require(v.brakes.present, "brakes");
    require(v.aero.present, "aero");
    for (std::size_t i = 0; i < v.gear_ratios.size(); ++i)
        require(v.gear_ratios[i].present, "gear_ratios." + std::to_string(i));
    for (std::size_t i = 0; i < v.power_curve.size(); ++i)
        require(v.power_curve[i].value.present, "power_curve." + std::to_string(i));
    for (std::size_t i = 0; i < v.torque_curve.size(); ++i)
        require(v.torque_curve[i].value.present, "torque_curve." + std::to_string(i));

    std::set<std::string> sourced;
    for (const auto& source : e.sources) {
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
        if (static_cast<int>(source.confidence) < 0 || static_cast<int>(source.confidence) > 2)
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
        if (source.status != EvidenceStatus::verified || source.confidence != Confidence::high)
            add(IntegritySeverity::low_confidence, "field_not_verified", source.field_name);
    }
    if (e.sources.empty()) add(IntegritySeverity::error, "missing_provenance", "evidence.sources");
    for (const auto& name : required)
        if (!sourced.count(name))
            add(IntegritySeverity::low_confidence, "missing_field_provenance", name);
    // A source label is never sufficient to establish independently verified authenticity.
    add(IntegritySeverity::low_confidence, "independent_verification_pending", "evidence");
    if (e.status != EvidenceStatus::verified)
        add(IntegritySeverity::low_confidence, "vehicle_not_verified", "evidence.status");
    return r;
}
inline IntegrityReport validate_catalog_integrity(const Catalog& catalog,
                                                   const std::vector<VehicleEvidence>& evidence) {
    IntegrityReport r;
    std::set<std::string> ids;
    for (const auto& v : catalog.vehicles) {
        if (!ids.insert(v.vehicle_id).second)
            r.issues.push_back({IntegritySeverity::error, "duplicate_vehicle_id", v.vehicle_id});
        const VehicleEvidence* found = nullptr;
        for (const auto& e : evidence) if (e.vehicle_id == v.vehicle_id) {
            if (found) r.issues.push_back({IntegritySeverity::error, "duplicate_evidence", v.vehicle_id});
            found = &e;
        }
        if (!found) {
            r.issues.push_back({IntegritySeverity::error, "missing_evidence", v.vehicle_id});
            continue;
        }
        const auto item = validate_vehicle_evidence(v, *found);
        r.issues.insert(r.issues.end(), item.issues.begin(), item.issues.end());
    }
    for (const auto& e : evidence) if (ids.count(e.vehicle_id) == 0)
        r.issues.push_back({IntegritySeverity::warning, "orphan_evidence", e.vehicle_id});
    return r;
}
} // namespace vectrune
#endif
