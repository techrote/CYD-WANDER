#!/usr/bin/env python3
"""Package the offline browser build with an explicit source identity."""

from __future__ import annotations

import argparse
import hashlib
import json
from pathlib import Path
import shutil
import subprocess
import sys
import zipfile

from build_identity import verify_receipt

ROOT = Path(__file__).resolve().parents[1]


def git(*args: str) -> str:
    return subprocess.check_output(["git", *args], cwd=ROOT, text=True).strip()


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--allow-dirty", action="store_true")
    parser.add_argument("--output", type=Path, default=ROOT / "build" / "delivery")
    args = parser.parse_args()
    source = ROOT / "build" / "web"
    build_record = verify_receipt("browser", source / "build-receipt.json")
    for filename in ("index.html", "wander.js"):
        if not (source / filename).is_file():
            raise RuntimeError(f"Missing browser build file: {source / filename}")
    if (source / "wander.wasm").exists():
        raise RuntimeError("Browser package requires the offline SINGLE_FILE build")
    commit = git("rev-parse", "HEAD")
    dirty = bool(git("status", "--porcelain", "--untracked-files=all"))
    if dirty and not args.allow_dirty:
        raise RuntimeError("Commit source changes before packaging, or explicitly use --allow-dirty")
    suffix = "-development" if dirty else ""
    name = f"CYD-WANDER-Browser-{commit[:12]}{suffix}"
    destination = args.output.resolve() / name
    if destination.exists():
        shutil.rmtree(destination)
    shutil.copytree(source, destination)
    shutil.copy2(ROOT / "START-HERE.md", destination / "START-HERE.md")
    (destination / "tools").mkdir(exist_ok=True)
    shutil.copy2(ROOT / "tools" / "transfer_journal.py", destination / "tools" / "transfer_journal.py")
    shutil.copy2(ROOT / "THIRD_PARTY_NOTICES.md", destination / "THIRD_PARTY_NOTICES.md")
    shutil.copytree(ROOT / "third_party", destination / "third_party")
    (destination / "000PLAY.bat").write_text(
        '@echo off\r\nstart "" "%~dp0index.html"\r\n', encoding="ascii", newline="")
    (destination / "README-PLAY.md").write_text(
        "# CYD-WANDER / The Lantern Atlas\n\n"
        "**Experimental / Draft / HOLD for independent qualification and owner evaluation.** "
        "Read `START-HERE.md` for play, journal transfer and device evaluation.\n\n"
        "Extract this ZIP into a folder, then double-click `000PLAY.bat` on Windows "
        "or open `index.html` directly in Firefox or Chromium. No installation, "
        "account, internet connection or local server is needed to play.\n\n"
        "This runs the same C++ game and terrain renderer as the CYD firmware. "
        "The page includes keyboard and pointer instructions and save import/export. "
        "A browser's local save belongs to that browser and location; export a "
        "backup before moving the folder or clearing browser data.\n\n"
        "Optional device transfer uses `tools/transfer_journal.py` with Python, "
        "pyserial and an explicitly identified serial port. The offline browser "
        "game itself remains dependency-free and never accesses a board.\n\n"
        "Complete the original six-reach homecoming, then open the atlas and select "
        "FAR LANTERNS to opt into four further reaches. Existing completed journals "
        "can start immediately; both endings and both atlases remain available. "
        "The continuation adds bearing alignment, reversible water routing and a "
        "forgiving remembered-note instrument. Keepsakes remain optional.\n\n"
        f"Source commit: `{commit}`.\n\n"
        f"Source: https://github.com/techrote/CYD-WANDER/tree/{commit}\n\n"
        f"Source tree dirty at packaging: **{dirty}**.\n\n"
        "`manifest.json` records each package file's bytes and SHA-256. "
        "With Python installed, `python verify.py` checks for file corruption. "
        "The browser version is a playable evaluator; its timing does not measure "
        "an ESP32 board or physical LCD.\n", encoding="utf-8")
    shutil.copy2(ROOT / "tools" / "package_verify.py", destination / "verify.py")
    files = {}
    for path in sorted(destination.rglob("*")):
        if path.is_symlink():
            raise RuntimeError(f"Unexpected symbolic link: {path}")
        if path.is_file():
            data = path.read_bytes()
            files[path.relative_to(destination).as_posix()] = {
                "bytes": len(data), "sha256": hashlib.sha256(data).hexdigest()}
    manifest = {"schema": 1, "source_commit": commit,
                "source_tree": git("rev-parse", "HEAD^{tree}"), "source_dirty": dirty,
                "build_input_fingerprint": build_record["input_fingerprint"],
                "runtime": "Emscripten 3.1.74, C++17, embedded WebAssembly",
                "files": files}
    (destination / "manifest.json").write_text(json.dumps(manifest, indent=2) + "\n", encoding="utf-8")
    archive = destination.with_suffix(".zip")
    with zipfile.ZipFile(archive, "w", compression=zipfile.ZIP_DEFLATED) as package:
        for path in sorted(destination.rglob("*")):
            if path.is_file():
                package.write(path, f"{name}/{path.relative_to(destination).as_posix()}")
    print(json.dumps({"package": str(archive), "bytes": archive.stat().st_size,
                      "sha256": hashlib.sha256(archive.read_bytes()).hexdigest(),
                      "source_commit": commit}, indent=2))
    return 0


if __name__ == "__main__":
    try:
        raise SystemExit(main())
    except (RuntimeError, subprocess.CalledProcessError) as error:
        print(f"Packaging failed: {error}", file=sys.stderr)
        raise SystemExit(1)
