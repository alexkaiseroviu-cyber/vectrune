# Vectrune design system

Implemented in the browser app on `vibe/verified-tuning-data-9d2fd0`.
This is not a mockup. Tokens live in `app/src/styles/tokens.css` and are used by `app/src/styles/app.css`.

## Color

| Token | Hex | Use |
|---|---|---|
| background.primary | #000000 | App background |
| background.secondary | #080808 | Secondary areas |
| surface.primary | #111111 | Cards and panels |
| surface.secondary | #1A1A1A | Controls |
| surface.tertiary | #242424 | Active surfaces |
| border.subtle | #262626 | Card borders |
| border.strong | #3A3A3A | Stronger outlines |
| text.primary | #FFFFFF | Headings and values |
| text.secondary | #B3B3B3 | Supporting text |
| text.tertiary | #777777 | Metadata |
| text.disabled | #505050 | Disabled |
| status.positive | #30D158 | Supported positive outcome only |
| status.negative | #FF453A | Supported negative outcome only |
| status.warning | #FF9F0A | Uncertainty, unverified |
| status.neutral | #A1A1AA | Unchanged or unknown |
| status.info | #64D2FF | Technical notices |

Green and red are not applied to ordinary numbers. Compare deltas stay neutral because the engine has no measured baseline.

Severity scale (green → lime → yellow → orange → red) is defined but not applied to tune values. No metric in the current engine supports that interpretation.

## Typography

- UI: system stack (SF Pro / Segoe UI / system-ui). No extra font dependency.
- Readouts: `ui-monospace` with tabular numerals.
- Precision is not invented. Integers stay integers; other values are rounded to two decimals.

## Components in use

- StatusBadge
- ValueReadout
- Banner
- EmptyState
- Segmented game selector
- Category tabs
- Bottom navigation
- Vehicle picker card
- Compare rows
- Generate action

States implemented: default, active/selected, disabled, focus-visible, empty, warning, info, unavailable.

## Not implemented

- Charts
- Before/after with real deltas
- Customize sliders that edit calculated values
- Upgrade surfaces
- Native iOS/Android theme variants

iOS and Android builds were not run.
