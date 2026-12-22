# Vectrune prototype screens

- **Onboarding:** Placeholder-data disclaimer; skip to Garage. States: initial/success; banner persists.
- **Garage:** saved cars, search, add vehicle, logs. Empty garage CTA. Targets: picker, results, logs.
- **Vehicle picker:** game selector then vehicle list; community placeholder badge. Target: Build input.
- **Build input:** weight/front %, PI, drivetrain, suspension, front/rear tire width, gearing. Inline range errors; calculate leads to tune type.
- **Tune type:** six disciplines with placeholder support flags. Target: simulated calculate/results.
- **Tune results:** tune setting list, value/unit, range indicator, provenance, reason sheet. Unknown shown explicitly. Targets: customize, save/library, diagnosis.
- **Reason sheet:** reason, rule/data IDs, confidence, copy, close.
- **Customize:** five balance sliders, numeric input, +/- buttons, reset, undo (20 max), reset all. Updates in-memory balance.
- **Diagnosis:** symptom then phase then suggestion; Apply routes to customize. Checklist.
- **Test log:** empty/list concept and editable route, conditions, assists, notes, lap time; save demo log.
- **Library:** saved tunes, duplicate, open, delete confirmation, import/export, compare.
- **Compare:** placeholder per-setting diff and changed-only checkbox.
- **Import/export:** unsupported version error with back path; JSON export downloads local file.
- **Settings:** unit/precision/theme/provenance/placeholder toggles and data package missing simulation.

Shared states: placeholder banner; Unknown + unverified; invalid build messages; calculation loading/cancel; unsupported import version; offline/data-package-missing alert. Calculation-error state is represented only by an alert pattern and is not wired to a dedicated control.
