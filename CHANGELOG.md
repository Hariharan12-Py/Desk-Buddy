# Changelog

DeskBuddy's development history, grouped by firmware version. This document is descriptive; the V1, V2 and V3 directories are independent sketch versions, not published GitHub Releases.

## Unreleased — current repository

### Added
- Standalone fullscreen V3 browser simulator at [`simulator/index.html`](simulator/index.html).
- Automatic both-eye blinks and occasional left/right winks for the V3 browser face and graphical OLED/TFT display face.
- Text indication of eye state on the V3 I²C character LCD.
- A faster V3 graphical face refresh interval while the face page is selected.
- MIT License and expanded project documentation.
- GitHub Pages deployment workflow for the standalone simulator (requires GitHub Pages configuration by a repository administrator).

### Notes
- The simulator is an offline visual demonstration, not an ESP32 emulator.
- Latest firmware changes have not been verified on physical hardware.
- The existing firmware compilation workflow covers ESP32 builds; a successful build does not verify real display modules or power/wiring.

## V3 — latest experimental firmware

- Animated browser and physical-display expressions.
- Six moods, personality messages, focus-session counter and mood-dependent optional servo motion.
- Pomodoro, clock, reminders, virtual pet, display page selection and phone dashboard.

## V2 — study-feature baseline

- Study timer, virtual pet, reminder, phone-synced clock, multiple display types, optional hardware extras and persistent state.

## V1 — original version

- Initial DeskBuddy interactive desk-companion implementation.

## Release policy

The firmware folders are version labels, not semantic-versioned releases. Until a tested release is published, use the source tree and check [testing limitations](README.md#-testing-and-limitations). See [`docs/RELEASE_NOTES.md`](docs/RELEASE_NOTES.md) for a draft release checklist.
