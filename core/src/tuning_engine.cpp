#include "vectrune/tuning_engine.hpp"

#include <algorithm>
#include <cmath>
#include <sstream>

namespace vectrune {

std::string discipline_to_string(DrivingDiscipline d) {
    switch (d) {
        case DrivingDiscipline::road_racing: return "road_racing";
        case DrivingDiscipline::circuit_racing: return "circuit_racing";
        case DrivingDiscipline::street_racing: return "street_racing";
        case DrivingDiscipline::hillclimb: return "hillclimb";
        case DrivingDiscipline::touge: return "touge";
        case DrivingDiscipline::oval_racing: return "oval_racing";
        case DrivingDiscipline::drag_racing: return "drag_racing";
        case DrivingDiscipline::drift: return "drift";
        case DrivingDiscipline::rally: return "rally";
        case DrivingDiscipline::rallycross: return "rallycross";
        case DrivingDiscipline::cross_country: return "cross_country";
        case DrivingDiscipline::off_road: return "off_road";
        case DrivingDiscipline::speed_focus: return "speed_focus";
        default: return "unknown";
    }
}

DrivingDiscipline discipline_from_string(const std::string& s) {
    if (s == "road_racing") return DrivingDiscipline::road_racing;
    if (s == "circuit_racing") return DrivingDiscipline::circuit_racing;
    if (s == "street_racing") return DrivingDiscipline::street_racing;
    if (s == "hillclimb") return DrivingDiscipline::hillclimb;
    if (s == "touge") return DrivingDiscipline::touge;
    if (s == "oval_racing") return DrivingDiscipline::oval_racing;
    if (s == "drag_racing") return DrivingDiscipline::drag_racing;
    if (s == "drift") return DrivingDiscipline::drift;
    if (s == "rally") return DrivingDiscipline::rally;
    if (s == "rallycross") return DrivingDiscipline::rallycross;
    if (s == "cross_country") return DrivingDiscipline::cross_country;
    if (s == "off_road") return DrivingDiscipline::off_road;
    if (s == "speed_focus") return DrivingDiscipline::speed_focus;
    return DrivingDiscipline::unknown;
}

namespace {

TuneParameter from_physics(const std::string& id, const PhysicsResult& pr, const std::string& unit) {
    TuneParameter p;
    p.parameter_id = id;
    p.unit = unit;
    p.support = pr.support;
    p.confidence = pr.confidence;
    p.methodology = pr.methodology;
    if (pr.has_scalar) p.value = pr.scalar;
    if (!pr.explanation.empty()) p.assumptions.push_back(pr.explanation);
    if (!pr.missing_fields.empty()) {
        p.limitations.push_back("missing: " + pr.missing_fields[0]);
    }
    return p;
}

void collect_missing(const Vehicle& v, std::vector<std::string>* missing) {
    if (!v.weight_kg.present) missing->push_back("weight_kg");
    if (!v.front_weight_pct.present) missing->push_back("front_weight_pct");
    if (!v.power_w.present) missing->push_back("power_w");
    if (!v.torque_nm.present) missing->push_back("torque_nm");
    if (!v.drivetrain.present) missing->push_back("drivetrain");
    if (!v.final_drive_ratio.present) missing->push_back("final_drive_ratio");
    if (!v.tire_diameter_m.present) missing->push_back("tire_diameter_m");
    if (v.gear_ratios.empty()) missing->push_back("gear_ratios");
}

}  // namespace

TuneResult generate_tune(const Vehicle& vehicle,
                         const TuneObjective& objective,
                         const std::vector<std::string>& installed_upgrades) {
    TuneResult result;
    result.vehicle_id = vehicle.vehicle_id;
    result.game_id = vehicle.game_id;
    result.objective = objective;
    result.algorithm_version = "heuristics-v2";
    result.calculation_version = 2;
    result.data_version = 1;

    collect_missing(vehicle, &result.missing_inputs);
    if (vehicle.weight_kg.present) result.used_inputs.push_back("weight_kg");
    if (vehicle.front_weight_pct.present) result.used_inputs.push_back("front_weight_pct");
    if (vehicle.drivetrain.present) result.used_inputs.push_back("drivetrain");
    if (vehicle.power_w.present) result.used_inputs.push_back("power_w");

    const std::string obj = discipline_to_string(objective.discipline);

    // Use existing heuristics; they already gate on available data.
    auto tire = calculate_tire_pressure_heuristic(vehicle, obj);
    result.parameters.push_back(from_physics("tire_pressure_psi", tire, "psi"));

    auto springs = calculate_spring_rate_heuristic(vehicle, obj);
    result.parameters.push_back(from_physics("spring_rate_front", springs, "N/mm"));

    auto arb = calculate_arb_heuristic(vehicle, obj);
    result.parameters.push_back(from_physics("arb_front", arb, "unit"));

    auto align = calculate_alignment_heuristic(vehicle, obj);
    result.parameters.push_back(from_physics("camber_front", align, "deg"));

    auto damp = calculate_damping_heuristic(vehicle, obj);
    result.parameters.push_back(from_physics("rebound_front", damp, "unit"));

    auto aero = calculate_aero_heuristic(vehicle, obj);
    result.parameters.push_back(from_physics("aero_front", aero, "unit"));

    auto diff = calculate_differential_heuristic(vehicle, obj);
    result.parameters.push_back(from_physics("diff_accel_lock", diff, "%"));

    // Gearing only if data present
    auto gearing = calculate_gearing(vehicle);
    if (gearing.support != Support::unsupported) {
        result.parameters.push_back(from_physics("max_speed_estimate_kmh", gearing, "km/h"));
    }

    // Overall support: lowest of available parameters
    result.overall_support = Support::estimated;
    result.overall_confidence = Confidence::low;
    for (const auto& p : result.parameters) {
        if (p.support == Support::unsupported) {
            result.overall_support = Support::partial;
        }
    }

    // Discipline-specific notes (derived, not fabricated physics)
    std::ostringstream expl;
    expl << "Generated for discipline '" << obj << "' using available vehicle inputs. ";
    expl << "All values are heuristic estimates based on weight, distribution, and objective bias. ";
    expl << "No in-game validation has been applied. ";
    if (!result.missing_inputs.empty()) {
        expl << "Missing inputs limit accuracy: ";
        for (size_t i = 0; i < result.missing_inputs.size(); ++i) {
            if (i) expl << ", ";
            expl << result.missing_inputs[i];
        }
        expl << ".";
    }
    result.explanations.push_back(expl.str());
    result.summary = "Heuristic tune generated from available vehicle data for the requested discipline.";
    result.known_limitations = "No real-game calibration. Ranges are not game-verified. Differential and aero availability not confirmed for this vehicle.";

    if (!installed_upgrades.empty()) {
        result.explanations.push_back("Installed upgrades recorded but not yet applied to calculations (upgrade effects catalog incomplete).");
    }

    return result;
}

bool validate_tune(const TuneResult& result,
                   const Vehicle& vehicle,
                   std::vector<ConstraintViolation>* violations) {
    bool ok = true;
    (void)vehicle;
    if (!violations) return ok;

    // Basic numerical sanity. Game ranges are not yet verified, so only reject non-finite or extreme values.
    for (const auto& p : result.parameters) {
        if (!std::isfinite(p.value) && p.support != Support::unsupported) {
            ConstraintViolation v;
            v.parameter_id = p.parameter_id;
            v.reason = "non-finite value";
            v.attempted_value = p.value;
            violations->push_back(v);
            ok = false;
        }
        // Example soft limits that must be documented when used
        if (p.parameter_id.find("pressure") != std::string::npos && p.value > 0.0) {
            if (p.value < 10.0 || p.value > 60.0) {
                ConstraintViolation v;
                v.parameter_id = p.parameter_id;
                v.reason = "outside documented heuristic pressure band (10-60 psi)";
                v.attempted_value = p.value;
                v.valid_min = 10.0;
                v.valid_max = 60.0;
                violations->push_back(v);
                ok = false;
            }
        }
    }
    return ok;
}

std::string serialize_tune_result(const TuneResult& result) {
    std::ostringstream os;
    os << "{\n";
    os << "  \"vehicle_id\": \"" << result.vehicle_id << "\",\n";
    os << "  \"game_id\": \"" << result.game_id << "\",\n";
    os << "  \"algorithm_version\": \"" << result.algorithm_version << "\",\n";
    os << "  \"discipline\": \"" << discipline_to_string(result.objective.discipline) << "\",\n";
    os << "  \"overall_support\": \"" << static_cast<int>(result.overall_support) << "\",\n";
    os << "  \"overall_confidence\": \"" << static_cast<int>(result.overall_confidence) << "\",\n";
    os << "  \"summary\": \"" << result.summary << "\",\n";
    os << "  \"parameters\": [\n";
    for (size_t i = 0; i < result.parameters.size(); ++i) {
        const auto& p = result.parameters[i];
        os << "    {\"id\": \"" << p.parameter_id << "\", \"value\": " << p.value
           << ", \"unit\": \"" << p.unit << "\", \"support\": " << static_cast<int>(p.support) << "}";
        if (i + 1 < result.parameters.size()) os << ",";
        os << "\n";
    }
    os << "  ]\n";
    os << "}\n";
    return os.str();
}

}  // namespace vectrune
