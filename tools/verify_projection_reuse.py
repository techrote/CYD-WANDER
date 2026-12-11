#!/usr/bin/env python3
"""Compare actual renderer frames with the frozen uncached Rainward source.

This is a matched scene/state fixture, not a gameplay or physical timing claim.
The current native suite separately drives ordinary four-journey controls.
"""
from __future__ import annotations
import argparse
from collections import defaultdict
import csv
import hashlib
import json
import os
from pathlib import Path
import shlex
import subprocess
import shutil

from build_identity import inputs

ROOT = Path(__file__).resolve().parents[1]
BASE = "73679ab249cd36517c6f86b8429fa54231b96c3e"
TREE = "09664f7ccede22b0c9ac8791eacd8821df51d6ea"


def digest(path):
    return hashlib.sha256(path.read_bytes()).hexdigest()


def git(*args):
    return subprocess.check_output(["git", *args], cwd=ROOT, text=True).strip()


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--output", type=Path, default=ROOT / "build/projection-reuse")
    parser.add_argument("--cxx", default=os.environ.get("CXX", "c++"))
    args = parser.parse_args()
    if git("rev-parse", BASE + "^{tree}") != TREE:
        raise RuntimeError("Frozen uncached source identity changed")
    output = args.output.resolve(); output.mkdir(parents=True, exist_ok=True)
    baseline = output / "uncached-source"
    retained = {}
    for relative in git("ls-tree", "-r", "--name-only", BASE).splitlines():
        if not relative.startswith(("include/", "src/game/", "src/render/", "src/display/", "src/ui/")):
            continue
        path = baseline / relative; path.parent.mkdir(parents=True, exist_ok=True)
        data = subprocess.check_output(["git", "show", BASE + ":" + relative], cwd=ROOT)
        path.write_bytes(data); retained[relative] = hashlib.sha256(data).hexdigest()
    # Keep the fully frozen first-fourteen-reach gate. Rainward has intentional
    # 004 presentation changes; its cache additionally compares with frozen
    # uncached logic carrying only the current authored presentation inputs.
    matched = output / "uncached-current-presentation"
    shutil.copytree(baseline, matched, dirs_exist_ok=True)
    shutil.copy2(ROOT / "src/render/hidden_landscapes.h", matched / "src/render/hidden_landscapes.h")
    candidate_world = (ROOT / "src/render/world.cpp").read_text()
    start = candidate_world.index("          // Low-amplitude supply ripples")
    end = candidate_world.index("          const bool raisedRim=", start)
    replacement = candidate_world[start:end]
    matched_world = matched / "src/render/world.cpp"
    scalar = matched_world.read_text()
    old_color = "          const unsigned color=(material==RootChannel?240u:248u)+unsigned(std::clamp(7-z/16,1,6));\n"
    if scalar.count(old_color) != 1:
        raise RuntimeError("Frozen water-shade boundary changed")
    matched_world.write_text(scalar.replace(old_color, replacement))
    presentation_inputs = {name: digest(matched / name) for name in
        ("src/render/hidden_landscapes.h", "src/render/world.cpp")}
    initial = inputs("browser")
    harness = {name: digest(ROOT / "tests" / name) for name in ("projection_reuse_test.cpp", "profile_runtime.cpp")}
    commands = {}
    for tag, source, reuse in (("uncached", baseline, 0), ("matched", matched, 0), ("candidate", ROOT, 1)):
        cores = [str(p) for folder in ("game", "render", "display", "ui") for p in sorted((source / "src" / folder).rglob("*.cpp"))]
        executable = output / (tag + (".exe" if os.name == "nt" else ""))
        command = shlex.split(args.cxx) + ["-std=c++17", "-O2", "-DNDEBUG", "-DWANDER_EXPECT_PROJECTION_REUSE=" + str(reuse),
            "-I" + str(source / "include"), str(ROOT / "tests/projection_reuse_test.cpp"), *cores, "-o", str(executable)]
        commands[tag] = command
        with (output / (tag + ".log")).open("w") as log:
            subprocess.run(command, check=True, cwd=ROOT, stdout=log, stderr=subprocess.STDOUT)
            subprocess.run([str(executable), str(output / (tag + ".csv"))], check=True, cwd=ROOT, stdout=log, stderr=subprocess.STDOUT)
    if inputs("browser") != initial or harness != {name: digest(ROOT / "tests" / name) for name in harness}:
        raise RuntimeError("Measured source changed; repeat from a stable snapshot")
    with (output / "uncached.csv").open() as file: reference = list(csv.DictReader(file))
    with (output / "matched.csv").open() as file: matched_rows = list(csv.DictReader(file))
    with (output / "candidate.csv").open() as file: candidate = list(csv.DictReader(file))
    if len(reference) != len(candidate) or len(matched_rows) != len(candidate):
        raise RuntimeError("Renderer comparison work populations differ")
    phases = defaultdict(lambda: {"frames": 0, "uncached_jobs": 0, "candidate_jobs": 0})
    mismatches = []
    preserved_frames = 0
    for index, (original, before, after) in enumerate(zip(reference, matched_rows, candidate)):
        difference = {k: [before[k], after[k]] for k in before if k != "projection_jobs" and before[k] != after[k]}
        if difference: mismatches.append({"sample": index, "comparison": "matched-current-presentation", "difference": difference})
        if int(original["region"]) < 14:
            preserved_frames += 1
            difference = {k: [original[k], after[k]] for k in original if k != "projection_jobs" and original[k] != after[k]}
            if difference: mismatches.append({"sample": index, "comparison": "frozen-fourteen-reach-preservation", "difference": difference})
        phase = phases[before["phase"]]; phase["frames"] += 1
        phase["uncached_jobs"] += int(before["projection_jobs"]); phase["candidate_jobs"] += int(after["projection_jobs"])
    report = {"schema": 1, "reference_commit": BASE, "reference_tree": TREE, "reference_inputs": retained,
        "candidate_commit": git("rev-parse", "HEAD"), "candidate_tree": git("rev-parse", "HEAD^{tree}"),
        "candidate_dirty": bool(git("status", "--porcelain")), "candidate_inputs": initial,
        "harness_sha256": harness, "compile_commands": commands, "frames": len(reference),
        "phases": dict(phases), "mismatches": mismatches, "physical_device_tested": False,
        "frozen_fourteen_reach_frames": preserved_frames, "current_presentation_inputs": presentation_inputs,
        "notes": ["All16 reaches compare pose/state/RGB565 against frozen uncached logic with the current authored water presentation.",
                  "The original first14 reaches also match the fully unchanged frozen renderer; intended Rainward water changes never relax a cache assertion.",
                  "Only hidden_landscapes.h and the bounded channel-ripple shading span are ported into the matched reference; its World retains frozen uncached logic.",
                  "A completed-image reuse removes projection jobs only; rows, UI, input, simulation and LCD transfer are separate work.",
                  "No moving-scene speedup or physical FPS follows from fewer stationary preparation jobs."]}
    (output / "report.json").write_text(json.dumps(report, indent=2) + "\n")
    if mismatches:
        raise RuntimeError("Renderer parity failed; inspect retained report")
    print(json.dumps({"frames": len(reference), "mismatches": 0, "phases": dict(phases), "report": str(output / "report.json")}))


if __name__ == "__main__":
    main()
