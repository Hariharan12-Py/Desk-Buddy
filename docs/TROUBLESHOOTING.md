# DeskBuddy Troubleshooting

| Symptom | Likely cause | What to check |
|---|---|---|
| Board not detected | USB cable only charges, wrong driver/port | Use data cable; select correct port |
| Compile says missing library | Library not installed | Install selected display library in Arduino IDE |
| `Adafruit_SSD1306.h` missing | DISPLAY_TYPE 1 requires library | Install Adafruit SSD1306 and GFX |
| `Adafruit_SH110X.h` missing | DISPLAY_TYPE 2 requires library | Install Adafruit SH110X and GFX |
| `LiquidCrystal_I2C.h` missing | LCD library absent | Install compatible LCD library |
| LCD `init()` compile error | Different LCD library API | Check library examples; use matching `begin()` API if needed |
| ESP32Servo missing | Hardware extras enabled | Install ESP32Servo or disable extras |
| Display stays blank | Wrong address, power, pinout, driver | Check module marking, I²C address and SDA/SCL |
| TFT white/black screen | SPI pins, initialization, backlight, voltage | Confirm controller, SPI lines, CS/DC/RST, BL |
| ESP resets on servo motion | Power supply insufficient | Use separate regulated servo supply, common ground |
| ESP fails to boot | Strapping pin conflict | Check board-specific GPIO boot restrictions |
| Can't connect phone | Wrong SSID/password | DeskBuddy-Robot / buddy1234 |
| Phone says no internet | ESP local Wi-Fi has no internet | Stay connected; open http://192.168.4.1 |
| Clock wrong | Browser didn't sync or ESP restarted | Reopen dashboard and tap Sync |
| Reminder not spoken | Browser closed or speech unsupported | Keep dashboard foreground, check volume/browser |
| Pet state resets | Stored only in RAM | Expected after power cycle |
| OLED/TFT pages differ | Different screen size | Adjust init and layout in DisplayAdapter.h |
| TFT + servo/buzzer conflict | Shared SPI pins | Reassign optional GPIOs (see wiring guide) |

## Recommended diagnostic order
1. Compile with `DISPLAY_TYPE 0`, `ENABLE_HARDWARE_EXTRAS 0`.
2. Confirm ESP boots and dashboard loads.
3. Compile and connect the chosen display.
4. Test clock sync, Pomodoro, pet and reminder.
5. Add optional hardware after checking voltage and GPIO conflicts.

## Safety
Disconnect power before rewiring. Never feed 5 V signals directly into 3.3 V ESP GPIO. Avoid drawing servo motor current from a GPIO. Confirm the module's rated voltage and use a suitable supply.

## Reporting a bug
Include board name, screen controller, library versions, `DISPLAY_TYPE`, `ENABLE_HARDWARE_EXTRAS`, wiring, exact compiler error and serial output (remove Wi-Fi passwords or other secrets).
