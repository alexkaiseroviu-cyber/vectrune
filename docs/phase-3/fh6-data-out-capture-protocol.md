# FH6 Data Out Capture Protocol

Purpose: confirm the packet size (324 bytes per official doc), the port behavior, and the CarOrdinal value. Official reference: docs/phase-1/references.md R7.

## Steps
1. In-game: Settings > HUD and Gameplay > Data Out = On. Data Out IP Address = your computer's LAN IP (or 127.0.0.1 if the capture runs on the same machine as the game; Xbox/PS5 cannot target 127.0.0.1). Data Out IP Port = 5400 (outside the 5200-5300 range the official doc says to avoid).
2. On the computer, run a UDP listener on that port and save raw packets with timestamps (a short script is fine; not yet written in this repo).
3. Drive for 60 seconds on a road, then pause. Stop the capture.
4. Send the capture file and the game build label shown in the game's settings.

## What we need back
- Total packet count and the length of every packet (expect 324 bytes only).
- The CarOrdinal value for the car driven (location of the field: see docs/phase-1/10-database-architecture.md).
- Whether any packet arrived while in the menu (the official doc says none should).

## Why this matters
The official doc and third-party sources disagree on packet sizes (RK-04, R17, R18). This capture is the only way to settle it.
