from pathlib import Path
from playwright.sync_api import sync_playwright

ROOT = Path(__file__).resolve().parents[1]
html = (ROOT / "simulator" / "index.html").read_text(encoding="utf-8")
out = ROOT / "docs" / "screenshots"
out.mkdir(parents=True, exist_ok=True)

with sync_playwright() as pw:
    browser = pw.chromium.launch(headless=True)
    desktop = browser.new_page(viewport={"width": 1440, "height": 900}, device_scale_factor=1)
    desktop.set_content(html, wait_until="load")
    desktop.wait_for_timeout(900)
    desktop.screenshot(path=str(out / "simulator-desktop.png"), full_page=True, animations="disabled")

    mobile = browser.new_page(viewport={"width": 390, "height": 844}, device_scale_factor=1, is_mobile=True, has_touch=True)
    mobile.set_content(html, wait_until="load")
    mobile.wait_for_timeout(900)
    mobile.screenshot(path=str(out / "simulator-mobile.png"), full_page=True, animations="disabled")
    browser.close()
