# ADR 0001: Core language and ABI

Status: Accepted for Phase 2. Mobile measurements still pending (P6).

## Context
The tuning engine must be deterministic, testable, shareable across iOS and later Android, and free of UI and network code (`07-tuning-engine-architecture.md`).

## Decision
- Core library in C++17, built with CMake.
- Public interface is a C ABI (`core/include/vectrune/vectrune.h`), version 1. No exceptions cross it.
- Core has no third-party dependencies in Phase 2. Tests use a small in-repo runner. A framework (Catch2 or GoogleTest) can be adopted later if the test count makes the in-repo runner a burden.

## Alternatives considered
- Swift-only core: simple on iOS, but needs a rewrite for Android.
- Rust core: memory-safe, good FFI. Not chosen because the team's existing native projects in this workspace use C++ and a C ABI, and the Phase 2 scope does not need Rust-specific features.
- Cloud calculation: violates the offline requirement (NFR, `03`).

## Measurements (this container only, Debian, g++ 14.2, CMake 3.31)
| Build | Configure | Build | Tests |
|---|---|---|---|
| Release | 0.64 s | 1.33 s | 212 checks, 2 ctest targets pass (0.21 s) |
| Debug + ASan + UBSan | 0.29 s | 1.12 s | 212 checks pass (2.63 s) |

These numbers only show the core is cheap to build today. They do not measure an iOS build or device performance. Those are the P6 spike's job.

## Consequences
- Every engine function is a pure function of its inputs. Determinism is tested (1,000 runs, FNV-1a over raw bytes).
- The ABI version is fixed at 1 until the P6 shell is working. Changes need a version bump and a migration note.
- Build verification of the sanitizer config was confirmed with a canary (deliberate heap overflow detected).
