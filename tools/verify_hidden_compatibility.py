#!/usr/bin/env python3
"""Compile the exact qualified v3 reader and check explicit recovery exports.

Run tools/build.py host first. The immutable 6c3a013c reader comes from local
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
BASE = "6c3a013c1957daa47b718a858ca4d8a9f75ece2d"
TREE = "cc00462366b02fe02903b5cac60c943941e16299"


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--cxx", default=os.environ.get("CXX", "c++"))
    args = parser.parse_args()
    tree = subprocess.check_output(["git", "rev-parse", BASE + "^{tree}"], cwd=ROOT, text=True).strip()
    if tree != TREE:
        raise RuntimeError("Qualified Hidden Ways source tree identity mismatch")
    output = ROOT / "build" / "hidden-decoder"
    inputs = {}
    headers=["include/wander/"+n+".h" for n in ("campaign","storage","hidden","routes")]
    source_files=["src/game/"+n+".cpp" for n in ("campaign","content","storage","hidden","hidden_content","routes","save_codec")]
    for relative in headers+source_files:
        target = output / relative
        target.parent.mkdir(parents=True, exist_ok=True)
        data = subprocess.check_output(["git", "show", BASE + ":" + relative], cwd=ROOT)
        target.write_bytes(data)
        inputs[relative] = hashlib.sha256(data).hexdigest()
    reader = output / "reader.cpp"
    reader.write_text(READER)
    executable = output / ("reader.exe" if os.name == "nt" else "reader")
    command = shlex.split(args.cxx) + ["-std=c++17", "-O1", "-I" + str(output / "include"), str(reader),
                                     *[str(output / p) for p in source_files], "-o", str(executable)]
    subprocess.run(command, check=True)
    fixtures = ROOT / "tests/fixtures/hidden"
    manifest = json.loads((fixtures / "manifest.json").read_text())
    if (manifest["producer_commit"], manifest["producer_tree"]) != (BASE, TREE):
        raise RuntimeError("Fixture producer does not match the qualified v3 reader")
    cases = []
    for item in manifest["fixtures"]:
        path = fixtures / item["file"]
        data = bytes.fromhex(path.read_text().strip())
        if len(data) != item["bytes"] or hashlib.sha256(data).hexdigest() != item["sha256"]:
            raise RuntimeError("Genuine v3 fixture identity changed: " + path.name)
        cases.append((path, "journal", True))
    for name, kind, accepted in (("hidden-recovery-payload", "payload", True), ("hidden-recovery-journal", "journal", True),
                                 ("current-payload", "payload", False), ("current-journal", "journal", False)):
        cases.append((ROOT / "build" / ("v4-" + name + ".hex"), kind, accepted))
    checks = []
    for path, kind, accepted in cases:
        if not path.is_file():
            raise RuntimeError(f"Missing {path}; run the native living_state_test first")
        result = subprocess.check_output([str(executable), str(path), kind, "accept" if accepted else "reject"], text=True).strip()
        if accepted:
            data = bytes.fromhex(path.read_text().strip())
            expected = data[12:-4] if kind == "journal" else data
            if bytes.fromhex(result) != expected:
                raise RuntimeError("Frozen v3 reader changed recovered fields: " + path.name)
        checks.append({"file": path.name, "frozen_v3_reader": "accepted" if accepted else "rejected", "byte_exact": accepted})
    report = {"v3_commit": BASE, "v3_tree": TREE, "source_sha256": inputs, "checks": checks,
              "checks_passed": len(checks), "full_v4_readable_by_v3": False,
              "explicit_hidden_recovery_readable_by_v3": True}
    (output / "report.json").write_text(json.dumps(report, indent=2) + "\n")
    print(json.dumps(report, indent=2))
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
