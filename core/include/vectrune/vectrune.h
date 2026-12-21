/*
 * Vectrune core C ABI, version 1.
 *
 * Conventions:
 *  - Every function is pure: no global state, no clock, no randomness.
 *  - No exceptions cross this boundary.
 *  - Output parameters are written only on VR_OK, except where noted.
 *  - Strings returned by the library are static and must not be freed.
 *
 * Unit semantics:
 *  - VR_UNIT_HP is mechanical horsepower (745.69987158227 W). Forza's own
 *    horsepower definition is UNVERIFIED; confirm before shipping power values.
 */
#ifndef VECTRUNE_VECTRUNE_H
#define VECTRUNE_VECTRUNE_H

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define VR_ABI_VERSION 1

typedef enum vr_status {
    VR_OK = 0,
    VR_ERR_NULL_ARG = 1,
    VR_ERR_UNIT = 2,
    VR_ERR_BELOW_MIN = 3,
    VR_ERR_ABOVE_MAX = 4,
    VR_ERR_OFF_STEP = 5,
    VR_ERR_BAD_RANGE = 6,
    VR_ERR_INVALID_BUILD = 7,
    VR_ERR_NONFINITE = 8,
    VR_ERR_BAD_ARG = 9,
    VR_ERR_NO_EXPLANATION = 10
} vr_status;

typedef enum vr_unit {
    VR_UNIT_KG = 0,
    VR_UNIT_LB,
    VR_UNIT_M,
    VR_UNIT_MM,
    VR_UNIT_IN,
    VR_UNIT_KPA,
    VR_UNIT_PSI,
    VR_UNIT_BAR,
    VR_UNIT_MS,
    VR_UNIT_KMH,
    VR_UNIT_MPH,
    VR_UNIT_NM,
    VR_UNIT_LBFT,
    VR_UNIT_W,
    VR_UNIT_KW,
    VR_UNIT_HP
} vr_unit;

typedef enum vr_provenance_status {
    VR_PROV_UNKNOWN = 0,
    VR_PROV_VERIFIED_IN_GAME,
    VR_PROV_VERIFIED_OFFICIAL,
    VR_PROV_OBSERVED_UNCHECKED,
    VR_PROV_LICENSED_UNVERIFIED,
    VR_PROV_COMMUNITY_UNVERIFIED,
    VR_PROV_ESTIMATE
} vr_provenance_status;

typedef enum vr_confidence {
    VR_CONF_LOW = 0,
    VR_CONF_MEDIUM,
    VR_CONF_HIGH
} vr_confidence;

typedef enum vr_drivetrain {
    VR_DRIVE_FWD = 0,
    VR_DRIVE_RWD,
    VR_DRIVE_AWD
} vr_drivetrain;

/* Build validation rule bits. Bit index i maps to rule ID vr_rule_id(i). */
#define VR_RULE_DRIVETRAIN       (1u << 0)  /* VR-BUILD-001 */
#define VR_RULE_CAR_CLASS        (1u << 1)  /* VR-BUILD-002 */
#define VR_RULE_PERFORMANCE_IDX  (1u << 2)  /* VR-BUILD-003 */
#define VR_RULE_TIRE_WIDTH_FRONT (1u << 3)  /* VR-BUILD-004 */
#define VR_RULE_TIRE_WIDTH_REAR  (1u << 4)  /* VR-BUILD-005 */
#define VR_RULE_WEIGHT           (1u << 5)  /* VR-BUILD-006 */
#define VR_RULE_FRONT_WEIGHT_PCT (1u << 6)  /* VR-BUILD-007 */

typedef struct vr_build {
    int32_t  drivetrain;          /* vr_drivetrain */
    int32_t  car_class;           /* Data Out CarClass index, 0..7 */
    int32_t  performance_index;   /* 100..999 */
    double   tire_width_front_mm; /* front and rear may differ */
    double   tire_width_rear_mm;
    double   weight_kg;
    double   front_weight_pct;    /* exclusive 0..100 */
} vr_build;

/* A value that carries its explanation and source class (NFR-02). */
typedef struct vr_value_result {
    double   value;
    int32_t  unit;                /* vr_unit */
    uint32_t reason_id;           /* non-zero; resolved by the app's text table */
    uint32_t rule_mask;           /* validation rules that applied, if any */
    int32_t  provenance_status;   /* vr_provenance_status, never UNKNOWN */
    int32_t  confidence;          /* vr_confidence */
    char     setting_key[64];     /* game setting identifier, NUL-terminated */
} vr_value_result;

uint32_t    vr_abi_version(void);
const char* vr_status_string(vr_status status);
const char* vr_rule_id(uint32_t bit_index);

vr_status vr_convert(double value, vr_unit from, vr_unit to, double* out);

/* Checks value against [min, max] and the grid min + k*step, k integer. */
vr_status vr_check_range(double value, double min, double max, double step);

/* On VR_OK the mask is 0. On VR_ERR_INVALID_BUILD the mask holds failed rules. */
vr_status vr_validate_build(const vr_build* build, uint32_t* out_rule_mask);

/* Fails with VR_ERR_NO_EXPLANATION if reason_id is 0 or provenance is UNKNOWN. */
vr_status vr_value_result_make(double value, vr_unit unit, const char* setting_key,
                               uint32_t reason_id, vr_provenance_status provenance,
                               vr_confidence confidence, vr_value_result* out);

#ifdef __cplusplus
}
#endif

#endif /* VECTRUNE_VECTRUNE_H */
