#!/usr/bin/env python3
"""Record actual gentle Game traversal in native 320x240 with hints off/on.

Requires an ffmpeg executable with rawvideo input and libvpx encoding. The
recording clock is fixed simulation time, not host performance or CYD FPS.
"""
from __future__ import annotations
import argparse
import csv
import hashlib
import json
from pathlib import Path
import shutil
import subprocess
import tempfile

from build import ROOT, compiler, core_sources
from capture_living_game import identity, git, digest


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--output", type=Path, default=ROOT / "build/living-motion")
    parser.add_argument("--cxx")
    parser.add_argument("--ffmpeg", default="ffmpeg")
    args = parser.parse_args()
    output = args.output.resolve(); output.mkdir(parents=True, exist_ok=True)
    sources = core_sources()
    def inputs():
        result = identity(sources)
        for relative in ("tools/record_living_motion.py", "tests/living_motion.cpp",
                         "tests/fixtures/hidden/hidden-complete-v3.wander.hex"):
            result[relative] = digest(ROOT / relative)
        return result
    initial = inputs()
    receipt = {"schema": 1, "kind": "ordinary-input-native-slow-traversal", "ordinary_input": True,
               "physical_device_tested": False, "sampled_simulation_interval_ms": 34,
               "video_framerate": "500/17", "resolution": [320, 240], "speed_setting": "gentle",
               "calm_motion": True, "commit": git("rev-parse", "HEAD"),
               "tree": git("rev-parse", "HEAD^{tree}"), "dirty": bool(git("status", "--porcelain")),
               "inputs": initial, "videos": []}
    cxx = compiler(args.cxx, "c++")
    receipt["compiler"] = subprocess.check_output(cxx + ["--version"], text=True).splitlines()[0]
    with tempfile.TemporaryDirectory(prefix="living-motion-", dir=ROOT / "build") as temporary:
        native = Path(temporary); executable = native / "living_motion"
        command = cxx + ["-std=c++17", "-O2", "-Wall", "-Wextra", "-Wpedantic", "-I" + str(ROOT / "include"),
                         str(ROOT / "tests/living_motion.cpp"), *sources, "-o", str(executable)]
        receipt["compile_command"] = command
        with (output / "compile.log").open("w") as log:
            subprocess.run(command, cwd=ROOT, stdout=log, stderr=subprocess.STDOUT, check=True)
        receipt["executable_sha256"] = digest(executable)
        with (output / "input.log").open("w") as log:
            subprocess.run([str(executable), str(native)], cwd=ROOT, stdout=log, stderr=subprocess.STDOUT, check=True)
        with (output / "encoding.log").open("w") as log:
            for raw in sorted(native.glob("*.rgb")):
                target = output / raw.with_suffix(".webm").name
                command = [args.ffmpeg, "-hide_banner", "-y", "-f", "rawvideo", "-pixel_format", "rgb24",
                           "-video_size", "320x240", "-framerate", "500/17", "-i", str(raw),
                           "-c:v", "libvpx", "-b:v", "650k", "-crf", "10", "-pix_fmt", "yuv420p", "-an", str(target)]
                subprocess.run(command, stdout=log, stderr=subprocess.STDOUT, check=True)
                csv_path = raw.with_suffix(".csv"); shutil.copy2(csv_path, output / csv_path.name)
                rows = list(csv.DictReader(csv_path.open()))
                expected = len(rows) * 320 * 240 * 3
                if raw.stat().st_size != expected:
                    raise RuntimeError("Recording byte count does not match fixed-size sampled frames")
                receipt["videos"].append({"file": target.name, "frames": len(rows),
                    "simulation_duration_ms": len(rows) * 34, "rgb24_sha256": digest(raw),
                    "bytes": target.stat().st_size, "sha256": digest(target), "command": command})
    if inputs() != initial:
        raise RuntimeError("Source changed during recording; repeat from a stable snapshot")
    receipt["input_fingerprint"] = hashlib.sha256(json.dumps(initial, sort_keys=True).encode()).hexdigest()
    receipt["outputs"] = {p.name: {"bytes": p.stat().st_size, "sha256": digest(p)} for p in sorted(output.iterdir()) if p.suffix in (".webm", ".csv", ".log")}
    (output / "source-receipt.json").write_text(json.dumps(receipt, indent=2) + "\n")
    (output / "README.md").write_text(
        "# Rainward slow traversal\n\nActual shared C++ Game frames at native 320×240, captured after two "
        "17ms ordinary input updates per frame and encoded at 500/17 frames/s. The video follows "
        "simulation time. It does not measure host throughput, SPI transfer or physical CYD FPS.\n\n"
        "The unchanged v3 ordinary-input completion journal starts evaluation; normal menus begin "
        "and complete Rainward, select gentle walking and calm motion, then return to camp for each "
        "clip. Crown follows the upper pressure path; Willow follows the lower garden path. Each "
        "clip ends with a one-second stationary observation. Hints-off/on pairs use the same movement "
        "driver and visible settings. No position or progression injection is used.\n\n"
        "CSV files retain every sampled pose, heading, route, elapsed simulation time and source RGB565 "
        "hash. VP8 is a delivery encoding, so encoded pixels are not the renderer's exact RGB565 output. "
        "The receipt binds raw RGB24 hashes, source inputs and each delivered clip.\n")
    print((output / "input.log").read_text().splitlines()[-5:])
    print(output)


if __name__ == "__main__":
    main()
