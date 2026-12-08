"""PlatformIO post-link receipt; imported by SCons, not run directly."""
from pathlib import Path
import sys

Import("env")  # noqa: F821 - supplied by PlatformIO/SCons
sys.path.insert(0, str(Path(env["PROJECT_DIR"]) / "tools"))  # noqa: F821
from build_identity import inputs, write_receipt
initial_inputs = inputs("firmware")


def record_firmware(source, target, env):
    directory = Path(env.subst("$BUILD_DIR"))
    write_receipt("firmware", directory / "build-receipt.json",
                  [directory / name for name in ("firmware.bin", "firmware.elf", "bootloader.bin", "partitions.bin")], initial_inputs)


env.AddPostAction("$BUILD_DIR/${PROGNAME}.bin", record_firmware)  # noqa: F821
