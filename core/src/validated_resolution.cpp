#include "vectrune/integrity.hpp"

#include <algorithm>
#include <string>
#include <vector>

namespace vectrune {

ConfigurationSnapshot Engine::resolve_configuration(
    const std::string& vehicle_id,
    const std::vector<std::string>& selected_upgrades,
    const std::vector<VehicleEvidence>& evidence) const {
    // Reuse the established upgrade and tuning resolution path without duplicating formulas.
    ConfigurationSnapshot snapshot = resolve_configuration(vehicle_id, selected_upgrades);
    if (!snapshot.valid) return snapshot;

    const IntegrityReport report = validate_catalog_integrity(catalog_, evidence);
    bool has_hard_error = false;
    bool has_low_confidence = false;
    for (const IntegrityIssue& issue : report.issues) {
        const char* severity = "warning";
        if (issue.severity == IntegritySeverity::error) {
            severity = "error";
            has_hard_error = true;
        } else if (issue.severity == IntegritySeverity::low_confidence) {
            severity = "low_confidence";
            has_low_confidence = true;
        }
        snapshot.errors.push_back(std::string("integrity:") + severity + ":" +
                                  issue.code + ":" + issue.path);
    }
    // Unknown upgrade effects and missing calculation inputs are not production evidence.
    const bool missing_inputs = !snapshot.missing_required_data.empty() ||
                                !snapshot.unknown_upgrade_effects.empty();
    if (missing_inputs)
        snapshot.errors.push_back("capability:missing_or_unknown_inputs");
    if (has_hard_error || has_low_confidence || missing_inputs ||
        snapshot.support != Support::full) {
        if (has_hard_error) snapshot.valid = false;
        snapshot.support = Support::unsupported;
        for (CalculationAssessment& calculation : snapshot.calculations) {
            calculation.support = Support::unsupported;
            calculation.explanation = "blocked: vehicle evidence or required inputs are not production validated";
        }
        snapshot.configuration_hash.clear(); // No production recommendation identity.
        snapshot.errors.push_back("capability:production_calculation_blocked");
    }
    std::sort(snapshot.errors.begin(), snapshot.errors.end());
    snapshot.errors.erase(std::unique(snapshot.errors.begin(), snapshot.errors.end()),
                          snapshot.errors.end());
    return snapshot;
}

} // namespace vectrune
