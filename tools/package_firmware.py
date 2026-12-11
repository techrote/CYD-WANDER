#!/usr/bin/env python3
"""Create a verified, complete four-image CYD flashing package.

Packaging never opens a serial port. Clean committed sources are required unless
--allow-dirty is explicitly requested for an unqualified development package.
"""

from __future__ import annotations

import argparse
import gzip
import hashlib
import json
import os
from pathlib import Path
import shutil
import struct
import subprocess
import sys
import zipfile

from build_identity import verify_receipt
from review_assets import verify_review_assets
from verify_package_source import verify_media

ROOT = Path(__file__).resolve().parents[1]
SEGMENTS = ((0x1000, "bootloader.bin"), (0x8000, "partitions.bin"),
            (0xE000, "boot_app0.bin"), (0x10000, "firmware.bin"))


def git(*args: str) -> str:
    return subprocess.check_output(["git", *args], cwd=ROOT, text=True).strip()


def sha256(path: Path) -> str:
    return hashlib.sha256(path.read_bytes()).hexdigest()


def partition_app_size(data: bytes) -> int:
    """Reject a mismatched partition image before producing a flash command."""
    for index in range(0, len(data) - 31, 32):
        magic, kind, subtype, offset, size = struct.unpack_from("<HBBII", data, index)
        if magic == 0x50AA and kind == 0 and offset == 0x10000:
            return size
    raise RuntimeError("Partition table has no application at 0x10000")


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--environment", default="cyd")
    parser.add_argument("--allow-dirty", action="store_true")
    parser.add_argument("--media-root", type=Path, help="Root containing source-matched living-game-gallery, living-world-gallery and living-motion captures")
    parser.add_argument("--output", type=Path, default=ROOT / "build" / "delivery")
    args = parser.parse_args()
    commit = git("rev-parse", "HEAD")
    dirty = bool(git("status", "--porcelain", "--untracked-files=all"))
    if dirty and not args.allow_dirty:
        raise RuntimeError("Commit the source changes before packaging, or explicitly use --allow-dirty")
    build = ROOT / ".pio" / "build" / args.environment
    receipt = build / "build-receipt.json"
    build_record = verify_receipt("firmware", receipt)
    pio_home = Path(os.environ.get("PLATFORMIO_CORE_DIR", Path.home() / ".platformio"))
    boot_app = pio_home / "packages" / "framework-arduinoespressif32" / "tools" / "partitions" / "boot_app0.bin"
    sources = {name: (boot_app if name == "boot_app0.bin" else build / name) for _, name in SEGMENTS}
    for name, source in sources.items():
        if not source.is_file() or source.stat().st_size == 0:
            raise RuntimeError(f"Required flash image missing: {source}")
        if name in ("bootloader.bin", "firmware.bin") and source.read_bytes()[0] != 0xE9:
            raise RuntimeError(f"{name} is not an ESP image")
    for (offset, name), (next_offset, _) in zip(SEGMENTS, SEGMENTS[1:]):
        if sources[name].stat().st_size > next_offset - offset:
            raise RuntimeError(f"{name} would overlap the next flash region")
    app_limit = partition_app_size(sources["partitions.bin"].read_bytes())
    if sources["firmware.bin"].stat().st_size > app_limit:
        raise RuntimeError("Firmware exceeds the application partition")
    suffix = "-development" if dirty else ""
    name = f"CYD-WANDER-004-{commit[:12]}{suffix}"
    destination = args.output.resolve() / name
    destination.mkdir(parents=True, exist_ok=True)
    # Existing files cannot silently survive into a package with the same name.
    for previous in destination.iterdir():
        if previous.is_file():
            previous.unlink()
        else:
            shutil.rmtree(previous)
    for filename, source in sources.items():
        shutil.copy2(source, destination / filename)
    elf = build / "firmware.elf"
    if elf.is_file():
        shutil.copy2(elf, destination / elf.name)
    shutil.copy2(ROOT / "platformio.ini", destination / "platformio.ini")
    shutil.copy2(ROOT / "THIRD_PARTY_NOTICES.md", destination / "THIRD_PARTY_NOTICES.md")
    shutil.copy2(ROOT / "START-HERE.md", destination / "START-HERE.md")
    shutil.copy2(ROOT / "tools" / "evaluation_review.html", destination / "001REVIEW.html")
    shutil.copy2(ROOT / "docs" / "living-landscapes" / "PHYSICAL-TESTS.md", destination / "PHYSICAL-TESTS.md")
    for relative in ("docs/hidden-ways/QUALIFICATION.md", "docs/hidden-ways/SAVE-FORMAT.md",
                     "docs/hidden-ways/PHYSICAL-TESTS.md", "docs/renaissance/PHYSICAL-TESTS.md",
                     "docs/living-landscapes/QUALIFICATION.md", "docs/living-landscapes/AUTHORING.md",
                     "docs/living-landscapes/SAVE-FORMAT.md", "docs/living-landscapes/PHYSICAL-TESTS.md",
                     "docs/living-landscapes/PERFORMANCE.md",
                     "docs/living-landscapes/EVALUATE-RAINWARD.md"):
        target = destination / relative
        target.parent.mkdir(parents=True, exist_ok=True)
        shutil.copy2(ROOT / relative, target)
    # Fresh captures can come from the separately qualified native job. Their
    # clean-source receipts remain mandatory and are independently checked
    # against this exact Git commit below; stale 003 media cannot be relabelled.
    fresh = {"gameplay": "living-game-gallery", "world-gallery": "living-world-gallery", "motion": "living-motion"}
    for folder in ("gameplay", "world-gallery", "motion", "adverse", "evidence"):
        gallery = ROOT / "docs" / "living-landscapes" / folder
        if args.media_root is not None and folder in fresh:
            gallery = args.media_root.resolve() / fresh[folder]
            if not gallery.is_dir():
                raise RuntimeError("Missing fresh native review media: " + str(gallery))
        if gallery.is_dir():
            shutil.copytree(gallery, destination / "docs" / "living-landscapes" / folder)
    continuation = ROOT / "docs/living-landscapes-004"
    for guide in ("OWNER-GUIDE.md", "QUALIFICATION.md", "RECOVERY.md"):
        target = destination / "docs/living-landscapes-004" / guide
        target.parent.mkdir(parents=True, exist_ok=True)
        shutil.copy2(continuation / guide, target)
    evaluation = destination / "evaluation-journals"
    evaluation.mkdir(exist_ok=True)
    (evaluation / "three-journeys-complete-v3.wander").write_bytes(bytes.fromhex(
        (ROOT / "tests/fixtures/hidden/hidden-complete-v3.wander.hex").read_text()))
    shutil.copy2(ROOT / "tests/fixtures/hidden/manifest.json", evaluation / "provenance.json")
    shutil.copy2(ROOT / "docs/living-landscapes/EVALUATE-RAINWARD.md", evaluation / "README.md")
    (destination / "tools").mkdir(exist_ok=True)
    shutil.copy2(ROOT / "tools" / "transfer_journal.py", destination / "tools" / "transfer_journal.py")
    shutil.copytree(ROOT / "third_party", destination / "third_party")
    shutil.copy2(receipt, destination / "build-receipt.json")
    resource_report = ROOT / "build" / "qualification" / "firmware-resources.json"
    if resource_report.is_file():
        resource = json.loads(resource_report.read_text(encoding="utf-8"))
        if (resource.get("source_commit") != commit or resource.get("source_dirty") is not False or
                resource.get("linked_elf", {}).get("sha256") != sha256(elf)):
            raise RuntimeError("Firmware resource report is stale; regenerate it for this clean source and ELF")
        shutil.copy2(resource_report, destination / "resource-report.json")
    shutil.copy2(ROOT / "tools" / "package_verify.py", destination / "verify.py")
    source_archive = subprocess.check_output(["git", "archive", "--format=tar", "HEAD"], cwd=ROOT)
    (destination / "source.tar.gz").write_bytes(gzip.compress(source_archive, mtime=0))
    (destination / "living-landscapes-004.patch").write_bytes(subprocess.check_output(
        ["git", "diff", "--binary", "6c3a013c1957daa47b718a858ca4d8a9f75ece2d", "HEAD"], cwd=ROOT))
    (destination / "flash.bat").write_text(
        '@echo off\r\nsetlocal\r\ncd /d "%~dp0"\r\n'
        'if "%~1"=="" (\r\n  echo Usage: flash.bat COM_PORT\r\n  echo Example: flash.bat COM7\r\n  exit /b 2\r\n)\r\n'
        'python verify.py\r\nif errorlevel 1 exit /b %errorlevel%\r\n'
        'python -m esptool --chip esp32 --port "%~1" --baud 460800 --before default_reset --after hard_reset '
        'write_flash --flash_mode dio --flash_freq 40m --flash_size 4MB '
        '0x1000 bootloader.bin 0x8000 partitions.bin 0xe000 boot_app0.bin 0x10000 firmware.bin\r\n'
        'exit /b %errorlevel%\r\n', encoding="ascii", newline="")
    (destination / "flash.sh").write_text(
        '#!/bin/sh\nset -eu\ncd "$(dirname "$0")"\n'
        'if [ "$#" -ne 1 ]; then echo "Usage: ./flash.sh /dev/ttyUSB0" >&2; exit 2; fi\n'
        'python3 verify.py\n'
        'exec python3 -m esptool --chip esp32 --port "$1" --baud 460800 --before default_reset --after hard_reset '
        'write_flash --flash_mode dio --flash_freq 40m --flash_size 4MB '
        '0x1000 bootloader.bin 0x8000 partitions.bin 0xe000 boot_app0.bin 0x10000 firmware.bin\n', encoding="ascii")
    (destination / "flash.sh").chmod(0o755)
    (destination / "README-FLASH.md").write_text(
        f"# CYD-WANDER / Living Landscapes 004 firmware\n\nSource commit: `{commit}`.\n\n"
        "**Experimental / Draft / HOLD for independent qualification and owner evaluation.** "
        "Read `START-HERE.md` before playing, transferring journals or evaluating hardware.\n\n"
        f"Source tree dirty at packaging: **{dirty}**. The source archive contains the committed tree only.\n\n"
        "Target: classic ESP32-2432S028R, 320x240 ILI9341, resistive XPT2046, 4 MB flash, no PSRAM. "
        "This is not firmware for the S3 or capacitive-touch variants.\n\n"
        "The original six-reach journey remains complete. Its homecoming opens "
        "the four Far Lanterns; that second homecoming opens the four Hidden Ways. "
        "Its ending opens the linked Rainward Commons water network. All four journeys "
        "have independent endings and remain accessible. "
        "A completed Hidden Ways save can begin Rainward without replay.\n\n"
        "Open `001REVIEW.html` for native gameplay clips and visible water-state comparisons "
        "before considering a separately authorized device evaluation.\n\n"
        "1. Identify the connected board and its serial port.\n"
        "2. Install Python, then `python -m pip install esptool==4.11.0`.\n"
        "3. Close serial monitors. Run `flash.bat COM7` on Windows, substituting your actual port, "
        "or `sh flash.sh /dev/ttyUSB0` on Linux.\n"
        "4. If connection fails, hold BOOT, tap RESET, then retry. Release BOOT once connected.\n\n"
        "The scripts write all four required images. They do not erase the entire chip; the NVS save "
        "partition remains intact. To remove a saved expedition, use the game's new-game confirmation.\n\n"
        "`PHYSICAL-TESTS.md` is the unrun Rainward owner evaluation matrix; "
        "the retained classic matrix is under `docs/renaissance`. Concise "
        "qualification and four-era save guides are under `docs/living-landscapes`; "
        "the complete source/evidence is in `source.tar.gz`. Optional journal "
        "transfer uses `python tools/transfer_journal.py backup --port YOUR_PORT backup.wander` "
        "or `restore --port YOUR_PORT backup.wander`; install pyserial first and close "
        "other serial monitors. Only an explicitly supplied port is opened.\n\n"
        "`manifest.json` records SHA-256 and size for every package file. The flash scripts verify these "
        "before opening a serial port; `python verify.py` also checks them independently. "
        "The manifest detects corruption, not publisher identity. `firmware.elf` supports debugging. "
        "Compilation and host tests do not establish physical LCD orientation, touch response or frame rate.\n",
        encoding="utf-8")
    verify_review_assets(destination)
    if not dirty:
        verify_media(destination, ROOT, commit)
    checksums = [sha256(item) + "  " + item.relative_to(destination).as_posix()
                 for item in sorted(destination.rglob("*")) if item.is_file() and item.name not in ("SHA256SUMS", "manifest.json")]
    (destination / "SHA256SUMS").write_text("\n".join(checksums) + "\n", encoding="utf-8")
    files = {path.relative_to(destination).as_posix(): {"bytes": path.stat().st_size, "sha256": sha256(path)}
             for path in sorted(destination.rglob("*")) if path.is_file()}
    manifest = {
        "schema": 1,
        "source_commit": commit,
        "source_tree": git("rev-parse", "HEAD^{tree}"),
        "source_dirty": dirty,
        "source_archive_scope": "committed HEAD",
        "build_input_fingerprint": build_record["input_fingerprint"],
        "environment": args.environment,
        "board": "ESP32-2432S028R",
        "flash_bytes": 4194304,
        "application_partition_bytes": app_limit,
        "flash_mode": "dio",
        "flash_frequency_hz": 40000000,
        "lcd_frequency_hz": 40000000,
        "physical_board_tested": False,
        "segments": [{"offset": f"0x{offset:x}", "file": filename} for offset, filename in SEGMENTS],
        "files": files,
    }
    (destination / "manifest.json").write_text(json.dumps(manifest, indent=2) + "\n", encoding="utf-8")
    archive = destination.with_suffix(".zip")
    with zipfile.ZipFile(archive, "w", compression=zipfile.ZIP_DEFLATED) as package:
        for path in sorted(destination.rglob("*")):
            if path.is_file():
                package.write(path, f"{name}/{path.relative_to(destination).as_posix()}")
    print(json.dumps({"package": str(archive), "bytes": archive.stat().st_size,
                      "sha256": sha256(archive), "source_commit": commit}, indent=2))
    return 0


if __name__ == "__main__":
    try:
        raise SystemExit(main())
    except (RuntimeError, subprocess.CalledProcessError) as error:
        print(f"Packaging failed: {error}", file=sys.stderr)
        raise SystemExit(1)
