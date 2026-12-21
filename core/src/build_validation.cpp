#include "vectrune/vectrune.h"

#include <cmath>

namespace {

bool finite_pos(double v) { return std::isfinite(v) && v > 0.0; }

}  // namespace

extern "C" vr_status vr_validate_build(const vr_build* b, uint32_t* out_rule_mask) {
    if (!b || !out_rule_mask) return VR_ERR_NULL_ARG;
    uint32_t mask = 0;
    if (b->drivetrain < VR_DRIVE_FWD || b->drivetrain > VR_DRIVE_AWD) mask |= VR_RULE_DRIVETRAIN;
    if (b->car_class < 0 || b->car_class > 7) mask |= VR_RULE_CAR_CLASS;
    if (b->performance_index < 100 || b->performance_index > 999) mask |= VR_RULE_PERFORMANCE_IDX;
    // Front and rear widths are checked independently: they are allowed to differ.
    if (!(std::isfinite(b->tire_width_front_mm) && b->tire_width_front_mm > 0.0 && b->tire_width_front_mm < 1000.0)) {
        mask |= VR_RULE_TIRE_WIDTH_FRONT;
    }
    if (!(std::isfinite(b->tire_width_rear_mm) && b->tire_width_rear_mm > 0.0 && b->tire_width_rear_mm < 1000.0)) {
        mask |= VR_RULE_TIRE_WIDTH_REAR;
    }
    if (!(finite_pos(b->weight_kg) && b->weight_kg < 20000.0)) mask |= VR_RULE_WEIGHT;
    if (!(std::isfinite(b->front_weight_pct) && b->front_weight_pct > 0.0 && b->front_weight_pct < 100.0)) {
        mask |= VR_RULE_FRONT_WEIGHT_PCT;
    }
    *out_rule_mask = mask;
    return mask == 0 ? VR_OK : VR_ERR_INVALID_BUILD;
}
