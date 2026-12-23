# Phase 4 Data Acquisition Notes

## Forza Motorsport (2023)

Public community sources exist but are not officially verified:

- GitHub: AmiralPatate/FM23Data (modelexport.csv) — compiled from Kudos Prime, Forza Fandom, ManteoMax spreadsheet, and manual entry. Values may differ by 1 due to unit conversion/rounding. Classification: community-reported.
- Forza Fandom wiki engine swap lists.
- Community spreadsheets (e.g., Google Sheets engine swaps).

No official Turn 10 vehicle specification database was located for direct import. Telemetry "Data Out" is documented officially (support.forzamotorsport.net) and can be used for direct in-game measurement.

All imported records from community sources must be tagged:
- verification: community_unverified or observed_unchecked
- confidence: low or medium
- source: exact URL + retrieval date
- known_limitations: unit rounding, possible version drift

Do not promote to verified_in_game without second independent in-game check.

## Forza Horizon 6

As of 2026-12, community tuning calculators and meta sites exist (forza.tools, fh6meta.com, etc.), but vehicle specification databases of comparable completeness to FM23 are not confirmed as stable or complete. Mechanics differ from FM2023/FH5. No FH6-specific verified records are included. Features remain explicitly unsupported until direct measurement.

## Pipeline

tools/dataset.py already supports import/export with provenance. A future importer can convert modelexport.csv rows into Vehicle JSON with community_unverified status. No bulk import of unverified data is performed in this phase to avoid presenting estimates as verified.

## Blocked

Real-game validation records require actual gameplay sessions with screenshots, lap times, and telemetry. None were available for this implementation pass.
