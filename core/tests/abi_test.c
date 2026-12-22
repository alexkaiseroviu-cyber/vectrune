/* Compiles the public header as plain C (C11) and exercises the ABI from C. */
#include "vectrune/vectrune.h"

#include <math.h>
#include <stdio.h>
#include <string.h>

static int failures = 0;
#define CHECK(cond)                                                    \
    do {                                                               \
        if (!(cond)) {                                                 \
            ++failures;                                                \
            fprintf(stderr, "FAIL %s:%d: %s\n", __FILE__, __LINE__, #cond); \
        }                                                              \
    } while (0)

int main(void) {
    double out = 0.0;
    vr_build b;
    uint32_t mask = 99;
    vr_value_result r;

    CHECK(vr_abi_version() == VR_ABI_VERSION);
    CHECK(vr_convert(1.0, VR_UNIT_LB, VR_UNIT_KG, &out) == VR_OK);
    CHECK(fabs(out - 0.45359237) < 1e-12);
    CHECK(vr_convert(1.0, VR_UNIT_LB, VR_UNIT_M, &out) == VR_ERR_UNIT);
    CHECK(vr_check_range(10.0, 1.0, 65.0, 1.0) == VR_OK);
    CHECK(vr_check_range(10.5, 1.0, 65.0, 1.0) == VR_ERR_OFF_STEP);

    memset(&b, 0, sizeof b);
    b.drivetrain = VR_DRIVE_AWD;
    b.car_class = 2;
    b.performance_index = 400;
    b.tire_width_front_mm = 225;
    b.tire_width_rear_mm = 225;
    b.weight_kg = 1400;
    b.front_weight_pct = 55;
    CHECK(vr_validate_build(&b, &mask) == VR_OK && mask == 0);
    b.performance_index = 5;
    CHECK(vr_validate_build(&b, &mask) == VR_ERR_INVALID_BUILD && mask == VR_RULE_PERFORMANCE_IDX);
    CHECK(strcmp(vr_rule_id(2), "VR-BUILD-003") == 0);

    CHECK(vr_value_result_make(1400.0, VR_UNIT_KG, "mass", 7, VR_PROV_ESTIMATE, VR_CONF_LOW, &r) == VR_OK);
    CHECK(vr_value_result_make(1400.0, VR_UNIT_KG, "mass", 0, VR_PROV_ESTIMATE, VR_CONF_LOW, &r) == VR_ERR_NO_EXPLANATION);

    {
        vr_calibration cal;
        vr_baseline_tune tune;
        b.performance_index = 400; /* restore after the invalid-build check above */
        CHECK(vr_calibration_placeholder(VR_DISC_ROAD_TRACK, &cal) == VR_OK);
        CHECK(vr_baseline_tune_generate(&b, &cal, &tune) == VR_OK);
        CHECK(fabs(tune.arb_front.value + tune.arb_rear.value - 1.0) < 1e-9);
        CHECK(tune.diff_accel.reason_id != 0);
        CHECK(tune.camber_rear.provenance_status == VR_PROV_ESTIMATE);
        CHECK(vr_calibration_placeholder((vr_discipline)42, &cal) == VR_ERR_BAD_ARG);
    }

    printf("abi tests (C11): %s (%d failures)\n", failures ? "FAILED" : "ok", failures);
    return failures ? 1 : 0;
}
