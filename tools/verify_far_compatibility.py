#!/usr/bin/env python3
"""Compile the exact qualified v2 reader and check explicit recovery exports.

Run tools/build.py host first. The immutable 3254d833 reader comes from local
Git objects, never from the new decoder. No network or device is used.
"""
from __future__ import annotations
import argparse
import hashlib
import json
import os
from pathlib import Path
import shlex
import subprocess

from verify_legacy_compatibility import READER

ROOT = Path(__file__).resolve().parents[1]
BASE = "3254d833604b06a920aeffe15b0194da48108d91"
TREE = "9b2dd7202f1c742aa6ca06b892bbbeddea493ba1"


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--cxx", default=os.environ.get("CXX", "c++"))
    args = parser.parse_args()
    tree = subprocess.check_output(["git", "rev-parse", BASE + "^{tree}"], cwd=ROOT, text=True).strip()
    if tree != TREE:
        raise RuntimeError("Qualified Far Lanterns source tree identity mismatch")
    output = ROOT / "build" / "far-decoder"
    inputs = {}
    for relative in ("include/wander/campaign.h", "include/wander/storage.h", "src/game/campaign.cpp", "src/game/content.cpp", "src/game/storage.cpp"):
        target = output / relative
        target.parent.mkdir(parents=True, exist_ok=True)
        data = subprocess.check_output(["git", "show", BASE + ":" + relative], cwd=ROOT)
        target.write_bytes(data)
        inputs[relative] = hashlib.sha256(data).hexdigest()
    reader = output / "reader.cpp"
    reader.write_text(READER)
    executable = output / ("reader.exe" if os.name == "nt" else "reader")
    command = shlex.split(args.cxx) + ["-std=c++17", "-O1", "-I" + str(output / "include"), str(reader),
                                     str(output / "src/game/campaign.cpp"), str(output / "src/game/content.cpp"),
                                     str(output / "src/game/storage.cpp"), "-o", str(executable)]
    subprocess.run(command, check=True)
    fixtures = ROOT / "tests/fixtures/far"
    manifest = json.loads((fixtures / "manifest.json").read_text())
    if (manifest["producer_commit"], manifest["producer_tree"]) != (BASE, TREE):
        raise RuntimeError("Fixture producer does not match the qualified v2 reader")
    cases = []
    for item in manifest["fixture_files"]:
        path = fixtures / item["file"]
        data = bytes.fromhex(path.read_text().strip())
        if len(data) != item["record_bytes"] or hashlib.sha256(data).hexdigest() != item["record_sha256"]:
            raise RuntimeError("Genuine v2 fixture identity changed: " + path.name)
        cases.append((path, "journal", True))
    for name, kind, accepted in (("far-recovery-payload", "payload", True), ("far-recovery-journal", "journal", True),
                                 ("current-payload", "payload", False), ("current-journal", "journal", False)):
        cases.append((ROOT / "build" / ("v3-" + name + ".hex"), kind, accepted))
    checks = []
    for path, kind, accepted in cases:
        if not path.is_file():
            raise RuntimeError(f"Missing {path}; run the native v3_storage_test first")
        result = subprocess.check_output([str(executable), str(path), kind, "accept" if accepted else "reject"], text=True).strip()
        if accepted:
            data = bytes.fromhex(path.read_text().strip())
            expected = data[12:-4] if kind == "journal" else data
            if bytes.fromhex(result) != expected:
                raise RuntimeError("Frozen v2 reader changed recovered fields: " + path.name)
        checks.append({"file": path.name, "frozen_v2_reader": "accepted" if accepted else "rejected", "byte_exact": accepted})
    report = {"v2_commit": BASE, "v2_tree": TREE, "source_sha256": inputs, "checks": checks,
              "checks_passed": len(checks), "full_v3_readable_by_v2": False,
              "explicit_far_recovery_readable_by_v2": True}
    (output / "report.json").write_text(json.dumps(report, indent=2) + "\n")
    print(json.dumps(report, indent=2))
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
