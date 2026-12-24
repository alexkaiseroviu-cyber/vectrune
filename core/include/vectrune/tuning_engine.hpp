#ifndef VECTRUNE_TUNING_ENGINE_HPP
#define VECTRUNE_TUNING_ENGINE_HPP

#include "vectrune/catalog.hpp"
#include "vectrune/calculations.hpp"

#include <string>
#include <vector>
#include <optional>

namespace vectrune {

enum class DrivingDiscipline {
    road_racing,
    circuit_racing,
    street_racing,
    hillclimb,
    touge,
    oval_racing,
    drag_racing,
    drift,
    rally,
    rallycross,
    cross_country,
    off_road,
    speed_focus,
    unknown
};

std::string discipline_to_string(DrivingDiscipline d);
DrivingDiscipline discipline_from_string(const std::string& s);

struct TuneObjective {
    DrivingDiscipline discipline = DrivingDiscipline::unknown;
    std::string primary_goal;  // e.g. "consistent_handling", "launch_traction"
    std::vector<std::string> secondary_goals;
    std::string notes;
};

struct TuneParameter {
    std::string parameter_id;
    double value = 0.0;
    std::string unit;
    Support support = Support::unsupported;
    Confidence confidence = Confidence::low;
    std::string methodology;
    std::vector<std::string> assumptions;
    std::vector<std::string> limitations;
    bool clamped = false;
    std::string clamp_reason;
};

struct ConstraintViolation {
    std::string parameter_id;
    std::string reason;
    double attempted_value = 0.0;
    std::optional<double> valid_min;
    std::optional<double> valid_max;
};

struct TuneResult {
    std::string vehicle_id;
    std::string game_id;
    std::string algorithm_version = "heuristics-v2";
    int calculation_version = 1;
    int data_version = 1;
    TuneObjective objective;
    std::vector<TuneParameter> parameters;
    std::vector<std::string> used_inputs;
    std::vector<std::string> missing_inputs;
    std::vector<ConstraintViolation> violations;
    std::vector<std::string> applied_constraints;
    std::vector<std::string> explanations;
    Support overall_support = Support::unsupported;
    Confidence overall_confidence = Confidence::low;
    std::string summary;
    std::string known_limitations;
};

// Generate a structured tune using available vehicle data and heuristics.
// Does not invent missing specifications. Explicitly reports missing inputs.
// All values remain heuristic/estimated unless higher support is present.
TuneResult generate_tune(const Vehicle& vehicle,
                         const TuneObjective& objective,
                         const std::vector<std::string>& installed_upgrades = {});

// Validate a generated tune against known ranges and vehicle configuration.
// Returns true if no hard violations; populates violations list.
bool validate_tune(const TuneResult& result,
                   const Vehicle& vehicle,
                   std::vector<ConstraintViolation>* violations);

std::string serialize_tune_result(const TuneResult& result);

}  // namespace vectrune

#endif  // VECTRUNE_TUNING_ENGINE_HPP
