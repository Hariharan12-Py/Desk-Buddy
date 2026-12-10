# DeskBuddy 🤖

An ESP32-based interactive desk companion with animated eyes, moods, and Wi-Fi control.

## Features
- Automatic blinking and eye movement
- Happy, angry, sleepy, and surprised expressions
- ESP32 Wi-Fi access point and phone-based web controls
- Optional SSD1306 128x64 OLED display
- Idle sleep mode
- Offline browser preview in `web/index.html`

## Hardware
ESP32 DevKit; optional 0.96-inch SSD1306 I2C OLED.

| OLED | ESP32 |
| --- | --- |
| VCC | 3V3 |
| GND | GND |
| SDA | GPIO 21 |
| SCL | GPIO 22 |

Confirm the actual board and display before wiring. Only use a 3.3V-compatible OLED.

## Arduino setup
Install **esp32 by Espressif Systems**, **Adafruit GFX Library**, and **Adafruit SSD1306**. Open `DeskBuddy.ino` and select **ESP32 Dev Module** for a compatible ESP32 DevKit.

## Using DeskBuddy
After uploading, connect your phone to Wi-Fi `DeskBuddy-Robot` with password `buddy1234`, then visit http://192.168.4.1. The ESP32 creates its own local Wi-Fi network; no internet is required.

## Digital testing
Open `web/index.html` locally for the browser-only face preview. `wokwi/diagram.json` contains a starter virtual circuit for Wokwi.

## Status
Prototype. Firmware and physical wiring require validation with the school's actual ESP board and display.

## Future upgrades
Touch input, servo movement, buzzer feedback, and more expressive animations.
