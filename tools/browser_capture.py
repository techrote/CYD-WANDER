"""Bounded recovery for the observed Chromium capture-surface readiness error."""
from __future__ import annotations

import json
from pathlib import Path


def capture_page(page, path: Path, *, full_page: bool = True) -> dict:
    """Require a real screenshot; never substitute a viewport or skip failure.

    The hosted Windows Chromium failure occurred after WASM readiness but before
    the first screenshot. Readiness did not imply a presented compositor frame.
    Wait for two animation boundaries, then retry only that specific protocol
    error, at most three attempts. Every attempt remains beside the output.
    """
    from playwright.sync_api import Error
    path = Path(path)
    report = {"file": path.name, "full_page": full_page, "attempts": [], "captured": False}
    receipt = path.with_suffix(".capture.json")
    for attempt in range(1, 4):
        page.evaluate("() => new Promise((resolve,reject) => {const deadline=setTimeout(()=>reject(new Error('Capture animation readiness timed out')),5000);requestAnimationFrame(()=>requestAnimationFrame(()=>{clearTimeout(deadline);resolve();}));})")
        state = page.evaluate("() => ({ready:document.readyState,visibility:document.visibilityState,width:document.documentElement.scrollWidth,height:document.documentElement.scrollHeight})")
        record = {"attempt": attempt, "document": state}
        report["attempts"].append(record)
        try:
            page.screenshot(path=str(path), full_page=full_page)
        except Error as error:
            record["error"] = str(error)
            receipt.write_text(json.dumps(report, indent=2) + "\n", encoding="utf-8")
            if attempt == 3 or "Page.captureScreenshot" not in str(error) or "Unable to capture screenshot" not in str(error):
                raise
            continue
        report["captured"] = True
        receipt.write_text(json.dumps(report, indent=2) + "\n", encoding="utf-8")
        return report
    raise AssertionError("Unreachable capture attempt state")
