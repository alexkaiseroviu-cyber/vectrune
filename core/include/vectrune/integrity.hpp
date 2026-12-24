#ifndef VECTRUNE_INTEGRITY_HPP
#define VECTRUNE_INTEGRITY_HPP

#include "vectrune/catalog.hpp"
#include <cmath>
#include <set>
#include <string>
#include <vector>

namespace vectrune {

// Independent of legacy Verification; never infer evidence from a legacy label.
enum class EvidenceStatus { verified, corroborated, unverified, conflicting, unsupported };
enum class IntegritySeverity { error, warning, low_confidence };

struct FieldSource {
    std::string field_name;
    std::string source_id;
    std::string reference;
    std::string source_type;
    std::string retrieved_on; // YYYY-MM-DD
    std::string verification_method;
    std::string reviewer;
    std::string conflict_notes;
    std::string unit;
    bool automated = false;
    Confidence confidence = Confidence::low;
    EvidenceStatus status = EvidenceStatus::unverified;
};

struct VehicleEvidence {
    std::string vehicle_id;
    std::string game_version;
    std::string variant;
    int schema_version = 1;
    EvidenceStatus status = EvidenceStatus::unverified;
    std::vector<FieldSource> sources;
};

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
    std::set<std::string> fields;
    for (const auto& source : evidence.sources) {
        if (source.field_name.empty() || !fields.insert(source.field_name).second)
            add(IntegritySeverity::error, "duplicate_or_missing_field_source", source.field_name);
        if (source.source_id.empty() || source.source_type.empty() ||
            source.verification_method.empty() || !valid_retrieval_date(source.retrieved_on))
            add(IntegritySeverity::error, "incomplete_provenance", source.field_name);
        if ((source.status == EvidenceStatus::verified ||
             source.status == EvidenceStatus::corroborated) && source.reference.empty())
            add(IntegritySeverity::error, "untraceable_claim", source.field_name);
        if (source.status == EvidenceStatus::conflicting && source.conflict_notes.empty())
            add(IntegritySeverity::error, "missing_conflict_notes", source.field_name);
        if (source.status != EvidenceStatus::verified)
            add(IntegritySeverity::low_confidence, "field_not_verified", source.field_name);
    }
    if (evidence.sources.empty())
        add(IntegritySeverity::error, "missing_provenance", "evidence.sources");
    // Fail closed: even a verified label cannot establish complete field coverage.
    add(IntegritySeverity::low_confidence, "field_coverage_not_established", "evidence.sources");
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
