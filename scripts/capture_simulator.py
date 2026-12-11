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


    # Smoke-test interactive controls and timer formatting.
    assert desktop.locator("#timer").inner_text() == "25:00"
    desktop.locator("#start").click()
    desktop.wait_for_timeout(1300)
    timer_value = desktop.locator("#timer").inner_text()
    assert timer_value != "25:00" and timer_value.count(":") == 1 and "." not in timer_value, timer_value
    desktop.locator("#pause").click()
    desktop.locator("#resetTimer").click()
    assert desktop.locator("#timer").inner_text() == "25:00"
    desktop.locator('[data-page="Timer"]').click()
    assert "active" in (desktop.locator('[data-page="Timer"]').get_attribute("class") or "")
    desktop.locator('[data-mood="sleepy"]').click()
    assert "active" in (desktop.locator('[data-mood="sleepy"]').get_attribute("class") or "")
    desktop.locator("#play").click()
    assert desktop.locator("#happyNum").inner_text() == "80"
    desktop.locator("#sync").click()
    assert desktop.locator("#notice").inner_text() == "Clock synced from computer"

    mobile = browser.new_page(viewport={"width": 390, "height": 844}, device_scale_factor=1, is_mobile=True, has_touch=True)
    mobile.set_content(html, wait_until="load")
    mobile.wait_for_timeout(900)
    mobile.screenshot(path=str(out / "simulator-mobile.png"), full_page=True, animations="disabled")
    browser.close()
