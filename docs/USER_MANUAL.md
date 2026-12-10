# DeskBuddy v2.1 — User Manual

**Project:** DeskBuddy, a modular ESP-based desktop companion  
**Repository:** https://github.com/Hariharan12-Py/Desk-Buddy  
**Status:** Code available; exact-board compilation and hardware validation pending.

## 1. What is DeskBuddy?
DeskBuddy is a small interactive desk companion built around an ESP32-family board or ESP8266. It displays expressions and study information, hosts its own Wi-Fi dashboard, and can optionally respond to a touch input, move a servo-powered head, and beep.

## 2. Main capabilities
| Feature | How it works | Requirements |
|---|---|---|
| Animated face | Shows expressions on OLED/TFT or browser | Display or phone |
| Six moods | happy, normal, angry, surprised, sleepy, love | ESP and phone |
| Pomodoro | 25-minute focus and 5-minute break | ESP |
| Clock | Syncs from phone browser; approximate until resynced | Phone to set time |
| Reminder | One daily HH:MM reminder; dashboard speaks alert | Phone dashboard open |
| Virtual pet | Happiness and energy; Play, Rest, Care | ESP and phone |
| Talking | Browser speech synthesis on phone | Compatible phone browser |
| Moving head | Repeating servo angle motion | Servo and suitable power |
| Touch reaction | Button or active-low digital touch input changes mood | Optional input |
| Beep | Short feedback on touch | Active buzzer or driver |

## 3. Choose firmware
- **Recommended v2:** `DeskBuddyV2/DeskBuddyV2.ino` plus `DisplayAdapter.h` and `HardwareExtras.h` in the **same folder**.
- **Legacy universal example:** `DeskBuddyUniversal/DeskBuddyUniversal.ino` supports display face and phone mood control but not all v2 study features.
- Do not combine both .ino sketches in the same Arduino sketch directory.

## 4. First-time setup
1. Download ZIP from GitHub **Code → Download ZIP** and extract.
2. Install Arduino IDE 2.x.
3. In Boards Manager, install **esp32 by Espressif Systems** or **esp8266 by ESP8266 Community** depending on the board.
4. Open `DeskBuddyV2/DeskBuddyV2.ino`.
5. Choose your display by setting `DISPLAY_TYPE` (see DISPLAY_AND_WIRING.md).
6. Leave `ENABLE_HARDWARE_EXTRAS 0` until hardware is identified.
7. Install the matching display libraries.
8. Select the exact board and USB serial port.
9. Click **Verify**; correct compile errors before proceeding.
10. Connect the display according to its pinout and voltage rating, then **Upload**.
11. Open Serial Monitor at **115200 baud** to see the access point IP.

## 5. Phone dashboard
1. Connect phone Wi-Fi to **DeskBuddy-Robot**.
2. Enter password **buddy1234**.
3. Ignore a normal **No internet** warning and remain on the ESP network.
4. Open **http://192.168.4.1** in a browser.
5. Press **Sync clock from phone** if needed.

The browser dashboard is served locally by the ESP; it does not require mobile data or an internet connection. Browser voice depends on the phone's speech engine.

## 6. Controls
### Pomodoro
Tap **Start** to begin a 25-minute focus session. **Pause** stops the countdown, **Start** resumes, and **Reset** restores the focus interval. When focus ends, the timer switches to a 5-minute break; the next transition switches back to focus.

### Clock
Tap **Sync clock from phone**. The ESP uses the supplied local time and counts seconds using its uptime. It has no battery-backed clock, so time resets when the ESP reboots.

### Reminder
Select a time in the time picker, type a message, and tap **Set reminder**. Only one reminder is stored in nonvolatile memory. Leave the dashboard open for spoken notifications. Reminders are not Android system notifications.

### Virtual pet
**Play** increases happiness but uses energy. **Rest** restores energy. **Care** increases both. Both values gradually decrease while powered. Changes are saved after pet actions and periodically (about every 15 minutes) to limit flash wear.

### Moods and talking
Tap a mood to change the face. Tap **Talk from phone** to hear the browser's sample spoken phrase. A buzzer cannot pronounce words.

### Optional hardware
Set `ENABLE_HARDWARE_EXTRAS 1`, install the servo library and connect a compatible servo, active-low touch input/button and active buzzer as documented. The optional module supports independent `ENABLE_SERVO`, `ENABLE_TOUCH`, and `ENABLE_BUZZER` switches (1/0), but requires `ENABLE_HARDWARE_EXTRAS 1` first. Do not enable extras blindly on an unknown board.

## 7. Physical display pages
The v2 display cycles every **four seconds** in Auto mode. The phone dashboard also has Face, Clock, Timer and Pet buttons to lock a page:
1. Animated robot eyes and mouth.
2. Clock.
3. Focus/break countdown.
4. Virtual-pet happiness and energy.

Character LCDs use text instead of graphics. A display is optional; choose type 0 for phone-only operation.

## 8. Important limitations
- Source has **not** been independently compiled or tested on the school's exact hardware.
- OLED/TFT/LCD libraries and module initialization can differ.
- The phone's browser must stay open for spoken notifications.
- Reminder and pet values are saved in flash; clock time still resets after a power cycle.
- No real microphone, offline speech recognition, or onboard spoken audio.
- Servo movement is automatic, not speech-synchronized.
- Some ESP32-C3/S3 and ESP8266 pins need board-specific changes.
- Use correct power levels, current limits and common grounds.

See [Display and Wiring](DISPLAY_AND_WIRING.md), [Troubleshooting](TROUBLESHOOTING.md), and [Project Report](PROJECT_REPORT.md).
