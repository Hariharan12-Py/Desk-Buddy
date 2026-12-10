# DeskBuddy v2: modular upgrades

The existing `DeskBuddyUniversal/DeskBuddyUniversal.ino` is unchanged. Version 2 is a separate experimental firmware that focuses on new behaviors and phone controls. **The v2 sketch now includes an optional physical display adapter** for OLED, TFT, and I2C character LCD. Display support is provisional until compiled and tested on the exact school hardware.

## Files
- `DeskBuddyV2/DeskBuddyV2.ino`: No-sensor features. Works with ESP32-family and ESP8266 Wi-Fi; phone browser UI.
- `DeskBuddyV2/HardwareExtras.h`: Optional servo head movement, digital touch/button reactions, active buzzer feedback.\n- `DeskBuddyV2/DisplayAdapter.h`: Optional OLED/TFT/LCD face, clock, timer and pet screens.

All three source files must stay in the **same DeskBuddyV2 folder**. Arduino IDE opens `DeskBuddyV2.ino`.

## No-extra-hardware features
- 25-minute focus / 5-minute break Pomodoro
- Clock synced from phone when the dashboard opens; no internet or RTC
- One daily reminder (HH:MM) with text; browser voice notification while dashboard is open
- Virtual pet happiness and energy, play/rest/care
- Six moods in browser
- Browser speech synthesis (phone speaks; ESP itself does not produce speech)

**Limits:** Clock is approximate and resets on ESP reboot; browser sync sets it again. Timer and reminders reset on reboot. Phone must stay connected with dashboard open for voice alerts. No persistent storage or background phone notifications. Clock sync uses phone's local time.

## Optional hardware
Set `#define ENABLE_HARDWARE_EXTRAS 1` at top of `DeskBuddyV2.ino`.

Install `ESP32Servo` for ESP32. For ESP8266, use the core's Servo library. The sketch assumes:
- One standard hobby servo for head movement
- One normally-open pushbutton between TOUCH_PIN and GND, **or** a digital touch module with an active-LOW output (not analog or active-HIGH)
- One **active buzzer** (logic-compatible, low-current or transistor-driven). No speech from buzzer.

| Board | Servo signal | Touch/button | Buzzer |
|---|---|---|---|
| Classic ESP32 | GPIO18 | GPIO19 | GPIO23 |
| ESP8266 NodeMCU | D5/GPIO14 | D6/GPIO12 | D7/GPIO13 |
| ESP32-C3 starter | GPIO3 | GPIO4 | GPIO5 |
| ESP32-S3 starter | GPIO4 | GPIO5 | GPIO6 |

**C3/S3 pins are only suggestions**, not universal. Confirm exact board pinout, strapping pins, and module wiring. Never power servo from a GPIO. Use a suitable external servo supply and common ground. Check buzzer current/voltage; use a driver if needed.

## Test checklist
1. In Arduino IDE select the exact board and install its core.
2. Keep extras disabled (0) and click Verify.
3. Upload; join Wi-Fi `DeskBuddy-Robot`, password `buddy1234`.
4. Open http://192.168.4.1 and test timer, pet, reminders, browser voice.
5. Only after verifying components, enable extras, install servo library, wire carefully and Verify again.

**Status:** source committed; not independently compiled or tested on physical hardware. Board- and library-specific adjustments may be necessary.


## Physical displays (v2)
Edit `#define DISPLAY_TYPE 1` near the top of `DeskBuddyV2.ino`:

| Value | Display | Library |
|---|---|---|
| 0 | Phone browser only | No display library |
| 1 | SSD1306 128x64 I2C OLED | Adafruit GFX + Adafruit SSD1306 |
| 2 | SH1106 128x64 I2C OLED | Adafruit GFX + Adafruit SH110X |
| 3 | ST7735 SPI TFT (common 128x160) | Adafruit GFX + Adafruit ST7735 and ST7789 |
| 4 | ST7789 SPI TFT (240x240 default) | Adafruit GFX + Adafruit ST7735 and ST7789 |
| 5 | I2C 16x2 character LCD | Compatible LiquidCrystal_I2C |

Screen pages rotate every 4 seconds: animated eyes, clock, Pomodoro, virtual pet. The clock needs a phone sync; reminders and speaking use the phone browser. For I2C LCDs, change `LCD_COLS`, `LCD_ROWS`, and `LCD_ADDRESS` if needed. Some LCD libraries use `begin()` instead of `init()`.

I2C default wiring: ESP32 classic SDA21/SCL22; ESP8266 SDA4/SCL5. C3/S3 starter pin choices are in `DisplayAdapter.h` and must be verified for the actual board. SPI TFT uses the board core's default SPI SCK/MOSI pins plus CS/DC/RST defined in the adapter; verify board pinout, display dimensions and voltage. Use appropriate power supply and common ground.

**Unverified:** Firmware has not been compiled or hardware tested. Some display modules require different init sequences, color order, SPI pins or library versions.
