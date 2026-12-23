# Empirical validation workflow

No session has been run. This is the procedure, not a result.

1. Select the exact vehicle and game build.
2. Record installed upgrades. Empty means stock, and must be explicit.
3. Record the baseline tune from the garage.
4. Record discipline, track, weather, surface, assists, controller.
5. Observe baseline (lap, notes, or Data Out). Do not estimate.
6. Generate the proposed tune. Label it experimental.
7. Apply it in-game. Change only the proposed settings.
8. Observe again under the same conditions.
9. Compare. Set `result_improved` only if both observations exist.
10. A second person sets `status` to `second_checked` before `independently_verified`.

Template: `data/validation/template.json`.
Gate: `python3 tools/validate_validation_session.py <file>`.

The template is rejected. Improvement without both observations is rejected.
`independently_verified` without `second_checked` is rejected.
