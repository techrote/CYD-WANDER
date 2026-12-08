#!/usr/bin/env python3
"""Invoke the actual extracted Windows launcher and observe its browser process.

This smoke is separate from Playwright's real browser route. It requires an
actual Windows runner and an extracted package; no launcher stub is substituted.
"""
from __future__ import annotations

import argparse
import hashlib
import json
import os
from pathlib import Path
import subprocess
import sys
import time
from urllib.parse import unquote


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--directory", required=True, type=Path)
    parser.add_argument("--output", required=True, type=Path)
    args = parser.parse_args()
    if os.name != "nt":
        raise RuntimeError("The actual Windows launcher smoke requires a Windows runner")
    package = args.directory.resolve()
    launcher, index = package / "000PLAY.bat", package / "index.html"
    args.output.parent.mkdir(parents=True, exist_ok=True)
    report = {"kind": "actual-extracted-windows-launcher", "package": str(package),
              "launcher_sha256": hashlib.sha256(launcher.read_bytes()).hexdigest(),
              "index_sha256": hashlib.sha256(index.read_bytes()).hexdigest(),
              "source_commit": json.loads((package / "manifest.json").read_text())["source_commit"],
              "browser_route_tested_by_this_smoke": False, "physical_device_tested": False}
    try:
        verified = subprocess.run([sys.executable, str(package / "verify.py")], cwd=package,
                                  text=True, capture_output=True, check=True)
        report["package_verifier"] = verified.stdout
        launch_log = args.output.with_suffix(".launcher.log")
        # A GUI browser can inherit stdout handles. A file avoids waiting for
        # the browser to close a pipe after the batch command itself exits.
        with launch_log.open("w") as log:
            launched = subprocess.run(["cmd.exe", "/d", "/c", str(launcher)], cwd=package,
                                      text=True, stdout=log, stderr=subprocess.STDOUT, timeout=20, check=True)
        report["launcher_exit_code"] = launched.returncode
        report["launcher_output"] = launch_log.read_text()
        # Ask CIM for browser processes only. Enumerating every runner process
        # exceeded the original ten-second query limit on a real Windows job.
        # A cold CIM service may still need one bounded retry. Success continues
        # to require an actual browser command naming this extracted index.
        script = ("Get-CimInstance Win32_Process -Filter \"Name='msedge.exe' OR "
                  "Name='chrome.exe' OR Name='firefox.exe' OR Name='brave.exe' OR Name='opera.exe'\" | "
                  "Select-Object ProcessId,Name,CommandLine | ConvertTo-Json -Compress")
        target = str(index).replace("\\", "/").casefold()
        matches = []
        report["process_query_attempts"] = []
        deadline = time.monotonic() + 45
        while time.monotonic() < deadline:
            timeout = min(30, max(0.1, deadline - time.monotonic()))
            started = time.monotonic()
            try:
                result = subprocess.run(["powershell.exe", "-NoLogo", "-NoProfile", "-NonInteractive", "-Command", script],
                                        text=True, capture_output=True, timeout=timeout, check=True)
            except subprocess.TimeoutExpired:
                report["process_query_attempts"].append({"seconds": time.monotonic() - started,
                                                          "timed_out": True})
                continue
            processes = json.loads(result.stdout) if result.stdout.strip() else []
            if isinstance(processes, dict):
                processes = [processes]
            report["process_query_attempts"].append({"seconds": time.monotonic() - started,
                                                      "timed_out": False, "browser_process_count": len(processes)})
            matches = [p for p in processes if target in unquote(p.get("CommandLine") or "").replace("\\", "/").casefold()]
            if matches:
                break
            time.sleep(0.25)
        report["observed_browser_processes"] = matches
        if not matches:
            raise RuntimeError("Launcher returned successfully but no associated browser command named the extracted index.html")
        report["passed"] = True
    except Exception as error:
        report["passed"] = False
        report["error"] = str(error)
        args.output.write_text(json.dumps(report, indent=2) + "\n")
        raise
    args.output.write_text(json.dumps(report, indent=2) + "\n")
    print(json.dumps(report, indent=2))
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
