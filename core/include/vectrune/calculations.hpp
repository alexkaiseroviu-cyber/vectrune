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
};

PhysicsResult calculate_static_axle_loads(const Vehicle& vehicle);
PhysicsResult calculate_brake_bias(const Vehicle& vehicle);
PhysicsResult calculate_gearing(const Vehicle& vehicle);

}  // namespace vectrune

#endif  // VECTRUNE_CALCULATIONS_HPP
