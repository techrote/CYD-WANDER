#!/usr/bin/env python3
"""Exercise the real offline WASM game, its DOM controls and save adapter."""

from __future__ import annotations

import argparse
import hashlib
import json
from pathlib import Path
import zlib
from browser_capture import capture_page

ROOT = Path(__file__).resolve().parents[1]


def main() -> int:
    from playwright.sync_api import sync_playwright

    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--executable", help="Optional installed Chromium binary")
    parser.add_argument("--browser-arg", action="append", default=[], help="Additional launch argument, recorded in the result")
    parser.add_argument("--campaign", action="store_true", help="Complete all four expeditions through ordinary input, accelerated simulation ticks")
    parser.add_argument("--living-only", action="store_true", help="Complete Rainward Commons using a genuine frozen v3 journal")
    parser.add_argument("--hidden-only", action="store_true", help="Exercise Hidden Ways using an immutable qualified completed-Far journal")
    parser.add_argument("--fixtures", type=Path, default=ROOT/"tests"/"fixtures"/"legacy", help="Genuine baseline journal fixtures")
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
        # The shell's ready flag is set before its first scheduled canvas frame.
        # Await actual painted output before requesting compositor screenshots.
        page.wait_for_function("document.getElementById('game').getContext('2d').getImageData(0,0,1,1).data[3] === 255", timeout=30000)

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
            options["args"] = ["--no-sandbox", "--disable-dev-shm-usage", *args.browser_arg]
        browser = getattr(playwright, args.browser).launch(**options)
        context = browser.new_context(viewport={"width": 1440, "height": 1000}, offline=True, accept_downloads=True)
        page = context.new_page()
        ready(page)
        screen(page, 0)
        capture_page(page, output / "opening.png")
        check(not errors and not network, "Offline file URL boots without HTTP requests or page errors")

        # Cancellation must never turn a held pointer into a title action.
        x, y = canvas_point(page, 160, 174)
        page.evaluate("document.getElementById('game').addEventListener('pointerdown',e=>window.titlePointer=e.pointerId,{once:true})")
        page.mouse.move(x, y); page.mouse.down()
        page.evaluate("document.getElementById('game').dispatchEvent(new PointerEvent('pointercancel', {pointerId: window.titlePointer}))")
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
        from browser_shell import exercise_shell_input
        shell_input = exercise_shell_input(page, check)
        check(page.title() == 'WANDER — Living Landscapes 004', 'Browser title identifies the Living Landscapes 004 four-journey game')
        (output / 'shell-input.json').write_text(json.dumps(shell_input, indent=2) + '\n')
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
        record_size=value(page,"_wander_record_size()")
        check(all(len(item) == record_size*2 for item in saves.values()), "Two complete journal records are persisted")
        with page.expect_download() as download:
            page.locator("#export-save").click()
        backup = output / "roundtrip.wander"
        download.value.save_as(backup)
        data = backup.read_bytes()
        check(len(data) == record_size and data[:4] == b"WDRJ", "Journal export downloads a full validated-format record")

        # A correctly sized corrupt import must not change current state.
        page.on("dialog", lambda dialog: dialog.accept())
        page.locator("#save-file").set_input_files({"name": "broken.wander", "mimeType": "application/octet-stream", "buffer": bytes(record_size)})
        page.wait_for_function("document.getElementById('save-status').textContent === 'JOURNAL NOT RECOGNISED'")
        check(value(page, "_wander_x()") == paused and value(page, "_wander_screen()") == 2,
              "Corrupt journal import leaves the live journey and screen unchanged")
        page.locator("#save-file").set_input_files(str(backup))
        screen(page, 0)
        check(value(page, "_wander_x()") == paused, "Exported journal restores its exact position")
        page.reload(); page.wait_for_function("document.documentElement.dataset.ready === 'true'")
        check(value(page, "_wander_x()") == paused, "A fresh WASM instance resumes the persisted exact position")
        page.locator("#game").focus(); page.keyboard.press("Enter"); screen(page, 1)
        capture_page(page, output / "exploration.png")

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
        capture_page(page, output / "mobile.png")

        # A mouse at scaled coordinates does not exercise the browser's touch
        # event path. Use a separate real touchscreen-enabled offline context;
        # omit is_mobile because Firefox does not implement that emulation flag.
        touch_context=browser.new_context(viewport={"width":390,"height":844},has_touch=True,offline=True)
        touch_page=touch_context.new_page();ready(touch_page)
        def tap(logical_x,logical_y):
            x,y=canvas_point(touch_page,logical_x,logical_y)
            touch_page.touchscreen.tap(x,y)
            touch_page.wait_for_timeout(80) # A released physical sample reaches the shared controller.
        tap(160,174);screen(touch_page,6)
        tap(160,220);screen(touch_page,9)
        tap(160,220);screen(touch_page,1)
        check(True,"Actual touchscreen taps traverse title, story and help in a narrow offline viewport")
        touch_start=value(touch_page,"_wander_x()")
        tap(160,120);touch_page.wait_for_timeout(400)
        check(value(touch_page,"_wander_x()")>touch_start,"Actual touchscreen tap starts normal shared-core walking")
        tap(160,120);touch_stopped=value(touch_page,"_wander_x()")
        touch_page.wait_for_timeout(180)
        check(value(touch_page,"_wander_x()")==touch_stopped,"Actual touchscreen tap stops walking without held-input leakage")
        tap(300,12);screen(touch_page,2)
        check(touch_page.evaluate("document.documentElement.scrollWidth <= innerWidth + 1"),
              "Actual scaled touchscreen coordinates reach pause with no narrow-layout overflow")
        capture_page(touch_page, output / "mobile-touch.png")
        touch_context.close()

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
        # A valid restore must not replace a live journey before persistence
        # succeeds. Each injection exercises the actual DOM file-input path.
        if hasattr(args,"campaign") and value(page,"_wander_record_size()")>=176:
            restore_fixture=bytes.fromhex((args.fixtures/"completed-postgame.wander.hex").read_text())
            def restore_state():
                return page.evaluate("""()=>{const m=window.wanderTest.module;return {
                  region:m._wander_region(),x:m._wander_x(),lane:m._wander_lane(),
                  screen:m._wander_screen(),beacons:m._wander_beacons(),complete:m._wander_complete(),
                  far:m._wander_far_started(),hidden:m._wander_hidden_started(),
                  slots:Object.fromEntries(Object.entries(localStorage).filter(([k])=>k.startsWith('cyd-wander.journal.')))
                };}""")
            for fault in ("refuse_once","refuse_always","silent_noop"):
                before=restore_state()
                page.evaluate("""fault=>{
                  window.restoreTestOriginalSet=Storage.prototype.setItem;
                  window.restoreTestCalls=0;
                  Storage.prototype.setItem=function(k,v){
                    if(k.startsWith('cyd-wander.journal.')){
                      const first=window.restoreTestCalls++===0;
                      if(fault==='refuse_always'||(fault==='refuse_once'&&first))throw new DOMException('Injected restore refusal','QuotaExceededError');
                      if(fault==='silent_noop'&&first)return;
                    }
                    return window.restoreTestOriginalSet.call(this,k,v);
                  };
                }""",fault)
                page.locator("#save-file").set_input_files({"name":fault+".wander","mimeType":"application/octet-stream","buffer":restore_fixture})
                try:
                    page.wait_for_function("window.restoreTestCalls > 0 && document.getElementById('save-status').textContent === 'RESTORE NOT SAVED'")
                except Exception:
                    print(json.dumps({"restore_fault":fault,"status":page.locator("#save-status").text_content(),
                                      "storage_calls":page.evaluate("window.restoreTestCalls"),"state":restore_state()}),flush=True)
                    raise
                check(restore_state()==before,"Storage "+fault+" rejects a valid restore without changing live state or either journal slot")
                page.evaluate("()=>{Storage.prototype.setItem=window.restoreTestOriginalSet;}")
        campaign=None
        if args.campaign:
            from browser_campaign import exercise_campaign
            campaign=exercise_campaign(browser,url,output,ready,check)
            fixtures=args.fixtures
            for fixture in sorted(fixtures.glob("*.wander.hex")):
                data=bytes.fromhex(fixture.read_text())
                legacy=browser.new_context(offline=True)
                legacy.add_init_script("localStorage.clear();localStorage.setItem('cyd-wander.journal.0',"+json.dumps(data.hex())+");")
                migrated=legacy.new_page();ready(migrated)
                expected={"region":data[40],"x":int.from_bytes(data[36:38],"little"),
                          "lane":int.from_bytes(data[38:40],"little",signed=True),
                          "beacons":data[42].bit_count(),"relics":data[43].bit_count(),
                          "surveys":sum(b.bit_count() for b in data[44:50]),"complete":data[50]&1}
                check(all(value(migrated,"_wander_"+key+"()")==item for key,item in expected.items()),
                      "Legacy browser journal preserves exact progress and pose: "+fixture.stem)
                check(value(migrated,"_wander_far_started()")==0,"Legacy migration leaves the continuation optional: "+fixture.stem)
                with migrated.expect_download() as download:migrated.locator("#export-save").click()
                exported=output/(fixture.stem+"-migrated.wander");download.value.save_as(exported)
                current=exported.read_bytes()
                check(len(current)==record_size and current[12+8:12+43]==data[12+8:12+43],
                      "Migrated export preserves every original state/settings field: "+fixture.stem)
                # A repaired outer and inner CRC must not bless semantic damage.
                bad=bytearray(current);bad[12+43]=2 # completed continuation without opting in
                bad[8:12]=((int.from_bytes(data[8:12],"little")+1)&0xffffffff).to_bytes(4,"little")
                inner_end=len(bad)-8;outer_end=len(bad)-4
                bad[inner_end:outer_end]=zlib.crc32(bad[12:inner_end]).to_bytes(4,"little")
                bad[outer_end:]=zlib.crc32(bad[:outer_end]).to_bytes(4,"little")
                mixed=browser.new_context(offline=True)
                mixed.add_init_script("localStorage.clear();for(const [key,value] of Object.entries("+
                  json.dumps({"cyd-wander.journal.0":data.hex(),"cyd-wander.journal.1":bad.hex()})+"))localStorage.setItem(key,value);")
                recovered=mixed.new_page();ready(recovered)
                check(all(value(recovered,"_wander_"+key+"()")==item for key,item in expected.items()) and value(recovered,"_wander_far_started()")==0,
                      "Mixed-size slots reject semantically corrupt newest journal with repaired CRCs: "+fixture.stem)
                mixed.close();legacy.close()
            check(len(list(fixtures.glob("*.wander.hex")))==4,"All four genuine baseline journal fixtures were exercised in the browser")
        hidden_upgrade=None
        if (args.campaign or args.hidden_only) and record_size>=176:
            from browser_hidden import exercise_hidden_upgrade
            hidden_upgrade=exercise_hidden_upgrade(browser,url,output,ready,check)
        living_upgrade=None
        if (args.campaign or args.living_only) and record_size>=192:
            from browser_living import exercise_living_upgrade
            living_upgrade=exercise_living_upgrade(browser,url,output,ready,check)
        check(not errors and not network, "All browser flows finish without page errors or network dependencies")
        receipt=args.directory.resolve()/"build-receipt.json"
        source_receipt=json.loads(receipt.read_text()) if receipt.is_file() else {}
        result = {"browser": args.browser, "version": browser.version, "launch_arguments":options.get("args",[]), "offline_file_url": True,
                  "checks_passed": len(passed), "checks": passed, "page_errors": errors,
                  "network_requests": network, "physical_device_tested": False,
                  "actual_browser_touchscreen_context":True,
                  "build_input_fingerprint":source_receipt.get("input_fingerprint"),
                  "test_driver_sha256":hashlib.sha256(Path(__file__).read_bytes()).hexdigest(),
                  "capture_helper_sha256":hashlib.sha256((ROOT/'tools/browser_capture.py').read_bytes()).hexdigest(),
                  "tested_files":{name:hashlib.sha256((args.directory/name).read_bytes()).hexdigest() for name in ("index.html","app.js","wander.js")},
                  "complete_campaign_witness":bool(campaign),
                  "complete_three_journey_witness":bool(campaign and campaign.get("hidden_journey")),
                  "opposite_order_optional_free_v2_upgrade":bool(hidden_upgrade),
                  "complete_four_journey_witness":bool(campaign and campaign.get("living_journey")),
                  "opposite_order_optional_free_v3_upgrade":bool(living_upgrade)}
        (output / "report.json").write_text(json.dumps(result, indent=2) + "\n", encoding="utf-8")
        print(json.dumps(result, indent=2))
        context.close(); browser.close()
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
