# Vectrune C ABI (version 1)

Public interface defined in `core/include/vectrune/vectrune.h`.  
All functions are pure. No exceptions cross the boundary. Strings returned by the library are static and must not be freed. Output parameters are written only on `VR_OK` unless noted.

## Status codes

| Code | Meaning |
|---|---|
| `VR_OK` | Success |
| `VR_ERR_NULL_ARG` | Required pointer was null |
| `VR_ERR_UNIT` | Unknown unit or dimension mismatch |
| `VR_ERR_BELOW_MIN` | Value below allowed minimum |
| `VR_ERR_ABOVE_MAX` | Value above allowed maximum |
| `VR_ERR_OFF_STEP` | Value not aligned to step |
| `VR_ERR_BAD_RANGE` | Invalid range definition |
| `VR_ERR_INVALID_BUILD` | Build failed one or more rules |
| `VR_ERR_NONFINITE` | Non-finite numeric input |
| `VR_ERR_BAD_ARG` | Other invalid argument |
| `VR_ERR_NO_EXPLANATION` | Requested explanation unavailable |

---

### `vr_status_string`

Purpose: Return a static human-readable description of a status code.

Parameters:
- `status` (`vr_status`)

Response:
- `const char*` — never null; points to static storage

Example:
```c
const char* msg = vr_status_string(VR_ERR_UNIT);
```

Errors / edge cases:
- Unknown enum values return a generic string; they do not crash.

---

### `vr_convert`

Purpose: Convert a numeric value between compatible units.

Parameters:
- `value` (`double`)
- `from` (`vr_unit`)
- `to` (`vr_unit`)
- `out` (`double*`) — written only on success

Response:
- `vr_status`
- On `VR_OK`, `*out` contains the converted value

Example:
```c
double watts;
vr_status st = vr_convert(500.0, VR_UNIT_HP, VR_UNIT_W, &watts);
// st == VR_OK → watts ≈ 372849.9
```

Errors / edge cases:
- `VR_ERR_NULL_ARG` if `out` is null
- `VR_ERR_UNIT` if units are incompatible or unknown
- `VR_ERR_NONFINITE` if `value` is NaN or Inf
- Note: `VR_UNIT_HP` uses mechanical horsepower; Forza’s own HP definition is unverified

---

### `vr_check_range`

Purpose: Test whether a value lies inside a closed range and aligns to a step.

Parameters:
- `value` (`double`)
- `min` (`double`)
- `max` (`double`)
- `step` (`double`)

Response:
- `vr_status`

Example:
```c
vr_status st = vr_check_range(2.5, 1.0, 5.0, 0.5);
// st == VR_OK
```

Errors / edge cases:
- `VR_ERR_BELOW_MIN`, `VR_ERR_ABOVE_MAX`, `VR_ERR_OFF_STEP`
- `VR_ERR_BAD_RANGE` if min > max or step ≤ 0
- `VR_ERR_NONFINITE` on non-finite inputs

---

### `vr_validate_build`

Purpose: Validate a vehicle build against known rules and return a bitmask of failures.

Parameters:
- `build` (`const vr_build*`)
- `out_rule_mask` (`uint32_t*`) — written on both success and `VR_ERR_INVALID_BUILD`

Response:
- `vr_status`
- On failure, `*out_rule_mask` contains the failed-rule bits (0 on success)

Example:
```c
uint32_t mask = 0;
vr_status st = vr_validate_build(&build, &mask);
if (st == VR_ERR_INVALID_BUILD) {
    // inspect mask with vr_rule_id()
}
```

Errors / edge cases:
- `VR_ERR_NULL_ARG` if either pointer is null
- `VR_ERR_INVALID_BUILD` when one or more rules fail
- Unknown vehicle or upgrade IDs are reported as rule failures

---

### `vr_value_result_make`

Purpose: Construct a labeled result value carrying unit, setting key, provenance, and confidence.

Parameters:
- `value` (`double`)
- `unit` (`vr_unit`)
- `setting_key` (`const char*`)
- additional provenance / confidence arguments (see header)

Response:
- `vr_status`

Errors / edge cases:
- `VR_ERR_NULL_ARG` on null pointers
- `VR_ERR_NO_EXPLANATION` if a required explanation cannot be produced
- Experimental heuristics must be created with `VR_PROV_ESTIMATE` and `VR_CONF_LOW`

---

### `vr_baseline_tune_generate`

Purpose: Produce a baseline tune from a build and calibration placeholder.

Parameters:
- `build` (`const vr_build*`)
- `calib` (`const vr_calibration*`)
- output structure (see header)

Response:
- `vr_status`

Errors / edge cases:
- Returns estimates only; results are not verified
- `VR_ERR_INVALID_BUILD` if the build is invalid
- Missing calibration data yields low-confidence outputs

---

## Notes

- ABI version is fixed at 1.
- No function allocates memory that the caller must free.
- Community pilot data and experimental heuristics remain low-confidence until second-checked or measured.
- Full struct layouts are in `core/include/vectrune/vectrune.h`.
