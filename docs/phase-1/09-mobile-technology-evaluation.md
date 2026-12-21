# 09 — Mobile Technology Evaluation

## Requirements that drive the choice
1. Premium native iOS feel (first platform).
2. Shared deterministic core (C++), called from the UI.
3. Offline operation and local storage.
4. Reliable builds and testing from the team's existing tooling.
5. Later Android support without rewriting the core.
6. Accessibility (VoiceOver, Dynamic Type).
7. Compatibility with an AI-assisted development workflow.

## Candidates

| Option | UI quality | Native interaction | Performance | C++ integration | iOS support | Android support | Store readiness | Build reliability | Testing | Scalability | Notes |
|---|---|---|---|---|---|---|---|---|---|---|---|
| SwiftUI + C++ core via C ABI (iOS) | Excellent | Native | Excellent | Direct (Objective-C++ or Swift C interop) | First-class | Not applicable | Standard | Standard Xcode | XCTest + core unit tests | Core reusable on Android | Team already uses this pattern in other projects in this workspace (AVIRA, TRIOMESH) [VF] |
| Kotlin + Jetpack Compose + C++ core via JNI (Android) | Excellent | Native | Excellent | JNI | Not applicable | First-class | Standard | Gradle | JUnit | Core reusable | Later phase |
| Kotlin Multiplatform for shared logic | Good | Native UI per platform | Good | Via cgo-like bridging; C++ integration is weaker than direct C ABI | Good | Good | Standard | Medium | Good | Good | Adds a second shared-language decision |
| Flutter | Excellent | Good, not fully native | Good | Possible via FFI; more moving parts | Good | Good | Standard | Medium | Good | Good | Adds Dart; FFI debugging cost |
| React Native | Good | Good | Adequate | Possible via JSI or native modules; more layers | Good | Good | Standard | Medium-high (native module maintenance) | Jest and native tests | Medium | Team's past migration from RN to native is a signal against adding RN |
| Native-only per platform (no shared core) | Excellent | Native | Excellent | None | Good | Good | Standard | Simple per platform | Duplicate tests | Poor (duplicated logic) | Violates determinism and reuse requirement |

## Recommendation (provisional)
- **Primary stack for v1: SwiftUI on iOS, calling a C++17 core through a C ABI.**
- **Android later: Kotlin + Compose with the same core via JNI.** Android is not in v1 scope.
- Rejected for v1: React Native (adds a bridge layer the core does not need), Flutter (adds Dart without a clear gain over native UI), Kotlin Multiplatform for logic (duplicates what the C++ core already provides).

Why provisional: the recommendation rests on documented requirements and on the team's prior native work in this workspace. It has not been benchmarked in this project. The P6 shell spike must confirm that the C ABI, build, and test flow work on device before the decision is final.

## Assumptions
- [EA] The team can maintain Xcode, Swift, and C++ tooling.
- [EA] iOS is the first release platform. (User intent for Android is not confirmed.)
- [EA] The core stays under the size where compile time is acceptable; to verify in P4.

## Risks
- C ABI surface drift between core and app. Mitigation: ABI tests and versioned headers.
- App Store review of a game-related utility. Mitigation: no game assets; clear disclaimers; trademark-safe naming.
- Memory safety in C++ core. Mitigation: sanitizers in CI and a fuzz target for the telemetry parser.

## Decision record
Final stack decision is due at the end of P6 spike, based on: build time, test time, binary size, and any blocking issues found on device. Recorded in `docs/adr/` (folder created in this phase) when made.
