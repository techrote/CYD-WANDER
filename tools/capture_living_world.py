#!/usr/bin/env python3
"""Capture matched-pose native Rainward render fixtures without any HUD.

These are explicit renderer comparisons, not a progression witness. The
ordinary-input gallery is made separately by capture_living_game.py.
"""
from __future__ import annotations
import argparse
import csv
import hashlib
import json
from pathlib import Path
import subprocess
import tempfile

from build import ROOT, compiler, core_sources
from capture_living_game import identity, git, digest
from gallery import contact, read_ppm, write_png


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--output", type=Path, default=ROOT / "build/living-world-gallery")
    parser.add_argument("--cxx")
    args = parser.parse_args()
    output = args.output.resolve(); output.mkdir(parents=True, exist_ok=True)
    sources = core_sources()
    def inputs():
        result = identity(sources)
        for relative in ("tools/capture_living_world.py", "tests/living_world_test.cpp"):
            result[relative] = digest(ROOT / relative)
        return result
    initial = inputs()
    receipt = {"schema": 1, "kind": "fixed-pose-native-renderer-comparisons", "hud": False,
               "ordinary_input": False, "physical_device_tested": False,
               "commit": git("rev-parse", "HEAD"), "tree": git("rev-parse", "HEAD^{tree}"),
               "dirty": bool(git("status", "--porcelain")), "inputs": initial}
    cxx = compiler(args.cxx, "c++")
    receipt["compiler"] = subprocess.check_output(cxx + ["--version"], text=True).splitlines()[0]
    with tempfile.TemporaryDirectory(prefix="living-render-", dir=ROOT / "build") as temporary:
        native = Path(temporary); executable = native / "living_world_test"
        command = cxx + ["-std=c++17", "-O2", "-Wall", "-Wextra", "-Wpedantic", "-I" + str(ROOT / "include"),
                         str(ROOT / "tests/living_world_test.cpp"), *sources, "-o", str(executable)]
        receipt["compile_command"] = command
        with (output / "compile.log").open("w") as log:
            subprocess.run(command, cwd=ROOT, stdout=log, stderr=subprocess.STDOUT, check=True)
        receipt["executable_sha256"] = digest(executable)
        with (output / "checks.log").open("w") as log:
            subprocess.run([str(executable), str(native)], cwd=ROOT, stdout=log, stderr=subprocess.STDOUT, check=True)
        (output / "world-manifest.csv").write_bytes((native / "world-manifest.csv").read_bytes())
        for ppm in native.glob("*.ppm"):
            write_png(output / ppm.with_suffix(".png").name, *read_ppm(ppm))
        for region, edges in ((14, (0, 1, 4)), (15, (0, 1, 2, 4, 5))):
            names = [f"rainward-r{region}-e{edge}-c{state}" for edge in edges for state in (0, 2, 3, 4)]
            contact(native, output / f"region-{region}-comparisons.png", names, 4)
        names = [f"rainward-r{r}-e0-c{state}-look-right" for r in (14,15) for state in (0,1,2,3)]
        contact(native, output / "waterline-studies.png", names, 4)
    if inputs() != initial:
        raise RuntimeError("Source changed while capturing; repeat a stable snapshot")
    rows = list(csv.DictReader((output / "world-manifest.csv").open()))
    receipt["frames"] = len(rows)
    receipt["input_fingerprint"] = hashlib.sha256(json.dumps(initial, sort_keys=True).encode()).hexdigest()
    receipt["outputs"] = {p.name: {"bytes": p.stat().st_size, "sha256": digest(p)} for p in sorted(output.iterdir()) if p.suffix in (".png", ".csv", ".log")}
    (output / "source-receipt.json").write_text(json.dumps(receipt, indent=2) + "\n")
    (output / "README.md").write_text(
        "# Rainward Commons — matched native views\n\n"
        "Actual C++ renderer at 320×240, identical poses/seeds/quality, calm mode, no HUD. "
        "These are rendering fixtures; ordinary-input gameplay is documented separately.\n\n"
        "Columns: HOLD/BASIN unrepaired; MILL/RETURN unrepaired; GARDENS/TERRACES unrepaired; "
        "HOLD/BASIN with both repairs retained. Rows are fixed viewpoints. Individual c1 images "
        "show MILL/BASIN, the intentionally disconnected water state. `world-manifest.csv` records "
        "pose, controls, repair mask, RGB565 hash and changed pixel count against HOLD.\n\n"
        "The source receipt binds every relevant input and output. Neither host rendering nor "
        "joined-worker equality establishes physical LCD timing or touchscreen acceptance.\n")
    print((output / "checks.log").read_text().strip())
    print(output)


if __name__ == "__main__":
    main()
