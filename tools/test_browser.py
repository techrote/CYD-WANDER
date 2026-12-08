#!/usr/bin/env python3
"""Exercise the real offline WASM game, its DOM controls and save adapter."""

from __future__ import annotations

import argparse
import json
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]


def main() -> int:
    from playwright.sync_api import sync_playwright

    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--executable", help="Optional installed Chromium binary")
    parser.add_argument("--browser", choices=("chromium", "firefox"), default="chromium")
    parser.add_argument("--directory", type=Path, default=ROOT / "build" / "web")
    parser.add_argument("--output", type=Path, default=ROOT / "build" / "browser-checks")
    args = parser.parse_args()
    url = (args.directory.resolve() / "index.html").as_uri()
    output = args.output.resolve()
    output.mkdir(parents=True, exist_ok=True)
    passed = []
    errors = []
    network = []

    def check(value, description):
        if not value:
            raise AssertionError(description)
        passed.append(description)

    def ready(page):
        page.on("pageerror", lambda error: errors.append(str(error)))
        page.on("request", lambda request: network.append(request.url) if request.url.startswith(("https:", "http:")) else None)
        page.goto(url)
        page.wait_for_function("document.documentElement.dataset.ready === 'true'", timeout=30000)

    def value(page, expression):
        return page.evaluate("window.wanderTest.module." + expression)

    def screen(page, expected):
        page.wait_for_function("window.wanderTest.module._wander_screen() === " + str(expected), timeout=3000)

    def canvas_point(page, x, y):
        page.locator("#game").scroll_into_view_if_needed()
        box = page.locator("#game").bounding_box()
        return box["x"] + x * box["width"] / 320, box["y"] + y * box["height"] / 240

    with sync_playwright() as playwright:
        options = {"headless": True}
        if args.executable:
            options["executable_path"] = args.executable
        if args.browser == "chromium":
            options["args"] = ["--no-sandbox", "--disable-dev-shm-usage"]
        browser = getattr(playwright, args.browser).launch(**options)
        context = browser.new_context(viewport={"width": 1440, "height": 1000}, offline=True, accept_downloads=True)
        page = context.new_page()
        ready(page)
        screen(page, 0)
        page.screenshot(path=str(output / "opening.png"), full_page=True)
        check(not errors and not network, "Offline file URL boots without HTTP requests or page errors")

        # Cancellation must never turn a held pointer into a title action.
        x, y = canvas_point(page, 160, 174)
        page.mouse.move(x, y); page.mouse.down()
        page.evaluate("document.getElementById('game').dispatchEvent(new PointerEvent('pointercancel', {pointerId: 1}))")
        page.mouse.up()
        screen(page, 0)
        check(value(page, "_wander_screen()") == 0, "Pointer cancellation leaves the title unchanged")

        # Native toolbar elements retain Enter and Space activation.
        page.locator("#help-button").focus(); page.keyboard.press("Enter")
        screen(page, 9); page.keyboard.press("Escape"); screen(page, 0)
        page.wait_for_function("!document.getElementById('help-button').disabled")
        page.locator("#help-button").focus(); page.keyboard.press("Space")
        screen(page, 9); page.keyboard.press("Escape"); screen(page, 0)
        check(True, "Toolbar help works from the title with native Enter and Space activation")

        page.locator("#game").focus()
        for expected in (6, 9, 1):
            page.keyboard.press("Enter"); screen(page, expected)
        check(True, "Normal input traverses title, prologue, help and exploration")
        start = value(page, "_wander_x()")
        page.keyboard.down("w"); page.wait_for_timeout(600); page.keyboard.up("w")
        moved = value(page, "_wander_x()")
        check(moved > start, "Keyboard motion changes the shared C++ terrain camera")
        page.keyboard.down("w")
        page.evaluate("window.dispatchEvent(new Event('blur'))")
        page.keyboard.up("w"); screen(page, 2)
        paused = value(page, "_wander_x()")
        page.wait_for_timeout(150)
        check(value(page, "_wander_x()") == paused, "Blur clears held movement and pauses simulation")
        page.locator("#journal-button").click(); screen(page, 4)
        page.keyboard.press("Escape"); screen(page, 2)
        page.locator("#atlas-button").click(); screen(page, 3)
        page.keyboard.press("Escape"); screen(page, 2)
        check(True, "Journal and atlas toolbar controls work while paused and return to pause")

        page.wait_for_function("Object.keys(localStorage).filter(k => k.startsWith('cyd-wander.journal.')).length === 2")
        saves = page.evaluate("Object.fromEntries(Object.entries(localStorage).filter(([k]) => k.startsWith('cyd-wander.journal.')))")
        check(all(len(item) == 192 for item in saves.values()), "Two complete journal records are persisted")
        with page.expect_download() as download:
            page.locator("#export-save").click()
        backup = output / "roundtrip.wander"
        download.value.save_as(backup)
        data = backup.read_bytes()
        check(len(data) == 96 and data[:4] == b"WDRJ", "Journal export downloads a full validated-format record")

        # A correctly sized corrupt import must not change current state.
        page.on("dialog", lambda dialog: dialog.accept())
        page.locator("#save-file").set_input_files({"name": "broken.wander", "mimeType": "application/octet-stream", "buffer": bytes(96)})
        page.wait_for_function("document.getElementById('save-status').textContent === 'JOURNAL NOT RECOGNISED'")
        check(value(page, "_wander_x()") == paused and value(page, "_wander_screen()") == 2,
              "Corrupt journal import leaves the live journey and screen unchanged")
        page.locator("#save-file").set_input_files(str(backup))
        screen(page, 0)
        check(value(page, "_wander_x()") == paused, "Exported journal restores its exact position")
        page.reload(); page.wait_for_function("document.documentElement.dataset.ready === 'true'")
        check(value(page, "_wander_x()") == paused, "A fresh WASM instance resumes the persisted exact position")
        page.locator("#game").focus(); page.keyboard.press("Enter"); screen(page, 1)
        page.screenshot(path=str(output / "exploration.png"), full_page=True)

        if page.evaluate("document.fullscreenEnabled"):
            page.locator("#fullscreen").click()
            page.wait_for_function("Boolean(document.fullscreenElement)")
            page.evaluate("document.exitFullscreen()")
            check(True, "Fullscreen enters and exits with the live game intact")
        page.set_viewport_size({"width": 390, "height": 844})
        x, y = canvas_point(page, 300, 12)
        page.mouse.click(x, y); screen(page, 2)
        check(page.evaluate("document.documentElement.scrollWidth <= innerWidth + 1"),
              "Narrow layout fits the viewport and scaled canvas hit-testing reaches pause")
        page.screenshot(path=str(output / "mobile.png"), full_page=True)

        # Install corrupted saves before page startup, after any prior pagehide
        # save has finished. The previous complete slot must be recovered.
        entries = sorted(saves.items(), key=lambda item: int.from_bytes(bytes.fromhex(item[1])[8:12], "little"))
        prior_key, prior = entries[0]
        newest_key, newest = entries[1]
        corrupted = newest[:48] + ("00" if newest[48:50] != "00" else "ff") + newest[50:]
        recovery = browser.new_context(offline=True)
        recovery.add_init_script("localStorage.clear(); for (const [key,value] of Object.entries(" +
                                 json.dumps({prior_key: prior, newest_key: corrupted}) + ")) localStorage.setItem(key,value);")
        recovery_page = recovery.new_page(); ready(recovery_page)
        prior_x = int.from_bytes(bytes.fromhex(prior)[36:38], "little")
        check(value(recovery_page, "_wander_x()") == prior_x,
              "A corrupt newest browser slot falls back to the previous complete journey")
        recovery.close()

        unavailable = browser.new_context(offline=True)
        unavailable.add_init_script("Storage.prototype.setItem = function(){throw new DOMException('Full','QuotaExceededError');};")
        unavailable_page = unavailable.new_page(); ready(unavailable_page)
        unavailable_page.locator("#game").focus(); unavailable_page.keyboard.press("Enter")
        unavailable_page.wait_for_function("document.getElementById('save-status').textContent === 'BACK UP YOUR JOURNAL'")
        check(value(unavailable_page, "_wander_screen()") == 6,
              "Unavailable local storage reports backup guidance without interrupting play")
        unavailable.close()
        check(not errors and not network, "All browser flows finish without page errors or network dependencies")
        result = {"browser": args.browser, "version": browser.version, "offline_file_url": True,
                  "checks_passed": len(passed), "checks": passed, "page_errors": errors,
                  "network_requests": network, "physical_device_tested": False}
        (output / "report.json").write_text(json.dumps(result, indent=2) + "\n", encoding="utf-8")
        print(json.dumps(result, indent=2))
        context.close(); browser.close()
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
