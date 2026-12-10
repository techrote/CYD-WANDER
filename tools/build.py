#!/usr/bin/env python3
"""Build the same portable C++ game for host checks or a browser.

No third-party Python modules are required. Firmware uses the pinned PlatformIO
project instead: python -m platformio run -e cyd.
"""

from __future__ import annotations

import argparse
import hashlib
import json
import os
from pathlib import Path
import shlex
import shutil
import subprocess
import sys

from build_identity import inputs, write_receipt

ROOT = Path(__file__).resolve().parents[1]


def run(command: list[str], *, cwd: Path = ROOT) -> None:
    print("+ " + shlex.join(str(item) for item in command), flush=True)
    subprocess.run(command, cwd=cwd, check=True)


def core_sources() -> list[str]:
    return [str(path) for folder in ("game", "render", "display", "ui")
            for path in sorted((ROOT / "src" / folder).rglob("*.cpp"))]


def compiler(value: str | None, default: str) -> list[str]:
    command = shlex.split(value or default)
    if not command or shutil.which(command[0]) is None:
        raise RuntimeError(f"Compiler {command[0] if command else default!r} was not found")
    return command


def build_host(args: argparse.Namespace) -> None:
    output = ROOT / "build" / ("sanitize" if args.sanitize else "native")
    output.mkdir(parents=True, exist_ok=True)
    cxx = compiler(args.cxx or os.environ.get("CXX"), "c++")
    flags = ["-std=c++17", "-Wall", "-Wextra", "-Wpedantic", "-I" + str(ROOT / "include")]
    flags += (["-O1", "-g", "-fno-omit-frame-pointer", "-fsanitize=address,undefined"]
              if args.sanitize else ["-O2"])
    sources = core_sources()
    if not sources:
        raise RuntimeError("No portable game source files were found")
    objects = []
    for source in sources:
        obj = output / (str(Path(source).relative_to(ROOT)).replace("/", "_") + ".o")
        run(cxx + flags + ["-c", source, "-o", str(obj)])
        objects.append(str(obj))
    test_sources = sorted(path for path in (ROOT / "tests").glob("*.cpp") if "test" in path.stem)
    if not test_sources:
        raise RuntimeError("No native test executables were found in tests/*test*.cpp")
    for source in test_sources:
        executable = output / (source.stem + (".exe" if os.name == "nt" else ""))
        run(cxx + flags + [str(source), *objects, "-o", str(executable)])
        run([str(executable)])
    preview = ROOT / "tests" / "preview.cpp"
    if preview.is_file() and not args.sanitize:
        executable = output / ("preview.exe" if os.name == "nt" else "preview")
        run(cxx + flags + [str(preview), *objects, "-o", str(executable)])
        captures = ROOT / "build" / "previews"
        captures.mkdir(parents=True, exist_ok=True)
        run([str(executable), str(captures)])


def build_web(args: argparse.Namespace) -> None:
    initial_inputs = inputs("browser")
    emxx = compiler(args.emxx or os.environ.get("EMXX"), "em++")
    output = ROOT / "build" / "web"
    output.mkdir(parents=True, exist_ok=True)
    (output / "wander.wasm").unlink(missing_ok=True)  # Avoid stale external-WASM builds.
    template = ROOT / "web"
    if not (template / "index.html").is_file():
        raise RuntimeError("web/index.html is missing")
    shutil.copytree(template, output, dirs_exist_ok=True)
    evaluation = output / "evaluation-journals"
    evaluation.mkdir(exist_ok=True)
    frozen = ROOT / "tests" / "fixtures" / "hidden"
    provenance = json.loads((frozen / "manifest.json").read_text())
    saved = bytes.fromhex((frozen / "hidden-complete-v3.wander.hex").read_text())
    expected = next(item for item in provenance["fixtures"] if item["file"] == "hidden-complete-v3.wander.hex")
    if len(saved) != expected["bytes"] or hashlib.sha256(saved).hexdigest() != expected["sha256"]:
        raise RuntimeError("Evaluation journal differs from the frozen ordinary-input fixture")
    (evaluation / "three-journeys-complete-v3.wander").write_bytes(saved)
    (evaluation / "provenance.json").write_text(json.dumps(provenance, indent=2) + "\n")
    shutil.copy2(ROOT / "docs" / "living-landscapes" / "EVALUATE-RAINWARD.md", evaluation / "README.md")
    bridge = ROOT / "src" / "platform" / "web" / "bridge.cpp"
    run(emxx + ["-std=c++17", "-O3", "-DNDEBUG", "-I" + str(ROOT / "include"),
                *core_sources(), str(bridge), "--no-entry", "-sMODULARIZE=1",
                "-sEXPORT_NAME=createWander", "-sENVIRONMENT=web", "-sFILESYSTEM=0", "-sSINGLE_FILE=1",
                "-sALLOW_MEMORY_GROWTH=1", "-sINITIAL_MEMORY=16777216",
                "-sEXPORTED_RUNTIME_METHODS=['ccall','cwrap']",
                "-o", str(output / "wander.js")])
    receipt = output / "build-receipt.json"
    write_receipt("browser", receipt, [path for path in output.rglob("*") if path.is_file() and path != receipt], initial_inputs)
    print(f"Browser build: {output / 'index.html'}", flush=True)
    print("Serve it with: python -m http.server 8000 --directory build/web", flush=True)


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("target", choices=("host", "web", "all"))
    parser.add_argument("--sanitize", action="store_true", help="ASan and UBSan for native checks")
    parser.add_argument("--cxx", help="Native C++17 compiler, default CXX or c++")
    parser.add_argument("--emxx", help="Emscripten compiler, default EMXX or em++")
    args = parser.parse_args()
    if args.target in ("host", "all"):
        build_host(args)
    if args.target in ("web", "all"):
        build_web(args)
    return 0


if __name__ == "__main__":
    try:
        raise SystemExit(main())
    except (RuntimeError, subprocess.CalledProcessError) as error:
        print(f"Build failed: {error}", file=sys.stderr)
        raise SystemExit(1)
