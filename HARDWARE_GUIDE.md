# DeskBuddy Universal: choose hardware tomorrow

Open **DeskBuddyUniversal/DeskBuddyUniversal.ino** in Arduino IDE. Select the board in **Tools > Board** and set `#define DISPLAY_TYPE` near the top.

| DISPLAY_TYPE | Screen | Library to install |
|---|---|---|
| 0 | No screen; phone browser only | none beyond ESP board package |
| 1 | SSD1306 128x64 I2C OLED | Adafruit GFX + Adafruit SSD1306 |
| 2 | SH1106 128x64 I2C OLED | Adafruit GFX + Adafruit SH110X |
| 3 | ST7735 128x160 SPI TFT | Adafruit GFX + Adafruit ST7735 and ST7789 |
| 4 | ST7789 240x240 SPI TFT | Adafruit GFX + Adafruit ST7735 and ST7789 |
| 5 | PCF8574 I2C 16x2 LCD | LiquidCrystal_I2C (compatible version) |

**Important:** Only one `DISPLAY_TYPE` is compiled. Some LiquidCrystal_I2C library variants use `begin()` rather than `init()`. Adapt to the installed library. Not all TFT modules have the same resolution, color order or initialization sequence. 20x4 LCDs need `LCD_COLS 20` and `LCD_ROWS 4`.

## ESP board selection
- ESP32 DevKit / WROOM: ESP32 Dev Module.
- ESP8266 NodeMCU: NodeMCU 1.0 (ESP-12E Module).
- ESP32-C3: ESP32C3 Dev Module (or exact board).
- ESP32-S3: ESP32S3 Dev Module (or exact board).

## I2C wiring
| Board | SDA | SCL |
|---|---|---|
| ESP32 classic | GPIO21 | GPIO22 |
| ESP8266 NodeMCU | GPIO4 / D2 | GPIO5 / D1 |
| ESP32-C3 / S3 starter defaults | GPIO8 | GPIO9 |

**Check the exact board pinout** before connecting C3/S3. Some pins are reserved, strapping pins or wired to onboard peripherals. Change `PIN_SDA` and `PIN_SCL` as needed. Connect VCC only to a voltage supported by the actual module, GND to GND.

## SPI TFT wiring
SPI TFTs require **SCK, MOSI, CS, DC, RST**, power and ground. The sketch uses the board's default hardware SPI SCK/MOSI pins; CS/DC/RST are defined in the sketch. On classic ESP32, common defaults are SCK=18, MOSI=23, CS=5, DC=2, RST=4. On ESP8266 NodeMCU, common defaults are SCK=D5/GPIO14, MOSI=D7/GPIO13, CS=D8/GPIO15, DC=D4/GPIO2, RST=D0/GPIO16. Some ESP8266 pins are boot-strap pins and must be wired carefully. On C3/S3, **verify the hardware SPI pins and assign explicitly if necessary**; the defaults vary by board.

## Test
1. Install the board package and matching display library.
2. Verify the sketch without connecting any hardware.
3. For no display, set DISPLAY_TYPE=0.
4. Upload to the ESP.
5. Connect phone Wi-Fi to `DeskBuddy-Robot`, password `buddy1234`.
6. Open `http://192.168.4.1` and select moods.

The phone web UI works without an OLED. The code has not been hardware-tested or independently compiled here. Fix board-specific pinouts and driver details after identifying components.
