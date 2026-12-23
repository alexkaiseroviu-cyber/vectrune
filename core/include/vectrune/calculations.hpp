#ifndef VECTRUNE_CALCULATIONS_HPP
#define VECTRUNE_CALCULATIONS_HPP

#include "vectrune/catalog.hpp"

#include <string>
#include <vector>

namespace vectrune {

struct GearSpeed {
    int gear = 0;
    double speed_kmh = 0.0;
    double acceleration_m_s2 = 0.0;
};

struct PhysicsResult {
    Support support = Support::unsupported;
    std::string model;
    std::vector<std::string> missing_fields;
    bool has_scalar = false;
    double scalar = 0.0;
    double secondary_scalar = 0.0;
    std::string unit;
    std::vector<GearSpeed> gears;
    std::string explanation;
    Confidence confidence = Confidence::low;
    std::string methodology;
};

PhysicsResult calculate_static_axle_loads(const Vehicle& vehicle);
PhysicsResult calculate_brake_bias(const Vehicle& vehicle);
PhysicsResult calculate_gearing(const Vehicle& vehicle);

// Phase 4 extensions: heuristic / experimental modules.
// All return Support::estimated or lower; never claim verified game behavior.
PhysicsResult calculate_tire_pressure_heuristic(const Vehicle& vehicle, const std::string& objective);
PhysicsResult calculate_spring_rate_heuristic(const Vehicle& vehicle, const std::string& objective);
PhysicsResult calculate_arb_heuristic(const Vehicle& vehicle, const std::string& objective);
PhysicsResult calculate_alignment_heuristic(const Vehicle& vehicle, const std::string& objective);
PhysicsResult calculate_damping_heuristic(const Vehicle& vehicle, const std::string& objective);
PhysicsResult calculate_aero_heuristic(const Vehicle& vehicle, const std::string& objective);
PhysicsResult calculate_differential_heuristic(const Vehicle& vehicle, const std::string& objective);

}  // namespace vectrune

#endif  // VECTRUNE_CALCULATIONS_HPP
