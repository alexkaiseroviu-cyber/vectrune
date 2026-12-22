#include "vectrune/vectrune.h"

#include <cmath>

namespace {

// Dimension ids: 0 mass, 1 length, 2 pressure, 3 speed, 4 torque, 5 power.
struct UnitInfo {
    int dim;
    double factor;  // multiplier from this unit to the SI base of its dimension
};

UnitInfo info(vr_unit u) {
    switch (u) {
        case VR_UNIT_KG:   return {0, 1.0};
        case VR_UNIT_LB:   return {0, 0.45359237};
        case VR_UNIT_M:    return {1, 1.0};
        case VR_UNIT_MM:   return {1, 0.001};
        case VR_UNIT_IN:   return {1, 0.0254};
        case VR_UNIT_KPA:  return {2, 1.0};
        case VR_UNIT_PSI:  return {2, 6.894757293168};
        case VR_UNIT_BAR:  return {2, 100.0};
        case VR_UNIT_MS:   return {3, 1.0};
        case VR_UNIT_KMH:  return {3, 1.0 / 3.6};
        case VR_UNIT_MPH:  return {3, 0.44704};
        case VR_UNIT_NM:   return {4, 1.0};
        case VR_UNIT_LBFT: return {4, 1.3558179483314};
        case VR_UNIT_W:    return {5, 1.0};
        case VR_UNIT_KW:   return {5, 1000.0};
        case VR_UNIT_HP:   return {5, 745.69987158227};
        case VR_UNIT_RATIO: return {6, 1.0};
    }
    return {-1, 0.0};
}

}  // namespace

extern "C" vr_status vr_convert(double value, vr_unit from, vr_unit to, double* out) {
    if (!out) return VR_ERR_NULL_ARG;
    const UnitInfo a = info(from);
    const UnitInfo b = info(to);
    if (a.dim < 0 || b.dim < 0 || a.dim != b.dim) return VR_ERR_UNIT;
    if (!std::isfinite(value)) return VR_ERR_NONFINITE;
    *out = (value * a.factor) / b.factor;
    return VR_OK;
}
