"""Bind compiled output to the exact portable/platform source bytes."""

from __future__ import annotations

import hashlib
import json
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]


def digest(path: Path) -> str:
    return hashlib.sha256(path.read_bytes()).hexdigest()


def inputs(kind: str) -> dict[str, str]:
    paths = set((ROOT / "include").rglob("*.h"))
    paths.update((ROOT / "include").rglob("*.hpp"))
    for folder in ("game", "render", "display", "ui", "platform/esp32" if kind == "firmware" else "platform/web"):
        paths.update(path for path in (ROOT / "src" / folder).rglob("*") if path.is_file())
    paths.add(ROOT / "tools" / "build_identity.py")
    if kind == "firmware":
        paths.update((ROOT / "platformio.ini", ROOT / "tools" / "pio_receipt.py"))
    elif kind == "browser":
        paths.add(ROOT / "tools" / "build.py")
        paths.update((ROOT / "tests" / "fixtures" / "hidden" / name for name in
                      ("hidden-complete-v3.wander.hex", "manifest.json")))
        paths.add(ROOT / "docs" / "living-landscapes" / "EVALUATE-RAINWARD.md")
        paths.update(path for path in (ROOT / "web").rglob("*") if path.is_file())
    else:
        raise ValueError("Unknown build kind")
    return {path.relative_to(ROOT).as_posix(): digest(path) for path in sorted(paths)}


def write_receipt(kind: str, receipt: Path, outputs: list[Path], expected_inputs: dict | None = None) -> None:
    source = inputs(kind)
    if expected_inputs is not None and source != expected_inputs:
        raise RuntimeError("Source changed during compilation; rebuild a stable snapshot")
    fingerprint = hashlib.sha256(json.dumps(source, sort_keys=True).encode()).hexdigest()
    receipt.write_text(json.dumps({"schema": 1, "kind": kind,
        "input_fingerprint": fingerprint, "inputs": source,
        "outputs": {path.relative_to(ROOT).as_posix(): {"bytes": path.stat().st_size, "sha256": digest(path)}
                    for path in sorted(outputs)}}, indent=2) + "\n", encoding="utf-8")


def verify_receipt(kind: str, receipt: Path) -> dict:
    try:
        record = json.loads(receipt.read_text(encoding="utf-8"))
    except (OSError, ValueError) as error:
        raise RuntimeError("Build receipt is missing or unreadable; rebuild before packaging") from error
    if record.get("schema") != 1 or record.get("kind") != kind or record.get("inputs") != inputs(kind):
        raise RuntimeError("Source differs from the compiled build receipt; rebuild before packaging")
    for relative, identity in record.get("outputs", {}).items():
        path = ROOT / relative
        if not path.is_file() or path.stat().st_size != identity["bytes"] or digest(path) != identity["sha256"]:
            raise RuntimeError(f"Compiled output does not match its receipt: {relative}")
    if not record.get("outputs"):
        raise RuntimeError("Build receipt contains no output files")
    return record
