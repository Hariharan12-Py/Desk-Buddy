# DeskBuddy 🤖 — ESP Interactive Desk Companion

A modular ESP32/ESP8266 desk companion with animated expressions, a local Wi-Fi dashboard, study tools and optional moving/touch hardware.

## Firmware versions (kept separate)

| Version | Sketch | Purpose |
|---|---|---|
| **V1** | [DeskBuddyV1/DeskBuddyV1.ino](DeskBuddyV1/DeskBuddyV1.ino) | Original basic DeskBuddy, archived separately |
| **V2** | [DeskBuddyV2/DeskBuddyV2.ino](DeskBuddyV2/DeskBuddyV2.ino) | Stable feature baseline: timer, pet, reminders, display selection, storage |
| **V3** | [DeskBuddyV3/DeskBuddyV3.ino](DeskBuddyV3/DeskBuddyV3.ino) | Latest experimental build: animated eyes, study counter, personality, dashboard bars and mood servo |

Each folder is independent: open the corresponding `.ino` file with its matching folder name in Arduino IDE. V2 and V3 each include their own adapter headers. The root `DeskBuddy.ino` is retained as the original legacy entry point, and `DeskBuddyUniversal/` is retained for compatibility. **V3 compilation and hardware verification are pending.**

## 📚 Documentation and manuals

| Document | Contents |
|---|---|
| **[User Manual](docs/USER_MANUAL.md)** | Complete setup, feature activation, Wi-Fi dashboard, and daily use |
| **[Display & Wiring Guide](docs/DISPLAY_AND_WIRING.md)** | OLED/TFT/LCD choices, board pinouts, power precautions, library selection |
| **[Troubleshooting](docs/TROUBLESHOOTING.md)** | Compile, upload, screen, Wi-Fi and optional hardware problems |
| **[School Project Report](docs/PROJECT_REPORT.md)** | Abstract, objectives, architecture, algorithms, constraints, conclusion |
| **[v2 Technical README](DeskBuddyV2/README.md)** | Source layout and v2 configuration |
| **[Original Hardware Guide](HARDWARE_GUIDE.md)** | Original universal firmware reference |

## 🚀 Start here

1. Download repository ZIP using **Code → Download ZIP**.
2. Open **[DeskBuddyV2/DeskBuddyV2.ino](DeskBuddyV2/DeskBuddyV2.ino)** in Arduino IDE.
3. Keep **[DisplayAdapter.h](DeskBuddyV2/DisplayAdapter.h)** and **[HardwareExtras.h](DeskBuddyV2/HardwareExtras.h)** in the same `DeskBuddyV2` folder.
4. Choose `DISPLAY_TYPE` (0=phone, 1=SSD1306, 2=SH1106, 3=ST7735, 4=ST7789, 5=I2C LCD).
5. Leave `ENABLE_HARDWARE_EXTRAS 0` until servo, touch and buzzer hardware is confirmed.
6. Install the correct ESP board core and matching display library, select board/port and click **Verify**.
7. Upload after checking wiring. Join Wi-Fi **DeskBuddy-Robot** (password `buddy1234`) and open **http://192.168.4.1**.

## Features

- Animated faces with six moods
- 25/5 Pomodoro focus and break timer
- Phone-synchronized clock and one daily reminder
- Virtual pet with happiness and energy
- Browser-based voice speech on phone
- Optional servo head movement, touch/button reactions and active buzzer
- OLED, TFT, character LCD, or browser-only output

## Source files

| Path | Purpose |
|---|---|
| [DeskBuddyV2/DeskBuddyV2.ino](DeskBuddyV2/DeskBuddyV2.ino) | Recommended v2 firmware |
| [DeskBuddyV2/DisplayAdapter.h](DeskBuddyV2/DisplayAdapter.h) | Physical display module |
| [DeskBuddyV2/HardwareExtras.h](DeskBuddyV2/HardwareExtras.h) | Optional servo/touch/buzzer module |
| [DeskBuddyUniversal/DeskBuddyUniversal.ino](DeskBuddyUniversal/DeskBuddyUniversal.ino) | Earlier universal display firmware |
| [DeskBuddy.ino](DeskBuddy.ino) | Original ESP32 prototype |
| [wokwi/diagram.json](wokwi/diagram.json) | Starter Wokwi virtual wiring |

## ⚠️ Project status

Source code and documentation are available, but **the v2 firmware has not yet been independently compiled or validated on all listed boards and displays**. Some libraries and modules require different initialization or pin assignments. **Classic ESP32 and ESP8266 default TFT SPI pins conflict with some optional servo/buzzer pins**: resolve this before enabling both. See the wiring guide. Browser speech is produced by the phone, not the ESP buzzer.

## 📄 License

DeskBuddy is released under the **[MIT License](LICENSE)**. Copyright © 2026 Hariharan.

You may use, modify, distribute, and commercially use the code, including the firmware and browser simulator, as long as you retain the required copyright and license notice. The software is provided **as is**, without warranty.

## 🖥️ Interactive V3 Simulator

Preview DeskBuddy in a browser without an ESP32. The standalone fullscreen simulator includes animated eyes, blinking and winking, mood controls, Pomodoro, virtual pet, clock, reminders, display modes, and simulated hardware interactions.

**[Open the simulator source](simulator/index.html)** · [Download HTML](https://raw.githubusercontent.com/Hariharan12-Py/Desk-Buddy/main/simulator/index.html)

To run it, download `simulator/index.html` and open it in Chrome or another modern browser. This is an offline simulation, not a live connection to the board.
