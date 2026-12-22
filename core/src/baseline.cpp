#include "vectrune/vectrune.h"

#include <cmath>
#include <cstring>

namespace {

// PLACEHOLDER calibration rows. These encode rough community-style priors per
// discipline ONLY as structure-preserving biases. None is a verified game value.
struct CalibRow {
    double arb, spring, rebound, bump, brake, camf, camr, acc, dec;
};

const CalibRow kPlaceholder[6] = {
    /* ROAD_TRACK */ { 0.00,  0.00,  0.03,  0.00, 0.10, 0.35, 0.30, 0.55, 0.25},
    /* TOUGE       */ {-0.03,  0.00,  0.02,  0.01, 0.10, 0.40, 0.35, 0.60, 0.25},
    /* DRAG        */ { 0.00,  0.00,  0.00,  0.00, 0.12, 0.15, 0.15, 0.95, 0.10},
    /* DRIFT       */ {-0.08,  0.00, -0.02,  0.02, 0.10, 0.45, 0.55, 0.80, 0.10},
    /* RALLY       */ {-0.02,  0.00,  0.00,  0.02, 0.08, 0.25, 0.25, 0.50, 0.20},
    /* OFFROAD     */ {-0.02,  0.00, -0.02,  0.00, 0.08, 0.20, 0.20, 0.45, 0.15},
};

double clampd(double v, double lo, double hi) { return v < lo ? lo : (v > hi ? hi : v); }

bool finite_between(double v, double lo, double hi) { return std::isfinite(v) && v > lo && v < hi; }

}  // namespace

extern "C" vr_status vr_calibration_placeholder(vr_discipline d, vr_calibration* out) {
    if (!out) return VR_ERR_NULL_ARG;
    if (d < VR_DISC_ROAD_TRACK || d > VR_DISC_OFFROAD) return VR_ERR_BAD_ARG;
    const CalibRow& r = kPlaceholder[d];
    out->version = VR_CALIBRATION_VERSION;
    out->arb_front_bias = r.arb;
    out->spring_front_bias = r.spring;
    out->rebound_front_bias = r.rebound;
    out->bump_front_bias = r.bump;
    out->brake_front_bias = r.brake;
    out->camber_front_pos = r.camf;
    out->camber_rear_pos = r.camr;
    out->diff_accel_lock = r.acc;
    out->diff_decel_lock = r.dec;
    return VR_OK;
}

namespace {

vr_status make_share(double v, vr_reason reason, const char* key, vr_value_result* out) {
    return vr_value_result_make(v, VR_UNIT_RATIO, key, reason, VR_PROV_ESTIMATE, VR_CONF_LOW, out);
}

vr_status fill_pair(double front, vr_reason reason, const char* fkey, const char* rkey,
                    vr_value_result* f, vr_value_result* r) {
    const vr_status s = make_share(front, reason, fkey, f);
    if (s != VR_OK) return s;
    return make_share(1.0 - front, reason, rkey, r);
}

}  // namespace

extern "C" vr_status vr_baseline_tune_generate(const vr_build* b, const vr_calibration* c,
                                               vr_baseline_tune* t) {
    if (!b || !c || !t) return VR_ERR_NULL_ARG;
    if (c->version != VR_CALIBRATION_VERSION) return VR_ERR_BAD_ARG;
    // Deterministic output: start from a zeroed record on every call.
    std::memset(t, 0, sizeof(*t));

    const double kBiasLo = -0.5, kBiasHi = 0.5;
    const double biases[5] = {c->arb_front_bias, c->spring_front_bias, c->rebound_front_bias,
                              c->bump_front_bias, c->brake_front_bias};
    for (double x : biases) {
        if (!std::isfinite(x) || x < kBiasLo || x > kBiasHi) return VR_ERR_BAD_ARG;
    }
    if (!finite_between(c->camber_front_pos, 0.0, 1.0) || !finite_between(c->camber_rear_pos, 0.0, 1.0)) {
        return VR_ERR_BAD_ARG;
    }
    if (!finite_between(c->diff_accel_lock, 0.0, 1.0) || !finite_between(c->diff_decel_lock, 0.0, 1.0)) {
        return VR_ERR_BAD_ARG;
    }

    uint32_t mask = 0;
    const vr_status vbuild = vr_validate_build(b, &mask);
    if (vbuild != VR_OK) return vbuild;

    // Structure: front share follows the static front axle load fraction,
    // trimmed by the calibration bias, clamped to keep both axles meaningful.
    const double base = b->front_weight_pct / 100.0;
    const double kMin = 0.02, kMax = 0.98;

    vr_status s = VR_OK;
    const struct { double bias; vr_reason reason; const char* fk; const char* rk; } pairs[5] = {
        {c->arb_front_bias,     VR_REASON_ARB,     "arb.front",     "arb.rear"},
        {c->spring_front_bias,  VR_REASON_SPRING,  "spring.front",  "spring.rear"},
        {c->rebound_front_bias, VR_REASON_DAMPING, "rebound.front", "rebound.rear"},
        {c->bump_front_bias,    VR_REASON_DAMPING, "bump.front",    "bump.rear"},
        {c->brake_front_bias,   VR_REASON_BRAKE,   "brake.front",   "brake.rear"},
    };
    const struct { vr_value_result* f; vr_value_result* r; } dest[5] = {
        {&t->arb_front, &t->arb_rear},
        {&t->spring_front, &t->spring_rear},
        {&t->rebound_front, &t->rebound_rear},
        {&t->bump_front, &t->bump_rear},
        {&t->brake_front, &t->brake_rear},
    };
    for (int i = 0; i < 5 && s == VR_OK; ++i) {
        s = fill_pair(clampd(base + pairs[i].bias, kMin, kMax), pairs[i].reason,
                      pairs[i].fk, pairs[i].rk, dest[i].f, dest[i].r);
    }
    if (s != VR_OK) return s;
    if ((s = make_share(c->diff_accel_lock, VR_REASON_DIFF, "diff.accel", &t->diff_accel)) != VR_OK) return s;
    if ((s = make_share(c->diff_decel_lock, VR_REASON_DIFF, "diff.decel", &t->diff_decel)) != VR_OK) return s;
    if ((s = make_share(c->camber_front_pos, VR_REASON_CAMBER, "camber.front", &t->camber_front)) != VR_OK) return s;
    return make_share(c->camber_rear_pos, VR_REASON_CAMBER, "camber.rear", &t->camber_rear);
}
