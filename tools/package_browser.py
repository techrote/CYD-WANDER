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
from review_assets import verify_review_assets
from verify_package_source import verify_media

ROOT = Path(__file__).resolve().parents[1]


def git(*args: str) -> str:
    return subprocess.check_output(["git", *args], cwd=ROOT, text=True).strip()


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--allow-dirty", action="store_true")
    parser.add_argument("--media-root", type=Path, help="Root containing source-matched living-game-gallery, living-world-gallery and living-motion captures")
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
    name = f"CYD-WANDER-Browser-004-{commit[:12]}{suffix}"
    destination = args.output.resolve() / name
    if destination.exists():
        shutil.rmtree(destination)
    shutil.copytree(source, destination)
    shutil.copy2(ROOT / "START-HERE.md", destination / "START-HERE.md")
    shutil.copy2(ROOT / "tools" / "evaluation_review.html", destination / "001REVIEW.html")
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
    shutil.copy2(ROOT / "THIRD_PARTY_NOTICES.md", destination / "THIRD_PARTY_NOTICES.md")
    shutil.copytree(ROOT / "third_party", destination / "third_party")
    (destination / "000PLAY.bat").write_text(
        '@echo off\r\nstart "" "%~dp0index.html"\r\n', encoding="ascii", newline="")
    (destination / "README-PLAY.md").write_text(
        "# CYD-WANDER / Living Landscapes 004\n\n"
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
        "Complete the original six-reach homecoming, then select FAR LANTERNS in "
        "the atlas for a separate four-reach expedition. After its homecoming, "
        "choose HIDDEN WAYS for four reaches with physical forks, optional spurs, "
        "connected mechanisms and opened crossings. A completed Far Lanterns "
        "journal can begin the third journey immediately. Rainward Commons then opens "
        "two connected reaches sharing reversible water and lasting repairs. All four endings and "
        "atlas pages remain available; optional finds never block completion.\n\n"
        "To evaluate Rainward immediately, follow the bundled evaluation-journals/README.md "
        "and explicitly restore its genuine completed-v3 starting point after backing up your own save.\n\n"
        "Open `001REVIEW.html` for actual native slow-travel clips, water-state comparisons and "
        "the ordinary-control gameplay gallery, all available offline.\n\n"
        "Hold left/right to choose a physical path. In Hidden Ways and Rainward, L opens or "
        "closes the local map; touch players can choose Local routes in pause. "
        "A double line marks a visited path; a dashed line with X is closed.\n\n"
        "Back up journal saves all four journeys in a 192-byte v4 record. "
        "Restore accepts complete 96-byte v1, 144-byte v2, 176-byte v3 and 192-byte v4 journals. "
        "Export original only, Export Far Lanterns only and Export Hidden Ways only deliberately omit "
        "later-journey progress for older binaries. Keep a full backup too. "
        "The concise qualification, save-format and owner guides are included "
        "under docs/living-landscapes; full source and evidence are at the link below.\n\n"
        f"Source commit: `{commit}`.\n\n"
        f"Source: https://github.com/techrote/CYD-WANDER/tree/{commit}\n\n"
        f"Source tree dirty at packaging: **{dirty}**.\n\n"
        "`manifest.json` records each package file's bytes and SHA-256. "
        "With Python installed, `python verify.py` checks for file corruption. "
        "The browser version is a playable evaluator; its timing does not measure "
        "an ESP32 board or physical LCD.\n", encoding="utf-8")
    shutil.copy2(ROOT / "tools" / "package_verify.py", destination / "verify.py")
    verify_review_assets(destination)
    if not dirty:
        verify_media(destination, ROOT, commit)
    checksums = []
    for item in sorted(destination.rglob("*")):
        if item.is_file() and item.name not in ("SHA256SUMS", "manifest.json"):
            checksums.append(hashlib.sha256(item.read_bytes()).hexdigest() + "  " + item.relative_to(destination).as_posix())
    (destination / "SHA256SUMS").write_text("\n".join(checksums) + "\n", encoding="utf-8")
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
