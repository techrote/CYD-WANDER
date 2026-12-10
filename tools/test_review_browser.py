#!/usr/bin/env python3
"""Play the actual retained clips and open the review gallery offline."""
from __future__ import annotations

import argparse
import hashlib
import json
from pathlib import Path

from browser_capture import capture_page
from review_assets import verify_review_assets


def main() -> None:
    from playwright.sync_api import sync_playwright
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--directory", type=Path, required=True)
    parser.add_argument("--browser", choices=("firefox", "chromium"), default="firefox")
    parser.add_argument("--output", type=Path, required=True)
    args = parser.parse_args()
    directory, output = args.directory.resolve(), args.output.resolve()
    output.mkdir(parents=True, exist_ok=True)
    inventory = verify_review_assets(directory)
    errors, network, videos = [], [], []
    with sync_playwright() as playwright:
        browser = getattr(playwright, args.browser).launch(headless=True)
        context = browser.new_context(viewport={"width": 1100, "height": 900}, offline=True)
        page = context.new_page()
        page.on("pageerror", lambda error: errors.append(str(error)))
        page.on("request", lambda request: network.append(request.url) if request.url.startswith(("http:", "https:")) else None)
        page.goto((directory / "001REVIEW.html").as_uri())
        page.wait_for_function("Array.from(document.images).every(i=>i.complete && i.naturalWidth>0)")
        assert page.locator("video").count() == 4, "Owner review must expose all four actual clips"
        for index in range(4):
            video = page.locator("video").nth(index)
            video.scroll_into_view_if_needed()
            video.evaluate("v=>{v.muted=true;v.load();}")
            page.wait_for_function("i=>{const v=document.querySelectorAll('video')[i];return v.readyState>=2 && v.videoWidth===320 && v.videoHeight===240;}", arg=index)
            video.evaluate("v=>v.play()")
            page.wait_for_function("i=>document.querySelectorAll('video')[i].currentTime>=0.15", arg=index)
            video.evaluate("v=>v.pause()")
            state = video.evaluate("v=>({src:v.getAttribute('src'),width:v.videoWidth,height:v.videoHeight,duration:v.duration,currentTime:v.currentTime,error:v.error?.code||null})")
            assert state["error"] is None and 10 <= state["duration"] <= 18
            video.screenshot(path=str(output / f"clip-{index + 1}.png"))
            state["sha256"] = hashlib.sha256((directory / state["src"]).read_bytes()).hexdigest()
            videos.append(state)
        page.evaluate("window.scrollTo(0,0)")
        capture_page(page, output / "review.png")
        page.get_by_role("link", name="Browse the complete native playthrough").click()
        page.wait_for_function("Array.from(document.images).every(i=>i.complete && i.naturalWidth>0)")
        assert page.locator("figure").count() == 116, "Complete ordinary native gallery must remain accessible"
        assert not errors and not network
        report = {"browser": args.browser, "version": browser.version, "offline_file_url": True,
                  "review_inventory": inventory, "videos": videos, "gallery_frames": 116,
                  "page_errors": errors, "network_requests": network, "physical_device_tested": False,
                  "test_driver_sha256": hashlib.sha256(Path(__file__).read_bytes()).hexdigest(),
                  "review_html_sha256": hashlib.sha256((directory / "001REVIEW.html").read_bytes()).hexdigest()}
        (output / "report.json").write_text(json.dumps(report, indent=2) + "\n")
        print(json.dumps({"browser": args.browser, "version": browser.version, "actual_clips_played": len(videos),
                          "gallery_frames": 116, "offline": True, "report": str(output / "report.json")}))
        context.close(); browser.close()


if __name__ == "__main__":
    main()
