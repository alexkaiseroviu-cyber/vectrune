#include "vectrune/vectrune.h"

#include <cstring>

extern "C" vr_status vr_value_result_make(double value, vr_unit unit, const char* setting_key,
                                          uint32_t reason_id, vr_provenance_status provenance,
                                          vr_confidence confidence, vr_value_result* out) {
    if (!out || !setting_key) return VR_ERR_NULL_ARG;
    if (std::strlen(setting_key) == 0 || std::strlen(setting_key) >= sizeof(out->setting_key)) {
        return VR_ERR_BAD_ARG;
    }
    if (reason_id == 0 || provenance == VR_PROV_UNKNOWN) return VR_ERR_NO_EXPLANATION;
    if (confidence < VR_CONF_LOW || confidence > VR_CONF_HIGH) return VR_ERR_BAD_ARG;
    // Zero the whole record, including any alignment padding, so callers can
    // compare structs byte-for-byte (determinism tests rely on this).
    std::memset(out, 0, sizeof(*out));
    out->value = value;
    out->unit = static_cast<int32_t>(unit);
    out->reason_id = reason_id;
    out->rule_mask = 0;
    out->provenance_status = static_cast<int32_t>(provenance);
    out->confidence = static_cast<int32_t>(confidence);
    std::memset(out->setting_key, 0, sizeof(out->setting_key));
    std::memcpy(out->setting_key, setting_key, std::strlen(setting_key));
    return VR_OK;
}
