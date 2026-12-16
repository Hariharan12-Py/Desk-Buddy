# DeskBuddy V4: New roadmap

This V4 roadmap **supersedes the previous V4 plan**. The existing V3 firmware remains on `main` as a fallback. V4 work belongs on this branch until compiled and tested.

## Hardware target
- ESP32-S3 Super Mini
- 128×64 I²C OLED, presumed SSD1306 (verify controller)
- HW-763 / TTP223-style capacitive touch input
- 3.3 V compatible active buzzer (verify module rating)
- No servo; no additional hardware required for the planned software features
- GPIO: OLED SDA 8, SCL 9; touch I/O 5; buzzer I/O 6

## Implementation order
1. **Advanced eyes**: smooth transitions, squishy blinks, independent winks, brows, confused/surprised reactions, organic glances.
2. **Personality and daily routines**: morning/evening reactions, idle behavior, pet levels and unlockable expressions.
3. **Touch navigation**: access face, clock, timer and pet modes while preserving short/double/long gestures.
4. **Web face designer**: tune eye styles and animation parameters through the Wi-Fi dashboard.
5. **Study streaks**: daily focus sessions and milestones.
6. **OTA updates**: authenticated firmware updates with recovery precautions.
7. **Custom alarm patterns**: active-buzzer beep sequences (not sampled audio).
8. **Persistent settings**: store preferences and pet progress safely.
9. **Diagnostics**: uptime, heap, Wi-Fi and peripheral status.

## Baseline
The branch starts from the latest V3 main, including OLED support, touch gestures, basic sleep state, boot animation and Wi-Fi dashboard. These are **not yet verified on the physical board**.

## Acceptance gates
- Compile for Arduino IDE **ESP32S3 Dev Module** with appropriate libraries.
- Test SSD1306/SH1106 controller and I²C address with USB power only.
- Verify touch timing, active-buzzer voltage, Wi-Fi AP, display rendering and timer/pet persistence.
- Confirm no regressions before merging any V4 changes to main.
- Do not connect LiPo directly to board power pins; charging/protection circuitry must be verified.

## Work status
- [x] Replace prior V4 roadmap and create isolated V4 reboot branch
- [x] Phase 1: advanced eye engine (initial implementation committed; compile and hardware verification pending)
- [ ] Phase 2: personality and daily routines
- [ ] Phase 3: touch navigation
- [ ] Phase 4: web face designer
- [ ] Phase 5: study streaks
- [ ] Phase 6: OTA updates
- [ ] Phase 7: custom alarm patterns
- [ ] Phase 8: persistent settings
- [ ] Phase 9: diagnostics
