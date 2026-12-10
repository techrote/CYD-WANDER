#!/usr/bin/env python3
"""Exercise actual ESP32 transfer bodies with native fake I/O boundaries.

No serial port is opened. Production function bodies and the bounded UART
dispatch block are extracted verbatim; Parser, Game and storage are real.
Clock/UART/NVS and a requested terrain-allocation failure are simulated.
"""
from pathlib import Path
import argparse
import hashlib
import importlib.util
import os
import shlex
import subprocess
import sys

ROOT = Path(__file__).resolve().parents[1]


def function(source: str, signature: str) -> str:
    start = source.index(signature)
    opening = source.index("{", start)
    depth = 1
    end = opening + 1
    # The selected small transfer functions have no braces in string literals.
    # Fail closed if a future edit changes their boundary syntax.
    while depth and end < len(source):
        depth += (source[end] == "{") - (source[end] == "}")
        end += 1
    if depth:
        raise ValueError("Unclosed production function: " + signature)
    return source[start:end]


def main() -> None:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--source-root", type=Path, default=ROOT)
    parser.add_argument("--platform-source", type=Path)
    parser.add_argument("--cli-source", type=Path)
    parser.add_argument("--sanitize", action="store_true")
    args = parser.parse_args()
    source_root = args.source_root.resolve()
    platform = args.platform_source or source_root / "src/platform/esp32/main.cpp"
    source = platform.read_text()
    cli = args.cli_source or source_root / "tools/transfer_journal.py"
    spec = importlib.util.spec_from_file_location("review_transfer_cli", cli)
    module = importlib.util.module_from_spec(spec)
    sys.modules[spec.name] = module
    spec.loader.exec_module(module)
    class Captured(Exception):
        pass
    class CaptureWrite:
        def write(self, data):
            self.command = data
            raise Captured
    stream = CaptureWrite()
    try:
        module.export_bytes(stream, 0.1)
    except Captured:
        pass
    if not hasattr(stream, "command"):
        raise ValueError("Production export CLI did not emit its handshake")
    parts = [function(source, "size_t readSlot("), function(source, "void importJournal(")]
    setup = function(source, "void setup()")
    boot_start = setup.index("  uint8_t a[wander::storage::kRecordSize]")
    boot_end = setup.index("  visions::display::Config cfg;", boot_start)
    parts.append("void loadAtBoot() {\n" + setup[boot_start:boot_end] + "\n}")
    if "void expireTransfer()" in source:
        parts.append(function(source, "void expireTransfer()"))
    parts.append(function(source, "void transferByte("))
    loop = function(source, "void loop()")
    start = loop.index("  for(unsigned serialBytes=")
    before = "  expireTransfer();\n"
    if loop[:start].endswith(before):
        start -= len(before)
    end = loop.index("  const uint64_t tickStart=", start)
    parts.append("void drainSerial() {\n" + loop[start:end] + "\n}")
    template = (ROOT / "tests/fixtures/serial_dispatch.cpp.in").read_text()
    source_hash = hashlib.sha256(source.encode()).hexdigest()
    cli_hash = hashlib.sha256(cli.read_bytes()).hexdigest()
    output = ROOT / "build" / "serial-review" / (source_hash[:12] + "-" + cli_hash[:12]) / ("sanitize" if args.sanitize else "native")
    output.mkdir(parents=True, exist_ok=True)
    translation = output / "serial_dispatch.cpp"
    generated = template.replace("// PRODUCTION_TRANSFER_BODIES", "\n\n".join(parts))
    generated = generated.replace("// PRODUCTION_RECOVERY_BYTES", "const char recoveryCommand[]={" + ",".join(map(str, stream.command)) + "};")
    translation.write_text(generated)
    executable = output / ("serial-dispatch-sanitized" if args.sanitize else "serial-dispatch")
    core = [p for folder in ("game", "render", "display", "ui")
            for p in sorted((source_root / "src" / folder).rglob("*.cpp"))]
    flags = (["-O1", "-g", "-fsanitize=address,undefined", "-fno-omit-frame-pointer"]
             if args.sanitize else ["-O2"])
    command = shlex.split(os.environ.get("CXX", "c++")) + [
        "-std=c++17", "-Wall", "-Wextra", "-Wpedantic", *flags,
        "-I" + str(source_root / "include"), str(translation), *map(str, core), "-o", str(executable)]
    subprocess.run(command, check=True)
    print("Production ESP32 source SHA256", source_hash, flush=True)
    print("Production CLI source SHA256", cli_hash, flush=True)
    subprocess.run([str(executable)], check=True)


if __name__ == "__main__":
    main()
