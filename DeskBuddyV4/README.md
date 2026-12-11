# DeskBuddy V4 Phase 1 (experimental)
This folder is a separate, opt-in graphical OLED prototype. It does not replace V1, V2, V3, or Universal.

## Features
- Eight expression modes (the original six plus confused and excited).
- Smooth blink closing/opening, occasional single-eye winks.
- Bounded, eased eye glances and gradual expression changes.
- Non-blocking animation at approximately 30 FPS.
- A pure C++ state engine with host-side unit tests.

## Hardware
ESP32 with SSD1306 128x64 at I2C 0x3C; default ESP32 SDA 21/SCL 22. ESP8266 uses SDA 4/SCL 5. Check the board's pinout before wiring. Requires Adafruit GFX and SSD1306 libraries.

The sketch cycles through moods every six seconds to demonstrate Phase 1. It does not yet include the V3 Wi-Fi dashboard, timer, pet, or sleep engine. Those remain available in the unchanged V3 firmware.

## Validation
Run `g++ -std=c++11 -Wall -Wextra -Werror -pedantic tests/v4_phase1.cpp -o /tmp/dbtest && /tmp/dbtest` from the repository root. The V4 GitHub Actions workflow also compiles the ESP32 sketch.

## Limitations
The browser simulator is unchanged in Phase 1. Animation is deterministic given a supplied random sample, but frame-rate-independent smoothing and shared browser parity are future work. This prototype requires physical display testing before hardware approval.
