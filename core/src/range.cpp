#include "vectrune/vectrune.h"

#include <cmath>

extern "C" vr_status vr_check_range(double value, double min, double max, double step) {
    if (!std::isfinite(value) || !std::isfinite(min) || !std::isfinite(max) || !std::isfinite(step)) {
        return VR_ERR_NONFINITE;
    }
    if (!(min < max) || !(step > 0.0)) return VR_ERR_BAD_RANGE;
    // Tolerance scales with magnitude so that exact grid points are accepted.
    const double scale = std::fmax(1.0, std::fmax(std::fabs(min), std::fabs(max)));
    const double eps = 1e-12 * scale;
    if (value < min - eps) return VR_ERR_BELOW_MIN;
    if (value > max + eps) return VR_ERR_ABOVE_MAX;
    const double k = (value - min) / step;
    if (std::fabs(k - std::nearbyint(k)) > 1e-9) return VR_ERR_OFF_STEP;
    return VR_OK;
}
