# DeskBuddy — Release Notes and Validation

**Status:** Development build / release candidate documentation only. No tagged, hardware-verified GitHub Release is claimed.

## What's included

- V1, V2 and V3 ESP firmware in separate folders.
- V3 animated expressions with blinking and winking.
- Local phone dashboard, study timer, clock, one reminder, virtual pet and optional hardware extras.
- Standalone offline V3 interactive browser simulator in `simulator/index.html`.
- Documentation, MIT License and ESP32 compilation workflow.

## What has been checked

- Earlier GitHub Actions ESP32 compilation runs were reported successful for V1/V2/V3.
- The firmware build workflow is configured to compile multiple display selections and optional-extras configurations.
- **Latest commit status must be checked in GitHub Actions; no hardware compatibility is guaranteed by compilation alone.**

## Before publishing a stable release

- [ ] Verify the latest GitHub Actions build is green.
- [ ] Upload V3 to the actual ESP board.
- [ ] Verify Wi-Fi dashboard, phone clock sync and timer.
- [ ] Check the actual display's Face, Clock, Timer and Pet pages.
- [ ] Observe both-eye blinks and left/right winks on hardware.
- [ ] Test the reminder and flash persistence after reboot.
- [ ] Test optional servo, touch and buzzer only with appropriate checked wiring and regulated power.
- [ ] Record board, display, libraries, test date and results.
- [ ] Capture a real hardware photo or short demo and add it to the README.
- [ ] Create a GitHub Release and tag only after validation.

## Known limitations

- No physical hardware verification is documented yet.
- Phone browser supplies spoken alerts; the ESP buzzer cannot speak.
- Clock requires resync after reboot.
- Only one reminder is stored.
- The simulator is a separate browser demonstration, not a hardware emulator.

## Suggested first release title

**DeskBuddy V3 — First Hardware-Verified Release** (use only after the checklist is completed).
