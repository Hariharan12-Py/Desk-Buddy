# DeskBuddy V4 Phase 1 Browser Expression Lab

Open `simulator/v4/index.html` in a modern browser. The HTML is self-contained: download just index.html and open it locally in Chrome. The GitHub code viewer and raw.githubusercontent.com do not execute HTML as an interactive page. No server, Wi-Fi, or ESP board is needed.

Features: eight moods, eased eye glances, automatic blinking and winking, manual eye actions, gaze control, adjustable animation speed, diagnostics, fullscreen, and a link back to the unchanged V3 simulator.

The embedded browser engine (also maintained separately as `engine.js` for testing) is a dependency-free JavaScript counterpart to `DeskBuddyV4/ExpressionEngine.h`. Run its Node.js smoke tests with `node --test tests/v4_browser.test.cjs`.

This is a **behavioral preview**, not an ESP32 hardware emulator. The V4 Phase 1 firmware remains a standalone OLED demonstration; this page does not control a physical device. Existing V3 simulator and firmware remain unchanged.
