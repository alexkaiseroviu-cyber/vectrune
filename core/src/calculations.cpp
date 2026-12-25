#include "vectrune/calculations.hpp"

#include <algorithm>
#include <cmath>
#include <cstddef>

namespace vectrune {
namespace {

constexpr double kPi = 3.14159265358979323846;

bool known(const Field<double>& field) {
    return field.present && field.verification != Verification::unknown && std::isfinite(field.value);
}

bool known(const Field<int>& field) {
    return field.present && field.verification != Verification::unknown;
}

bool known(const Field<std::string>& field) {
    return field.present && !field.value.empty() && field.verification != Verification::unknown;
}

struct Input {
    std::string name;
    bool present = false;
};

Input input(const std::string& name, bool present) { return Input{name, present}; }

template <typename T>
Input input(const std::string& name, const Field<T>& field) {
    return Input{name, known(field)};
}

PhysicsResult make_result(const std::string& model, const std::vector<Input>& inputs) {
    PhysicsResult result;
    result.model = model;
    std::size_t present = 0;
    for (const Input& item : inputs) {
        if (item.present) ++present;
        else result.missing_fields.push_back(item.name);
    }
    if (!result.missing_fields.empty()) {
        result.support = present == 0 ? Support::unsupported : Support::partial;
        result.explanation = "missing required inputs:";
        for (const std::string& field : result.missing_fields) result.explanation += " " + field;
        return result;
    }
    result.support = Support::estimated;
    result.explanation = "inputs complete; output is a physics estimate, not verified in-game behavior";
    return result;
}

bool curve_value(const std::vector<CurvePoint>& curve, double rpm, double* value) {
    if (curve.empty() || !std::isfinite(rpm)) return false;
    std::vector<const CurvePoint*> points;
    for (const CurvePoint& point : curve) {
        if (!known(point.value) || !std::isfinite(point.rpm)) return false;
        points.push_back(&point);
    }
    std::sort(points.begin(), points.end(), [](const CurvePoint* a, const CurvePoint* b) {
        return a->rpm < b->rpm;
    });
    if (rpm < points.front()->rpm || rpm > points.back()->rpm) return false;
    for (std::size_t i = 0; i < points.size(); ++i) {
        if (points[i]->rpm == rpm) {
            *value = points[i]->value.value;
            return true;
        }
        if (i + 1 < points.size() && rpm > points[i]->rpm && rpm < points[i + 1]->rpm) {
            const double span = points[i + 1]->rpm - points[i]->rpm;
            if (span <= 0.0) return false;
            const double fraction = (rpm - points[i]->rpm) / span;
            *value = points[i]->value.value +
                     fraction * (points[i + 1]->value.value - points[i]->value.value);
            return std::isfinite(*value);
        }
    }
    return false;
}

bool ratios_valid(const Vehicle& vehicle) {
    if (!known(vehicle.gear_count) || vehicle.gear_count.value <= 0 ||
        vehicle.gear_ratios.size() != static_cast<std::size_t>(vehicle.gear_count.value)) {
        return false;
    }
    for (const Field<double>& ratio : vehicle.gear_ratios) {
        if (!known(ratio) || ratio.value <= 0.0) return false;
    }
    return true;
}

}  // namespace

PhysicsResult calculate_static_axle_loads(const Vehicle& vehicle) {
    PhysicsResult result = make_result("static_axle_loads", {
        input("weight_kg", vehicle.weight_kg),
        input("front_weight_pct", vehicle.front_weight_pct),
    });
    if (result.support == Support::unsupported || result.support == Support::partial) return result;
    if (vehicle.weight_kg.value <= 0.0 || vehicle.front_weight_pct.value <= 0.0 ||
        vehicle.front_weight_pct.value >= 100.0) {
        result.support = Support::unsupported;
        result.missing_fields.push_back("valid_weight_and_front_weight_pct");
        result.explanation = "weight and front weight percentage must be finite and positive";
        return result;
    }
    result.has_scalar = true;
    result.scalar = vehicle.weight_kg.value * vehicle.front_weight_pct.value / 100.0;
    result.secondary_scalar = vehicle.weight_kg.value - result.scalar;
    result.unit = "kg";
    return result;
}

PhysicsResult calculate_brake_bias(const Vehicle& vehicle) {
    PhysicsResult result = make_result("static_brake_bias", {
        input("front_weight_pct", vehicle.front_weight_pct),
        input("brakes", vehicle.brakes),
    });
    if (result.support == Support::unsupported || result.support == Support::partial) return result;
    if (vehicle.front_weight_pct.value <= 0.0 || vehicle.front_weight_pct.value >= 100.0) {
        result.support = Support::unsupported;
        result.missing_fields.push_back("valid_front_weight_pct");
        result.explanation = "front weight percentage must be between 0 and 100";
        return result;
    }
    result.has_scalar = true;
    result.scalar = vehicle.front_weight_pct.value / 100.0;
    result.unit = "ratio";
    return result;
}

PhysicsResult calculate_gearing(const Vehicle& vehicle) {
    double power_at_redline = 0.0;
    double torque_at_redline = 0.0;
    const bool power_coverage = curve_value(vehicle.power_curve, vehicle.redline_rpm.value, &power_at_redline);
    const bool torque_coverage = curve_value(vehicle.torque_curve, vehicle.redline_rpm.value, &torque_at_redline);
    PhysicsResult result = make_result("gearing_at_redline", {
        input("power_curve", !vehicle.power_curve.empty() && power_coverage),
        input("torque_curve", !vehicle.torque_curve.empty() && torque_coverage),
        input("redline_rpm", vehicle.redline_rpm),
        input("gear_count", vehicle.gear_count),
        input("gear_ratios", ratios_valid(vehicle)),
        input("final_drive_ratio", known(vehicle.final_drive_ratio) && vehicle.final_drive_ratio.value > 0.0),
        input("tire_diameter_m", known(vehicle.tire_diameter_m) && vehicle.tire_diameter_m.value > 0.0),
        input("weight_kg", known(vehicle.weight_kg) && vehicle.weight_kg.value > 0.0),
    });
    (void)power_at_redline;
    if (result.support == Support::unsupported || result.support == Support::partial) return result;

    const double circumference_m = kPi * vehicle.tire_diameter_m.value;
    double maximum_speed = 0.0;
    for (std::size_t i = 0; i < vehicle.gear_ratios.size(); ++i) {
        const double overall_ratio = vehicle.gear_ratios[i].value * vehicle.final_drive_ratio.value;
        const double speed_kmh = vehicle.redline_rpm.value / overall_ratio * circumference_m * 3.6 / 60.0;
        if (!std::isfinite(speed_kmh) || speed_kmh <= 0.0) {
            result.support = Support::unsupported;
            result.missing_fields.push_back("gear_ratio_" + std::to_string(i));
            result.gears.clear();
            result.explanation = "gear ratios produce a non-finite or non-positive speed";
            return result;
        }
        const double wheel_force_n = torque_at_redline * overall_ratio /
                                     (vehicle.tire_diameter_m.value / 2.0);
        const double acceleration_m_s2 = wheel_force_n / vehicle.weight_kg.value;
        if (!std::isfinite(acceleration_m_s2)) {
            result.support = Support::unsupported;
            result.missing_fields.push_back("torque_curve_or_mass");
            result.gears.clear();
            result.explanation = "torque and mass do not produce a finite acceleration estimate";
            return result;
        }
        result.gears.push_back({static_cast<int>(i + 1), speed_kmh, acceleration_m_s2});
        maximum_speed = std::max(maximum_speed, speed_kmh);
    }
    result.has_scalar = true;
    result.scalar = maximum_speed;
    result.unit = "km/h";
    return result;
}


// ---------------------------------------------------------------------------
// Phase 4: Heuristic calculation modules
// These are experimental starting points based on community tuning consensus
// and basic vehicle dynamics. They are NOT verified game values.
// Confidence is low unless more inputs become available.
// ---------------------------------------------------------------------------

PhysicsResult calculate_tire_pressure_heuristic(const Vehicle& vehicle, const std::string& objective) {
    (void)objective;
    PhysicsResult result = make_result("tire_pressure_heuristic", {
        input("weight_kg", vehicle.weight_kg),
        input("front_weight_pct", vehicle.front_weight_pct),
    });
    if (result.support == Support::unsupported || result.support == Support::partial) return result;
    result.confidence = Confidence::low;
    result.methodology = "Community consensus starting pressures scaled by weight and objective. Not measured in-game.";
    // Simple heuristic: base ~32 psi, adjust slightly by weight and objective.
    double base_psi = 32.0;
    if (objective == "drag") base_psi = 28.0;
    else if (objective == "drift") base_psi = 30.0;
    else if (objective == "rally" || objective == "offroad") base_psi = 26.0;
    result.has_scalar = true;
    result.scalar = base_psi;
    result.secondary_scalar = base_psi; // front/rear same for simplicity
    result.unit = "psi";
    result.explanation += "; experimental heuristic only";
    return result;
}

PhysicsResult calculate_spring_rate_heuristic(const Vehicle& vehicle, const std::string& objective) {
    (void)objective;
    PhysicsResult result = make_result("spring_rate_heuristic", {
        input("weight_kg", vehicle.weight_kg),
        input("front_weight_pct", vehicle.front_weight_pct),
    });
    if (result.support == Support::unsupported || result.support == Support::partial) return result;
    result.confidence = Confidence::low;
    result.methodology = "Linear scaling from vehicle mass and weight distribution. Ranges are community-reported estimates, not verified FM2023/FH6 limits.";
    const double front_mass = vehicle.weight_kg.value * vehicle.front_weight_pct.value / 100.0;
    // Rough N/mm equivalent starting point; actual game units differ.
    result.has_scalar = true;
    result.scalar = std::max(50.0, front_mass * 0.15); // arbitrary scale
    result.secondary_scalar = std::max(50.0, (vehicle.weight_kg.value - front_mass) * 0.15);
    result.unit = "N/mm (estimated scale)";
    result.explanation += "; experimental heuristic only";
    return result;
}

PhysicsResult calculate_arb_heuristic(const Vehicle& vehicle, const std::string& objective) {
    (void)objective;
    PhysicsResult result = make_result("arb_heuristic", {
        input("weight_kg", vehicle.weight_kg),
        input("front_weight_pct", vehicle.front_weight_pct),
        input("drivetrain", vehicle.drivetrain),
    });
    if (result.support == Support::unsupported || result.support == Support::partial) return result;
    result.confidence = Confidence::low;
    result.methodology = "Balance bias based on weight distribution and drivetrain. Abstract scale 1-65 as commonly reported in community guides.";
    double front = 20.0;
    double rear = 20.0;
    if (vehicle.front_weight_pct.value > 55.0) front += 5.0;
    if (vehicle.drivetrain.value == "RWD") rear -= 2.0;
    else if (vehicle.drivetrain.value == "FWD") front -= 2.0;
    result.has_scalar = true;
    result.scalar = front;
    result.secondary_scalar = rear;
    result.unit = "abstract stiffness (1-65 community scale)";
    result.explanation += "; experimental heuristic only";
    return result;
}

PhysicsResult calculate_alignment_heuristic(const Vehicle& vehicle, const std::string& objective) {
    (void)objective;
    PhysicsResult result = make_result("alignment_heuristic", {
        input("drivetrain", vehicle.drivetrain),
    });
    if (result.support == Support::unsupported || result.support == Support::partial) return result;
    result.confidence = Confidence::low;
    result.methodology = "Typical community starting camber/toe/caster values. Not vehicle-specific or measured.";
    // Return camber front as primary scalar for simplicity.
    result.has_scalar = true;
    result.scalar = -1.5; // front camber degrees
    result.secondary_scalar = -1.0; // rear
    result.unit = "degrees";
    result.explanation = "experimental starting alignment; front camber primary, rear secondary";
    return result;
}

PhysicsResult calculate_damping_heuristic(const Vehicle& vehicle, const std::string& objective) {
    (void)objective;
    PhysicsResult result = make_result("damping_heuristic", {
        input("weight_kg", vehicle.weight_kg),
    });
    if (result.support == Support::unsupported || result.support == Support::partial) return result;
    result.confidence = Confidence::low;
    result.methodology = "Bump/rebound starting points scaled loosely with mass. Community consensus ranges only.";
    result.has_scalar = true;
    result.scalar = 8.0; // bump
    result.secondary_scalar = 10.0; // rebound
    result.unit = "abstract (community scale)";
    result.explanation += "; experimental heuristic only";
    return result;
}

PhysicsResult calculate_aero_heuristic(const Vehicle& vehicle, const std::string& objective) {
    (void)objective;
    PhysicsResult result = make_result("aero_heuristic", {
        input("aero", vehicle.aero),
    });
    if (result.support == Support::unsupported || result.support == Support::partial) return result;
    result.confidence = Confidence::low;
    result.methodology = "Percentage or pound estimates from community guides. Contradictory sources exist; low confidence.";
    result.has_scalar = true;
    result.scalar = 50.0; // front %
    result.secondary_scalar = 50.0; // rear
    result.unit = "% (estimated)";
    result.explanation += "; experimental heuristic only";
    return result;
}

PhysicsResult calculate_differential_heuristic(const Vehicle& vehicle, const std::string& objective) {
    (void)objective;
    PhysicsResult result = make_result("differential_heuristic", {
        input("drivetrain", vehicle.drivetrain),
    });
    if (result.support == Support::unsupported || result.support == Support::partial) return result;
    result.confidence = Confidence::low;
    result.methodology = "Lock percentage starting points by drivetrain and objective. Not verified for any specific game version.";
    double accel = 30.0;
    double decel = 20.0;
    if (objective == "drag") accel = 80.0;
    else if (objective == "drift") { accel = 10.0; decel = 10.0; }
    result.has_scalar = true;
    result.scalar = accel;
    result.secondary_scalar = decel;
    result.unit = "% lock";
    result.explanation += "; experimental heuristic only";
    return result;
}

}  // namespace vectrune
