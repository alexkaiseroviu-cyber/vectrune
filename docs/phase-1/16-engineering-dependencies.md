# 16 — Recommended Engineering Dependencies and Tools

Status: **recommendations, not adopted.** Each must be checked for license and maintenance before adoption (the license names below are expected and must be verified at adoption). Nothing listed here is installed or tested in this environment except Python 3 and Pillow (used for the logo).

## Core engine (C++)

| Item | Purpose | Why | Expected license (verify) | Status |
|---|---|---|---|---|
| C++17 | Language for the core | Determinism, performance, cross-platform | ISO standard | Recommended |
| CMake | Build system | Standard for C++ across iOS, Android, desktop | BSD-3-Clause (verify) | Recommended |
| Catch2 or GoogleTest | Unit tests | Mature test frameworks | BSL-1.0 (Catch2); BSD-3-Clause (GoogleTest) (verify) | Choose at P4 |
| AddressSanitizer / UBSan | Memory and undefined behavior checks | Catch errors in the core | Part of compilers | Recommended |
| libFuzzer | Fuzzing the telemetry parser | Parser robustness | Part of LLVM | Recommended for P12 |
| clang-format | Code formatting | Consistency | Apache-2.0 with LLVM exception (verify) | Recommended |
| clang-tidy | Static analysis | Catch common defects | Part of LLVM | Recommended |

## Data tooling (Python)

| Item | Purpose | Why | Expected license (verify) | Status |
|---|---|---|---|---|
| Python 3.11+ | Validators and build scripts | Available here | PSF (verify) | Available in this environment (3.14) |
| jsonschema | JSON Schema validation | Standard implementation of draft 2020-12 | MIT (verify) | Recommended |
| pytest | Test runner for tools | Simple, widely used | MIT (verify) | Recommended |
| Pillow | Image generation (logo, screenshots) | Used for logo PNG preview | HPND (verify) | Used in Phase 1 |

## Mobile (iOS first)

| Item | Purpose | Why | Expected license | Status |
|---|---|---|---|---|
| Xcode and Swift | App and UI | Native iOS | Apple developer terms | Recommended |
| SwiftUI | UI framework | Native, accessible | Apple | Recommended |
| XCTest | App tests | Native | Apple | Recommended |
| SwiftLint | Swift linting | Consistency | MIT (verify) | Recommended |
| SwiftFormat | Swift formatting | Consistency | MIT (verify) | Recommended |
| SQLite (system library) | Local user store | Standard, reliable | Public domain | Recommended |
| GRDB or SwiftData | Swift access to SQLite | Choose at P6 | MIT (GRDB, verify); Apple (SwiftData) | Choose at P6 |

## Infrastructure and CI

| Item | Purpose | Why | Status |
|---|---|---|---|
| GitHub Actions | CI | Used in other projects in this workspace | Recommended |
| macOS runners | iOS build and tests | Required for iOS | Recommended |
| Dependabot or equivalent | Dependency update alerts | Security | Recommended |
| Signed data packages (key management) | Trusted data updates | Integrity | Decide at P15 |

## Documentation and diagrams

| Item | Purpose | Status |
|---|---|---|
| Markdown | Documentation | In use |
| Mermaid | Diagrams in Markdown | In use; not rendered in this environment (syntax checked by inspection) |
| ADR folder (`docs/adr/`) | Decision records | Created in this phase; first entry at P2 |

## Research and telemetry references (not dependencies)
These were studied, not adopted. Their code is not to be copied without license review.
- Telemetry tools: fh6-tuner (MIT) [R19], ForzaTuningAdvisor (MIT) [R20], PadForge [R36], Forza-Telemetry-Export [R37], OpenRacing [R17], Horizon_FSD [R18].

## Tools needed for benchmarking (P11)
- A capture tool for Data Out (the team's own, written against the official doc).
- Screen recording on the test device.
- A spreadsheet or notebook for the statistics (with reproducible scripts).

## Not recommended
- Cross-platform UI frameworks for v1 (see `09`).
- Any tool that reads game memory or injects input.
- Third-party tuning data sources without written permission.
