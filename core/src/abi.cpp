#include "vectrune/vectrune.h"

extern "C" uint32_t vr_abi_version(void) { return VR_ABI_VERSION; }

extern "C" const char* vr_status_string(vr_status status) {
    switch (status) {
        case VR_OK: return "ok";
        case VR_ERR_NULL_ARG: return "null argument";
        case VR_ERR_UNIT: return "unit error (unknown unit or dimension mismatch)";
        case VR_ERR_BELOW_MIN: return "below minimum";
        case VR_ERR_ABOVE_MAX: return "above maximum";
        case VR_ERR_OFF_STEP: return "not on the step grid";
        case VR_ERR_BAD_RANGE: return "invalid range (min >= max or step <= 0)";
        case VR_ERR_INVALID_BUILD: return "invalid build (see rule mask)";
        case VR_ERR_NONFINITE: return "non-finite input";
        case VR_ERR_BAD_ARG: return "bad argument";
        case VR_ERR_NO_EXPLANATION: return "missing explanation or provenance";
    }
    return "unknown status";
}

extern "C" const char* vr_rule_id(uint32_t bit_index) {
    switch (bit_index) {
        case 0: return "VR-BUILD-001";
        case 1: return "VR-BUILD-002";
        case 2: return "VR-BUILD-003";
        case 3: return "VR-BUILD-004";
        case 4: return "VR-BUILD-005";
        case 5: return "VR-BUILD-006";
        case 6: return "VR-BUILD-007";
    }
    return "";
}
