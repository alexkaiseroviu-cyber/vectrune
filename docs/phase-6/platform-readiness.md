# Vectrune — Platform Readiness (Phase 6)

Official Apple and Android developer resource utilization.  
No native builds have been executed in this environment. No compliance or store-readiness is claimed.

## Apple (iOS)

### C++ Engine Integration
- Official Swift C++ interoperability is available in Swift 5.9+ / Xcode 15+.  
  Enable via Xcode Build Setting: **C++ and Objective-C Interoperability** → `C++ / Objective-C++`.  
  Sources:  
  - https://developer.apple.com/documentation/swift/callingapisacrosslanguageboundaries  
  - https://developer.apple.com/videos/play/wwdc2023/10172/  
  - https://www.swift.org/documentation/cxx-interop/
- Minimum deployment for C++ reference types: iOS 16.4.  
  Source: https://www.swift.org/documentation/cxx-interop/status/
- Alternative thin layer: Objective-C++ wrapper exposing a pure C or Objective-C interface that calls the existing version-1 C ABI (`core/include/vectrune/vectrune.h`). This keeps the engine platform-independent and avoids bidirectional interop complexity.
- Decision: Prefer the existing C ABI as the stable boundary. A thin Swift/ObjC++ bridge calls it. Direct Swift↔C++ interop is acceptable later if the minimum OS is iOS 16.4+.

### Lifecycle
- Use scene-based lifecycle (`UISceneDelegate` / SwiftUI `Scene`) on iOS 13+.  
  Source: https://developer.apple.com/documentation/uikit/managing-your-app-s-life-cycle
- State restoration uses `NSUserActivity` per scene.  
  Source: https://developer.apple.com/documentation/uikit/restoring-your-app-s-state

### Storage
- App-specific persistent data: `FileManager.default.urls(for: .applicationSupportDirectory, in: .userDomainMask)`.  
  Sources:  
  - https://developer.apple.com/documentation/foundation/url/applicationsupportdirectory  
  - https://developer.apple.com/documentation/uikit/performing-one-time-setup-for-your-app
- Decision: Store saved tunes and configuration JSON under Application Support. Do not use Documents for internal engine state.

### Accessibility
- SwiftUI provides default accessibility for standard controls. Add explicit `accessibilityLabel` / `accessibilityValue` for custom tuning controls.  
  Source: https://developer.apple.com/documentation/swiftui/accessibility-fundamentals
- Decision: Every interactive tuning parameter and action button must expose a clear accessibility label and value. Test with VoiceOver before claiming accessibility.

## Android

### C++ Engine Integration
- Official path: Android NDK + CMake + JNI.  
  Sources:  
  - https://developer.android.com/ndk/guides  
  - https://developer.android.com/studio/projects/add-native-code  
  - https://developer.android.com/ndk/guides/jni-tips
- C++ standard: Set `CMAKE_CXX_STANDARD` to 17. Use `libc++` (only full STL since NDK r18).  
  Source: https://developer.android.com/ndk/guides/cpp-support
- JNI rules for a thin layer:
  - Minimize marshalling and call frequency.
  - Register methods with `RegisterNatives` in `JNI_OnLoad`.
  - Do not share `JNIEnv` across threads; attach/detach native threads properly.
  - Do not throw C++ exceptions across the JNI boundary.
  - Keep the JNI surface small and centralized.
- Decision: Expose only the version-1 C ABI through a thin JNI wrapper. Do not call C++ classes directly from Kotlin.

### Lifecycle
- Honor Activity lifecycle callbacks (`onCreate` / `onStart` / `onResume` / `onPause` / `onStop` / `onDestroy`).  
  Source: https://developer.android.com/guide/components/activities/activity-lifecycle
- Process may be killed after `onStop`. Persist critical configuration before backgrounding.
- Decision: Save current vehicle configuration and unsaved tune state in `onPause` / `onStop`.

### Storage
- App-private persistent files: `context.filesDir` (or `getFilesDir()`).  
  Sources:  
  - https://developer.android.com/training/data-storage/app-specific  
  - https://developer.android.com/guide/topics/data/data-storage
- Lightweight preferences: Preferences DataStore (preferred over SharedPreferences).  
  Source: https://developer.android.com/topic/libraries/architecture/datastore
- Decision: Saved tunes as JSON files under `filesDir`. Small settings via DataStore.

### Accessibility
- Provide `contentDescription` (or Compose `contentDescription`) on every interactive control that lacks visible text.  
  Source: https://developer.android.com/guide/topics/ui/accessibility/views/principles-views
- Decision: All custom tuning controls must supply a content description. Test with TalkBack.

## Cross-platform decisions

1. The C++17 engine and version-1 C ABI remain the single source of truth for calculations. Platform layers are thin callers only.
2. No new Apple or Google frameworks are introduced solely for the engine. Storage and lifecycle use platform-standard APIs.
3. Minimum supported OS versions will be set only after confirming C++ interop and NDK requirements against actual toolchains.
4. Platform readiness is ongoing. Current status:
   - iOS native build: **NOT VERIFIED**
   - Android native build: **NOT VERIFIED**
   - Store submission: **NOT CLAIMED**
   - Accessibility: **NOT VERIFIED** (requires device testing with VoiceOver / TalkBack)

## References
- Apple: developer.apple.com/documentation, developer.apple.com/videos (WWDC23 Mix Swift and C++)
- Android: developer.android.com/ndk, developer.android.com/guide/components/activities/activity-lifecycle, developer.android.com/ndk/guides/jni-tips
