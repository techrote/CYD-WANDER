#!/usr/bin/env python3
"""Check a CYD-WANDER extracted package against its SHA-256 manifest."""

from __future__ import annotations

import hashlib
import json
from pathlib import Path, PurePosixPath
import sys


def verify(directory: Path) -> int:
    manifest = json.loads((directory / "manifest.json").read_text(encoding="utf-8"))
    if manifest.get("schema") != 1 or not isinstance(manifest.get("files"), dict):
        raise ValueError("Unsupported package manifest")
    files = manifest["files"]
    if not files:
        raise ValueError("Package manifest contains no files")
    for name, record in files.items():
        if not isinstance(name, str):
            raise ValueError("Manifest contains an invalid file name")
        relative = PurePosixPath(name)
        if (relative.is_absolute() or name != relative.as_posix() or "\\" in name or
                name in (".", "..") or ".." in relative.parts):
            raise ValueError("Manifest contains an invalid file name")
        path = directory / name
        if (not path.is_file() or path.is_symlink() or
                not path.resolve().is_relative_to(directory.resolve())):
            raise ValueError(f"Missing or invalid package file: {name}")
        data = path.read_bytes()
        if len(data) != record["bytes"] or hashlib.sha256(data).hexdigest() != record["sha256"]:
            raise ValueError(f"Size or SHA-256 mismatch: {name}")
    print(f"Verified {len(files)} package files; source {manifest.get('source_commit', 'unknown')}")
    return len(files)


if __name__ == "__main__":
    try:
        verify(Path(__file__).resolve().parent)
    except (OSError, ValueError, KeyError, TypeError) as error:
        print(f"Package verification failed: {error}", file=sys.stderr)
        raise SystemExit(1)
