# DeskBuddy — User Manual (V1, V2 and V3)

**Project:** DeskBuddy, a modular ESP-based desktop companion  
**Repository:** https://github.com/Hariharan12-Py/Desk-Buddy  
**Status:** ESP32 CI compilation passed for V1, V2 and V3; physical hardware validation pending.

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
- **V1 original:** `DeskBuddyV1/DeskBuddyV1.ino`.
- **V2:** `DeskBuddyV2/DeskBuddyV2.ino` plus its adapter headers in the same folder.
- **V3 latest:** `DeskBuddyV3/DeskBuddyV3.ino` plus its `DisplayAdapter.h`, `HardwareExtras.h`, and `StorageAdapter.h` in the same folder.
- **Legacy universal example:** `DeskBuddyUniversal/DeskBuddyUniversal.ino` supports display face and phone mood control but not all v2 study features.
- Do not combine both .ino sketches in the same Arduino sketch directory.

## 4. First-time setup
1. Download ZIP from GitHub **Code → Download ZIP** and extract.
2. Install Arduino IDE 2.x.
3. In Boards Manager, install **esp32 by Espressif Systems** or **esp8266 by ESP8266 Community** depending on the board.
4. Open the matching sketch for your chosen version, preferably `DeskBuddyV3/DeskBuddyV3.ino`.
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

## 8. Powering DeskBuddy: laptop, power bank, or battery

### Option A: Laptop USB (free, recommended for development)
1. Use a compatible USB data/power cable from the laptop to the ESP32 development board's **USB socket**.
2. The laptop powers the ESP32 and its compatible small display. The same cable can be used to upload firmware.
3. Once firmware is uploaded, the Arduino IDE does not need to remain open for DeskBuddy to run.
4. Wi-Fi phone control remains wireless, but the robot is **wired for power**.

### Option B: 5V USB power bank (easiest portable option)
1. Choose a reputable, protected USB power bank with a regulated **5V USB output** and enough current for your actual setup.
2. Plug the power bank's USB output into the ESP32 board's **USB socket** with a compatible cable.
3. Turn on the power bank if it has a power button. DeskBuddy should boot automatically.
4. Connect your phone to **DeskBuddy-Robot**, then open **http://192.168.4.1**.
5. Sync the clock after powering on. The saved reminder and pet values persist, but clock time does not.

**Note:** Some power banks automatically shut off when a low-power ESP32 draws too little current. Choose one that supports low-current devices if that happens.

### Option C: Separate rechargeable battery (advanced; not required)
A bare lithium-ion or lithium-polymer cell **must not** be connected directly to the ESP32's USB, 5V, VIN or 3.3V pins. A cell's voltage changes with charge level, and improper charging or wiring can cause damage or fire.

Use a **commercially assembled, protected rechargeable battery pack with a regulated 5V USB output**, or a board designed specifically for battery operation with documented battery input, charging, protection and regulation. For a standard ESP32 development board, the simplest connection remains:

```text
Protected battery pack / USB power bank
          regulated 5V USB output
                     |
               USB cable
                     |
             ESP32 USB socket
                     |
               DeskBuddy
```

Do not connect or charge loose cells, improvise charging circuits, or solder directly onto battery cells. Ask a teacher or qualified adult to check any non-USB battery wiring and the exact board's power specifications.

### If DeskBuddy has a servo motor
- A moving servo can draw much more current than the ESP32 and cause resets or overload a laptop USB port.
- **Do not power a servo from the ESP32 3.3V pin.** Use a suitable separate, regulated low-voltage servo supply rated for its current requirements.
- The servo supply ground and ESP32 ground must share a common reference when connected by a control signal.
- Never connect a battery directly to GPIO pins, and never connect 5V to the ESP32's 3.3V pin.
- Confirm the servo model, its voltage/current rating and the exact ESP32 board before making a wiring diagram.

### Power selection summary
| Source | Portable? | Connection | Best for |
|---|---|---|---|
| Laptop USB | No | ESP32 USB socket | Coding and school demonstrations near a laptop |
| 5V USB charger | No | ESP32 USB socket | Desk use |
| 5V USB power bank | Yes | ESP32 USB socket | Portable school demonstrations |
| Protected battery system with regulated 5V USB | Yes | ESP32 USB socket | Custom portable builds after checking specifications |

**Do not connect a laptop USB supply and a separate supply to the ESP32 power pins simultaneously** unless the exact board has documented power-path protection. Use one verified ESP32 power input at a time.

## 9. Important limitations

- GitHub Actions ESP32 builds passed for V1, V2 and V3; the school's exact board and connected hardware have **not** been physically tested.
- OLED/TFT/LCD libraries and module initialization can differ.
- The phone's browser must stay open for spoken notifications.
- Reminder and pet values are saved in flash; clock time still resets after a power cycle.
- No real microphone, offline speech recognition, or onboard spoken audio.
- Servo movement is automatic, not speech-synchronized.
- Some ESP32-C3/S3 and ESP8266 pins need board-specific changes.
- Use correct power levels, current limits and common grounds.

See [Display and Wiring](DISPLAY_AND_WIRING.md), [Troubleshooting](TROUBLESHOOTING.md), and [Project Report](PROJECT_REPORT.md).
