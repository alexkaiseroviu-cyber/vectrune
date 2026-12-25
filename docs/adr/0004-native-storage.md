# ADR 0004 — Native storage

## Context

The browser shell stores saved sessions in `localStorage` (`vectrune.sessions.v1`).
That is not a native store. The app targets iOS and Android, and Phase 6 already
recorded platform storage rules. This note compares official options and keeps
the decision.

No iOS or Android build was run for this investigation.

## Decision

- Small settings: iOS `UserDefaults` / SwiftUI `AppStorage`. Android Preferences DataStore.
- Saved tunes and session JSON: iOS Application Support. Android `context.filesDir`.
- Do not use Documents (iOS) or shared storage (Android) for internal engine state.
- Do not adopt SwiftData, Core Data, or Room until a native app exists and queries need them.
- Keep `localStorage` only for the browser shell.

## Why

Apple documents Application Support for support files the app needs but should
not expose as user documents. Those files are backed up.

https://developer.apple.com/documentation/foundation/url/applicationsupportdirectory
https://developer.apple.com/documentation/foundation/using-the-file-system-effectively

Apple documents UserDefaults for small settings, not for collections of records.

https://developer.apple.com/documentation/foundation/settings

Android documents app-specific storage (`filesDir`) for private files, Preferences
DataStore for key-value settings, and Room for structured, queryable data.

https://developer.android.com/training/data-storage/app-specific
https://developer.android.com/topic/libraries/architecture/datastore
https://developer.android.com/training/data-storage/room

Current data is a small list of JSON sessions. Files are enough. A database
would add a framework with no native app to use it.

## Consequences

- Gains: matches existing `docs/phase-6/platform-readiness.md`. No new engine dependency.
- Gives up: no cross-device sync, no SQL queries, no native implementation yet.
- Browser sessions do not transfer to a future native store until an importer is written.

## Alternatives rejected

- UserDefaults / SharedPreferences for full tune JSON. Wrong size and type.
- Documents directory or shared storage. Exposes internal state.
- SwiftData / Core Data / Room now. No native app, no query need, no verified build.
- iCloud / Drive sync. Not requested, and no account system exists.
