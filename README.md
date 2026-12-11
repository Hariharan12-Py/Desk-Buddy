# DeskBuddy 🤖

[![Firmware builds](https://github.com/Hariharan12-Py/Desk-Buddy/actions/workflows/firmware-build.yml/badge.svg?branch=main)](https://github.com/Hariharan12-Py/Desk-Buddy/actions/workflows/firmware-build.yml) [![Deploy simulator](https://github.com/Hariharan12-Py/Desk-Buddy/actions/workflows/deploy-simulator.yml/badge.svg?branch=main)](https://github.com/Hariharan12-Py/Desk-Buddy/actions/workflows/deploy-simulator.yml) [![License: MIT](https://img.shields.io/badge/License-MIT-blue.svg)](LICENSE)

**An interactive ESP32 / ESP8266 desk companion for studying, focus, and a little personality.**

DeskBuddy combines expressive robot eyes, a local phone dashboard, a Pomodoro timer, a virtual pet, and optional physical reactions. You can also try **DeskBuddy V3 in a standalone browser simulator**, with no board required.

[**🎮 Try the V3 simulator**](simulator/index.html) · [**📖 User manual**](docs/USER_MANUAL.md) · [**🔌 Wiring guide**](docs/DISPLAY_AND_WIRING.md) · [**📄 MIT license**](LICENSE)

> **Project status:** Firmware and documentation are available. Earlier ESP32 GitHub Actions compilation checks passed for V1, V2 and V3, but the latest changes and every board/display combination have **not** been reverified here. Physical hardware testing is still pending. The browser simulator is a demonstration, not a hardware emulator.

## ✨ What can DeskBuddy do?

| Feature | Description |
|---|---|
| 🤖 Expressive face | Six moods: **happy, normal, angry, surprised, sleepy, love** |
| 👀 Blinking & winking | V3 supports automatic two-eye blinks and occasional left/right winks on the browser face and graphical displays |
| ⏱️ Study timer | 25-minute focus and 5-minute break cycle, with start, pause and reset |
| 📈 Study progress | V3 counts completed focus sessions since restart |
| 🐾 Virtual pet | Happiness and energy meters; **Play**, **Rest**, and **Care** actions |
| 🕒 Clock | Syncs local time from your phone; no RTC or internet required |
| 🔔 Daily reminder | Set one reminder time and message; stored in ESP flash |
| 📱 Phone dashboard | Local controls hosted by DeskBuddy's own Wi-Fi access point |
| 🔊 Browser voice | Compatible phone browsers can speak alerts using speech synthesis |
| 🖥️ Multiple displays | Phone-only, SSD1306, SH1106, ST7735, ST7789, or I²C character LCD |
| ⚙️ Optional reactions | Servo head motion, active-low button/touch response, and short active-buzzer beep |

**Important:** DeskBuddy does **not** include an onboard microphone, speech recognition, or a talking speaker. Spoken phrases come from the connected phone browser. The optional buzzer only beeps.

## 🎮 Interactive browser simulator

**[Open the simulator file](simulator/index.html)** · **[Download standalone HTML](https://raw.githubusercontent.com/Hariharan12-Py/Desk-Buddy/main/simulator/index.html)**

Try the V3 experience on a computer without an ESP board:

- Animated robot eyes, automatic blinking and left/right winking
- Six selectable moods and expression controls
- Pomodoro focus/break controls and study progress
- Virtual pet happiness and energy
- Clock, reminder, and display-page previews
- Simulated servo/touch interactions and fullscreen mode

**Live GitHub Pages setup:** This repository includes a [simulator deployment workflow](.github/workflows/deploy-simulator.yml). A repository administrator must enable **Settings → Pages → Build and deployment → Source: GitHub Actions**, then run **Deploy DeskBuddy simulator** from the Actions tab (or push a change to `simulator/`). After a successful deployment, the simulator is expected at `https://hariharan12-py.github.io/Desk-Buddy/`. **That address is not claimed to be live until deployment succeeds.**

**How to launch offline:** Download `simulator/index.html`, open it in Chrome or another modern browser, and use its **Full screen** button or `F11`. The HTML runs locally and offline.

> GitHub's source-file viewer displays HTML as code. To interact with the simulator, **download and open the HTML file**. The simulator does not connect to your ESP32 or save data to the physical robot.

### 📸 Simulator screenshots

Real browser captures of the standalone V3 simulator, generated automatically with Chromium and Playwright:

**Desktop dashboard**

![DeskBuddy V3 simulator desktop dashboard](docs/screenshots/simulator-desktop.png)

**Mobile layout**

![DeskBuddy V3 simulator mobile layout](docs/screenshots/simulator-mobile.png)

The images are generated from the actual `simulator/index.html` in [the screenshot workflow](.github/workflows/simulator-screenshots.yml). They are simulator previews, **not photographs of physical hardware**.

## 📦 Firmware versions

Each version lives in its **own Arduino sketch folder**. Do not mix sketches or adapter headers between versions.

| Version | Main sketch | Best for |
|---|---|---|
| **V1** | [`DeskBuddyV1/DeskBuddyV1.ino`](DeskBuddyV1/DeskBuddyV1.ino) | Original basic build and project history |
| **V2** | [`DeskBuddyV2/DeskBuddyV2.ino`](DeskBuddyV2/DeskBuddyV2.ino) | Study features and an earlier baseline |
| **V3** | [`DeskBuddyV3/DeskBuddyV3.ino`](DeskBuddyV3/DeskBuddyV3.ino) | Latest features, expressive eyes, study counter and personality |

**Recommended starting point:** Choose **V3** to explore the latest features, or **V2** if you specifically want the earlier baseline. Verify the chosen configuration in Arduino IDE before connecting hardware.

Older entry points, including [`DeskBuddy.ino`](DeskBuddy.ino) and [`DeskBuddyUniversal/`](DeskBuddyUniversal/DeskBuddyUniversal.ino), are retained for reference and compatibility.

## 🚀 Quick start: ESP32 / ESP8266

1. Download this repository with **Code → Download ZIP**, then extract it.
2. Install **Arduino IDE 2.x**.
3. In **Boards Manager**, install **esp32 by Espressif Systems** or **esp8266 by ESP8266 Community**, depending on your board.
4. Open [`DeskBuddyV3/DeskBuddyV3.ino`](DeskBuddyV3/DeskBuddyV3.ino). Keep its `DisplayAdapter.h`, `HardwareExtras.h`, and `StorageAdapter.h` in the **same folder**.
5. Set `DISPLAY_TYPE` for your screen. For a first compilation without a display, choose `0`.
6. Keep `ENABLE_HARDWARE_EXTRAS 0` until the actual servo, button/touch module, buzzer, power supply and pins have been checked.
7. Install only the display library needed for your chosen display, select the exact board and port, and click **Verify**.
8. After checking compatible wiring and voltage levels, upload the sketch. Open **Serial Monitor at 115200 baud** to check the access-point address.
9. On your phone, join DeskBuddy's Wi-Fi and open its dashboard.

### 📡 Connect to the phone dashboard

| Setting | Value |
|---|---|
| Wi-Fi network (SSID) | `DeskBuddy-Robot` |
| Wi-Fi password | `buddy1234` |
| Dashboard address | **http://192.168.4.1** |
| Internet required | **No** |

A phone may warn that the DeskBuddy Wi-Fi has **no internet**. Stay connected to that network. The browser dashboard is served by the ESP itself.

The browser can sync the clock, choose a mood, start/pause/reset the timer, care for the pet, select a display page and set a reminder.

> The Wi-Fi password is a default in the source code, not a secret. Change it before using DeskBuddy in an environment where other people might connect.

## 🖥️ Display options

Set `DISPLAY_TYPE` near the top of the selected sketch:

| Value | Output | Typical library |
|---|---|---|
| `0` | Phone/browser only | No display library |
| `1` | SSD1306 128×64 I²C OLED | Adafruit GFX + Adafruit SSD1306 |
| `2` | SH1106 128×64 I²C OLED | Adafruit GFX + Adafruit SH110X |
| `3` | ST7735 SPI TFT | Adafruit GFX + Adafruit ST7735/ST7789 |
| `4` | ST7789 240×240 SPI TFT | Adafruit GFX + Adafruit ST7735/ST7789 |
| `5` | I²C character LCD | Compatible LiquidCrystal_I2C |

Physical display pages: **Face → Clock → Timer → Pet**. In **Auto** mode, pages rotate every four seconds. The phone dashboard can also select one page manually.

V3 graphical displays show the animated eyes and winks. Character LCDs show **text descriptions** rather than graphical eyes. Display modules vary by address, size, rotation and pinout, so check the [wiring guide](docs/DISPLAY_AND_WIRING.md).

## 🐾 Daily use

**Pomodoro:** Start a 25-minute focus session. When it finishes, DeskBuddy switches to a 5-minute break, then back to focus. V3 tracks completed focus sessions during the current boot.

**Virtual pet:** **Play** raises happiness and uses some energy; **Rest** restores energy; **Care** increases both. Happiness and energy gradually decrease while the device runs. Pet data is saved to flash after actions and periodically.

**Clock and reminder:** Sync the clock from your phone after powering on. Set one daily reminder with a time and message. The reminder is stored, but the clock is **not battery-backed**, so sync again after a restart. Spoken alerts require the phone dashboard to be open in a compatible browser.

**Expressions:** Choose from six moods in the dashboard. V3 also performs automatic blinking and occasional single-eye winks. **Sleepy** keeps both eyes closed.

## ⚙️ Optional physical extras

The firmware has these compile-time switches:

```cpp
#define ENABLE_HARDWARE_EXTRAS 0
#define ENABLE_SERVO 1
#define ENABLE_TOUCH 1
#define ENABLE_BUZZER 1
```

Set `ENABLE_HARDWARE_EXTRAS` to `1` **only after** verifying the exact board and connected modules. The three individual switches control which extras are included when the main extras switch is enabled.

- **Servo:** Mood-dependent head positioning; needs a suitable separately regulated supply.
- **Button / touch input:** Active-low digital input can trigger a happy reaction.
- **Active buzzer:** Brief feedback beep on a touch event; **not** speech.

**Power safety:** For basic development, power the ESP development board through its USB socket using a laptop or a reputable regulated 5 V USB power bank. Do not connect loose lithium cells directly to ESP pins, and do not power a servo from an ESP32 3.3 V GPIO. Confirm all board-specific pin assignments, supply ratings and wiring before switching on. See the [user manual](docs/USER_MANUAL.md) and [display & wiring guide](docs/DISPLAY_AND_WIRING.md).

## 📁 Repository structure

```text
Desk-Buddy/
├── DeskBuddy.ino                 # Original prototype
├── DeskBuddyV1/                  # Version 1 sketch
├── DeskBuddyV2/                  # Version 2 sketch and adapters
├── DeskBuddyV3/                  # Latest sketch and adapters
│   ├── DeskBuddyV3.ino
│   ├── DisplayAdapter.h
│   ├── HardwareExtras.h
│   └── StorageAdapter.h
├── DeskBuddyUniversal/          # Earlier universal firmware
├── simulator/
│   └── index.html                # Offline fullscreen V3 simulator
├── docs/
│   ├── USER_MANUAL.md
│   ├── DISPLAY_AND_WIRING.md
│   ├── TROUBLESHOOTING.md
│   └── PROJECT_REPORT.md
├── wokwi/
│   └── diagram.json              # Starter virtual wiring reference
├── HARDWARE_GUIDE.md
├── CHANGELOG.md
├── README.md
├── LICENSE
└── .github/workflows/             # Firmware CI and simulator deployment
```

## 📚 Documentation

| Guide | What's inside |
|---|---|
| [User manual](docs/USER_MANUAL.md) | Setup, controls, study tools, Wi-Fi, power and limitations |
| [Display & wiring](docs/DISPLAY_AND_WIRING.md) | Display choices, libraries, reference pins and electrical cautions |
| [Troubleshooting](docs/TROUBLESHOOTING.md) | Build, upload, Wi-Fi and display issues |
| [School project report](docs/PROJECT_REPORT.md) | Project overview, architecture, algorithms and conclusions |
| [V2 technical README](DeskBuddyV2/README.md) | V2 layout and configuration |
| [Original hardware guide](HARDWARE_GUIDE.md) | Legacy hardware notes |
| [Changelog](CHANGELOG.md) | Changes across firmware versions and recent repository updates |
| [Release notes & validation](docs/RELEASE_NOTES.md) | Current release readiness, known limits and hardware test checklist |

## 📷 Demo and verification

The [interactive browser simulator](simulator/index.html) is available now for a software preview. **No physical hardware photos or demo video have been published or verified yet.** The screenshots above show the browser simulator only. A real hardware demo and screenshots should be added only after the actual ESP board and display are tested. The [release validation checklist](docs/RELEASE_NOTES.md) tracks those steps.

## 🏷️ Versioning and releases

**V1, V2 and V3 are firmware folder versions, not published GitHub Releases.** See the [changelog](CHANGELOG.md) for changes and [release notes](docs/RELEASE_NOTES.md) for the remaining validation work. A stable tagged release will follow hardware verification.

## 🧪 Testing and limitations

- Earlier **GitHub Actions ESP32 compilation checks passed** for V1, V2 and V3; do not interpret that as a guarantee for the latest commits or all configurations.
- **Physical testing is pending** on the actual ESP board, screen and optional components.
- Board families, display modules and third-party libraries can require different initialization or pin mappings.
- Some ESP8266 TFT SPI pins conflict with optional servo/buzzer defaults. Resolve conflicts before enabling extras.
- The standalone browser simulator **illustrates features**, but is not a cycle-accurate ESP32 simulation.
- Voice alerts come from the phone browser, not an onboard speaker.
- No RTC means the clock must be resynced after power loss.

Found an issue? Use the repository's **Issues** tab with your board model, selected `DISPLAY_TYPE`, Arduino compile output and relevant wiring details. Avoid posting Wi-Fi passwords that you have customized.

## 📄 License

Licensed under the **[MIT License](LICENSE)**. **Copyright © 2026 Hariharan.**

You may use, modify, share and distribute the project, including commercially, provided the required copyright and license notice is retained. The software is provided **as is**, without warranty.

---

**Built to make study sessions a little more interactive.** 🤖📚
