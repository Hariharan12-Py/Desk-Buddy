# DeskBuddy v3: feature freeze

DeskBuddy v3 adds a phone dashboard with animated eyes, mood reactions, pet status bars, focus-session counts, reminder controls, display-page selection and optional mood-based servo movement.

## Use
1. Open `DeskBuddyV2/DeskBuddyV2.ino` in Arduino IDE.
2. Choose the actual ESP32/ESP8266 board and set `DISPLAY_TYPE` for the installed display.
3. Install the corresponding display libraries and upload the firmware.
4. Connect a phone to `DeskBuddy-Robot` using `buddy1234`, then open `http://192.168.4.1`.
5. Sync the clock, start a focus session, try pet actions and change the display page.

## Scope and limitations
- The dashboard displays a focus-session count **since reboot**, not a multi-day streak.
- Virtual pet values and one reminder are saved to flash; the ESP clock must be synced again after reboot.
- Browser speech uses the phone, not an onboard speaker.
- Eye animation is supported by the browser and graphical displays. Character LCD uses text.
- Servo, buzzer and touch are optional, disabled by default. The servo needs a suitable separate regulated supply and common ground.
- ESP32-C3/S3 and individual display modules may require different pins. Confirm board pinout before wiring.
- **Firmware compilation, simulator tests and physical hardware verification remain pending.** A GitHub Actions workflow is configured, but no passing build has been confirmed.
- For school demonstration, use the known-compatible board/display configuration after testing; avoid last-minute extra features.

## Final validation checklist
- [ ] GitHub Actions build is green for chosen board/display.
- [ ] Firmware uploads and boots without resets.
- [ ] Phone joins AP and opens dashboard.
- [ ] Face and mood controls respond.
- [ ] Timer start/pause/reset and focus-to-break transition work.
- [ ] Pet values persist after restart.
- [ ] Reminder persists, clock syncs and reminder triggers at the intended time.
- [ ] Physical display page controls work.
- [ ] Optional hardware pins and supply are verified on the exact board.
