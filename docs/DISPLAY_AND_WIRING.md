# Display Selection and Wiring Guide

This is a **reference**, not a guarantee of compatibility with an unidentified module. Confirm the board and display labels before powering anything.

## 1. Choose your display
Open `DeskBuddyV2/DeskBuddyV2.ino` and change:
```cpp
#define DISPLAY_TYPE 1
#define ENABLE_HARDWARE_EXTRAS 0
```

| Value | Display | Library in Arduino Library Manager |
|---|---|---|
| 0 | Phone only | No display library |
| 1 | SSD1306 128×64 I²C OLED | Adafruit GFX Library, Adafruit SSD1306 |
| 2 | SH1106 128×64 I²C OLED | Adafruit GFX Library, Adafruit SH110X |
| 3 | ST7735 SPI TFT | Adafruit GFX Library, Adafruit ST7735 and ST7789 Library |
| 4 | ST7789 240×240 SPI TFT | Adafruit GFX Library, Adafruit ST7735 and ST7789 Library |
| 5 | 16×2 I²C LCD | Compatible LiquidCrystal_I2C library |

For a 20×4 LCD, set `LCD_COLS 20` and `LCD_ROWS 4`. Some LCD library versions use `begin()` rather than `init()`. For ST7735/ST7789, different resolutions, rotations, tabs, and color orders may need code adjustments.

## 2. I²C OLED and character LCD
| Module pin | ESP32 DevKit classic | ESP8266 NodeMCU |
|---|---|---|
| SDA | GPIO21 | GPIO4 / D2 |
| SCL | GPIO22 | GPIO5 / D1 |
| GND | GND | GND |
| VCC | Module-rated supply | Module-rated supply |

OLED common I²C address: `0x3C` (some `0x3D`). Character LCD backpack commonly `0x27` (sometimes `0x3F`). Set `OLED_ADDRESS` or `LCD_ADDRESS` accordingly.

**Electrical note:** ESP GPIO logic is 3.3 V. A 5 V I²C backpack can pull SDA/SCL to 5 V; use an appropriate level shifter or a verified 3.3 V-compatible module. Do not assume 5 V signals are safe for ESP GPIO.

ESP32-C3/S3 starter defaults in `DisplayAdapter.h` use SDA GPIO8 / SCL GPIO9. These are **not universal**; some boards reserve those pins. Check your exact board pinout and edit the adapter.

## 3. SPI TFT displays
Usually connect **VCC, GND, SCK/CLK, MOSI/SDA/DIN, CS, DC/A0, RST**. Some displays also have BL/LED backlight. SPI "SDA" is not the same as I²C SDA.

Classic ESP32 defaults used by sketch:
| TFT pin | ESP32 classic |
|---|---|
| SCK | GPIO18 (default SPI) |
| MOSI | GPIO23 (default SPI) |
| CS | GPIO5 |
| DC | GPIO2 |
| RST | GPIO4 |

ESP8266 NodeMCU defaults:
| TFT pin | NodeMCU |
|---|---|
| SCK | D5 / GPIO14 |
| MOSI | D7 / GPIO13 |
| CS | D8 / GPIO15 |
| DC | D4 / GPIO2 |
| RST | D0 / GPIO16 |

**Caution:** ESP8266 GPIO0/2/15 and several ESP32 pins affect boot behavior. Confirm safe pin levels. C3/S3 SPI SCK/MOSI defaults vary and may require explicit `SPI.begin(...)` wiring changes. Never connect an unknown TFT directly without checking voltage and pin labels.

## 4. Optional servo / button / buzzer
Set `ENABLE_HARDWARE_EXTRAS 1` only after checking components.

| Board | Servo signal | Touch / button | Active buzzer |
|---|---|---|---|
| ESP32 classic | GPIO18 | GPIO19 | GPIO23 |
| ESP8266 NodeMCU | D5 / GPIO14 | D6 / GPIO12 | D7 / GPIO13 |
| ESP32-C3 starter | GPIO3 | GPIO4 | GPIO5 |
| ESP32-S3 starter | GPIO4 | GPIO5 | GPIO6 |

**Critical pin conflict:** On classic ESP32, the default servo pin **GPIO18** and buzzer pin **GPIO23** conflict with the default TFT SPI SCK and MOSI pins. On ESP8266, servo D5 conflicts with TFT SCK and buzzer D7 conflicts with TFT MOSI. **Do not enable TFT + hardware extras with these defaults.** Reassign the optional hardware pins to safe free GPIOs before compiling/uploading.

For a simple button, connect one side to `TOUCH_PIN` and the other to GND; code uses `INPUT_PULLUP`. A digital touch module must produce **active-low** output, not active-high. An ESP32 capacitive-touch GPIO is not automatically supported by this module.

A servo needs a suitable regulated power supply, **not** power from an ESP GPIO. Connect servo supply ground and ESP ground together. A buzzer must be 3.3 V logic-compatible and low-current or driven by a suitable transistor circuit. **A buzzer produces beeps, not speech.**

## 5. Arduino libraries and compilation
- ESP32: **esp32 by Espressif Systems**, plus **ESP32Servo** only when hardware extras enabled.
- ESP8266: **esp8266 by ESP8266 Community**, using its core Servo library for extras.
- Install only the display driver needed by `DISPLAY_TYPE`.

## 6. Quick verification
1. Start with `DISPLAY_TYPE 0`, `ENABLE_HARDWARE_EXTRAS 0`; Verify.
2. Select your exact display and install its library; Verify.
3. Wire only the display and upload.
4. Confirm all four pages render.
5. Add extra components one at a time, after resolving pin conflicts.
