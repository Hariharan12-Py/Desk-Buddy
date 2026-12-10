# DeskBuddy — School Project Documentation

## Title
**DeskBuddy: A Modular ESP-Based Interactive Desk Companion**

## Abstract
DeskBuddy is a compact embedded-system prototype designed to make a study desk more interactive. An ESP32 or ESP8266 hosts a local Wi-Fi dashboard and can show animated facial expressions, a Pomodoro timer, a phone-synchronized clock, reminders, and a virtual pet. Optional hardware adds a servo-powered moving head, a touch/button reaction and an active buzzer. The software uses separate modules for display handling and hardware extensions.

## Objectives
1. Build a small, approachable ESP-based companion.
2. Demonstrate embedded programming, wireless communication and user interaction.
3. Support multiple commonly available school display modules.
4. Separate optional hardware features from software-only functionality.
5. Provide a browser interface that works without internet.

## Proposed hardware
- ESP32 DevKit, ESP32-C3/S3 or ESP8266 NodeMCU.
- Optional SSD1306/SH1106 OLED, ST7735/ST7789 TFT or I²C character LCD.
- Optional servo motor with suitable power supply.
- Optional pushbutton or active-low touch module.
- Optional active buzzer with compatible drive circuit.
- USB data cable and suitable regulated supply.

## Software
- Arduino IDE and appropriate ESP board core.
- Wi-Fi access point and embedded HTTP server.
- Adafruit GFX/display libraries or compatible LiquidCrystal_I2C.
- Optional ESP32Servo or ESP8266 Servo library.
- HTML/CSS/JavaScript dashboard served directly from ESP.

## System architecture
```text
Phone browser ── Wi-Fi ── ESP32 / ESP8266
                         ├── Study timer + clock
                         ├── Reminder scheduler
                         ├── Virtual pet state
                         ├── DisplayAdapter.h
                         │    └── OLED / TFT / LCD
                         └── HardwareExtras.h (optional)
                              ├── Servo head
                              ├── Touch/button input
                              └── Active buzzer
```

## Operation
The ESP creates the Wi-Fi network `DeskBuddy-Robot`. The phone opens `http://192.168.4.1` to change moods, operate a Pomodoro timer, synchronize the clock, schedule a reminder, and care for the virtual pet. A physical display cycles through face, time, timer, and pet pages. If extra hardware is enabled, a servo moves periodically, touch input changes mood, and a buzzer acknowledges touch.

## Algorithms (summary)
- **Pomodoro:** Count elapsed milliseconds; alternate 25-minute focus and 5-minute break.
- **Clock:** Accept seconds since local midnight from phone; add ESP elapsed seconds.
- **Reminder:** Compare current minute with configured minute; trigger once per matching period.
- **Virtual pet:** Maintain bounded happiness and energy values; update through actions and gradual decay.
- **Display:** Rotate four UI pages based on elapsed milliseconds.
- **Optional touch:** Detect active-low edge with a simple debounce interval.

## Current project status
**Source code is committed to GitHub.** Compilation across all listed board/display combinations and real-hardware validation have **not yet been completed**. Results, photos, performance numbers, and demonstrations should be added only after testing.

## Constraints
- Clock, reminder and pet state are volatile (not stored across reboot).
- Browser must be open for speech synthesis and spoken reminders.
- Physical audio output is buzzer beeps, not speech.
- Some board/display combinations require adjusted pins or initialization.
- Servo/TFT pin conflicts exist in the default sample configuration.

## Possible future improvements
- Nonvolatile storage for reminders and pet state.
- RTC module or network time synchronization.
- Speech module, microphone, and local voice processing.
- Touch gesture recognition.
- Responsive layout and manual page selection on the display.
- Automated build matrix and hardware testing.

## Conclusion
DeskBuddy demonstrates a modular embedded design in which a single ESP-based platform can support both software-only and optional physical interaction. The project is designed to be adapted to the components actually available in the school laboratory.

## References
- Arduino documentation: https://docs.arduino.cc/
- ESP32 Arduino core: https://docs.espressif.com/projects/arduino-esp32/en/latest/
- Adafruit GFX library: https://github.com/adafruit/Adafruit-GFX-Library
- Project repository: https://github.com/Hariharan12-Py/Desk-Buddy
