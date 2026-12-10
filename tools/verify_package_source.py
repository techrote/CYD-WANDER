#!/usr/bin/env python3
"""Bind an extracted delivery to the independent Git commit, tree and source.

This is separate from checking a package against its own manifest. No files are
extracted from the source tar, no code in a package is executed, and no hardware
is accessed. The repository must contain the claimed commit in its Git history.
"""
from __future__ import annotations

import argparse
import hashlib
import json
from pathlib import Path, PurePosixPath
import re
import subprocess
import tarfile

ROOT = Path(__file__).resolve().parents[1]


def git(repository: Path, *arguments: str) -> bytes:
    return subprocess.check_output(["git", "-C", str(repository), *arguments])


def source_paths(tree: dict[str, tuple[str, str]], kind: str) -> set[str]:
    """Independent enumeration of the documented compilation input boundary."""
    if kind not in ("firmware", "browser"):
        raise ValueError("Unknown build-receipt kind")
    platform = "esp32" if kind == "firmware" else "web"
    prefixes = ("src/game/", "src/render/", "src/display/", "src/ui/", f"src/platform/{platform}/")
    result = {name for name in tree if name.startswith(prefixes) or
              (name.startswith("include/") and name.endswith((".h", ".hpp")))}
    result.add("tools/build_identity.py")
    if kind == "firmware":
        result.update(("platformio.ini", "tools/pio_receipt.py"))
    else:
        result.add("tools/build.py")
        result.update(("tests/fixtures/hidden/hidden-complete-v3.wander.hex",
                       "tests/fixtures/hidden/manifest.json",
                       "docs/living-landscapes/EVALUATE-RAINWARD.md"))
        result.update(name for name in tree if name.startswith("web/"))
    return result


def verify_media(package: Path, repository: Path, package_commit: str) -> list[dict]:
    """Authenticate retained captures against their declared clean Git source.

    A later media/documentation commit can carry earlier captures. Every input
    in each receipt must still match the package commit, so a runtime change
    cannot silently keep an obsolete gameplay gallery under a new source label.
    """
    result = []
    if not (package / "001REVIEW.html").is_file():
        return result
    for folder in ("gameplay", "world-gallery", "motion"):
        directory = package / "docs/living-landscapes" / folder
        receipt = json.loads((directory / "source-receipt.json").read_text())
        commit, tree = receipt["commit"], receipt["tree"]
        if (receipt.get("dirty") is not False or
                not all(isinstance(x, str) and re.fullmatch(r"[0-9a-f]{40}", x) for x in (commit, tree))):
            raise ValueError("Media receipt does not identify a clean Git source: " + folder)
        if git(repository, "rev-parse", commit + "^{tree}").decode().strip() != tree:
            raise ValueError("Media tree differs from its Git commit: " + folder)
        inputs, outputs = receipt["inputs"], receipt["outputs"]
        fingerprint = hashlib.sha256(json.dumps(inputs, sort_keys=True).encode()).hexdigest()
        if not inputs or not outputs or fingerprint != receipt["input_fingerprint"]:
            raise ValueError("Incomplete media receipt: " + folder)
        for name, digest in inputs.items():
            path = PurePosixPath(name)
            if path.is_absolute() or ".." in path.parts or "\\" in name or ":" in name:
                raise ValueError("Unsafe media input path")
            for identity in (commit, package_commit):
                data = git(repository, "show", identity + ":" + name)
                if hashlib.sha256(data).hexdigest() != digest:
                    raise ValueError("Media input differs from declared or package source: " + name)
        for name, record in outputs.items():
            if PurePosixPath(name).name != name or "\\" in name or ":" in name:
                raise ValueError("Unsafe media output path")
            path = directory / name
            if (not path.is_file() or path.stat().st_size != record["bytes"] or
                    hashlib.sha256(path.read_bytes()).hexdigest() != record["sha256"]):
                raise ValueError("Retained media differs from its capture receipt: " + name)
        result.append({"folder": folder, "capture_commit": commit, "capture_tree": tree,
                       "inputs_verified_against_capture_and_package_git": len(inputs),
                       "retained_outputs_verified": len(outputs)})
    return result


def verify(package: Path, repository: Path = ROOT, expected_commit: str | None = None) -> dict:
    manifest = json.loads((package / "manifest.json").read_text())
    commit, claimed_tree = manifest["source_commit"], manifest["source_tree"]
    if not all(isinstance(value, str) and re.fullmatch(r"[0-9a-f]{40}", value)
               for value in (commit, claimed_tree)):
        raise ValueError("Source identity must contain full SHA-1 Git object IDs")
    if expected_commit is not None and commit != expected_commit:
        raise ValueError("Package commit differs from independently requested source")
    if manifest.get("source_dirty") is not False:
        raise ValueError("A dirty-source package cannot qualify")
    actual_tree = git(repository, "rev-parse", commit + "^{tree}").decode().strip()
    if actual_tree != claimed_tree:
        raise ValueError("Package tree differs from independently retained Git commit")
    tree = {}
    for item in git(repository, "ls-tree", "-r", "-z", commit).split(b"\0"):
        if not item:
            continue
        meta, name = item.split(b"\t", 1)
        mode, kind, blob = meta.decode().split()
        if kind != "blob" or mode not in ("100644", "100755"):
            raise ValueError("Unsupported non-regular source entry")
        tree[name.decode()] = (mode, blob)
    receipt = json.loads((package / "build-receipt.json").read_text())
    inputs = receipt["inputs"]
    if set(inputs) != source_paths(tree, receipt["kind"]):
        raise ValueError("Receipt compilation input inventory differs from Git source")
    fingerprint = hashlib.sha256(json.dumps(inputs, sort_keys=True).encode()).hexdigest()
    if fingerprint != receipt["input_fingerprint"] or fingerprint != manifest["build_input_fingerprint"]:
        raise ValueError("Build input fingerprints disagree")
    for name, sha256 in inputs.items():
        data = git(repository, "cat-file", "blob", tree[name][1])
        if hashlib.sha256(data).hexdigest() != sha256:
            raise ValueError("Compiled source input differs from Git: " + name)
    archive = package / "source.tar.gz"
    checked = {}
    if receipt["kind"] == "firmware":
        with tarfile.open(archive, "r:gz") as source:
            members = source.getmembers()
            if len(members) > 10000 or sum(m.size for m in members) > 100_000_000:
                raise ValueError("Unexpected source archive size")
            seen = set()
            for member in members:
                path = PurePosixPath(member.name)
                if path.is_absolute() or ".." in path.parts or "\\" in member.name or ":" in member.name:
                    raise ValueError("Unsafe source archive path")
                if member.name in seen:
                    raise ValueError("Duplicate source archive entry")
                seen.add(member.name)
                if member.isdir():
                    continue
                if not member.isfile() or member.name not in tree:
                    raise ValueError("Unlisted or non-regular source archive entry")
                extracted = source.extractfile(member)
                if extracted is None:
                    raise ValueError("Unreadable source archive entry")
                data = extracted.read()
                expected_mode, expected_blob = tree[member.name]
                actual_blob = hashlib.sha1(b"blob " + str(len(data)).encode() + b"\0" + data).hexdigest()
                if actual_blob != expected_blob:
                    raise ValueError("Archived source differs from Git: " + member.name)
                if bool(member.mode & 0o111) != (expected_mode == "100755"):
                    raise ValueError("Archived source executable mode differs from Git")
                checked[member.name] = actual_blob
        if set(checked) != set(tree):
            raise ValueError("Source archive omitted committed files")
    media = verify_media(package, repository, commit)
    return {"schema": 1, "source_commit": commit, "source_tree": actual_tree,
            "expected_commit_matched": expected_commit is not None,
            "build_kind": receipt["kind"], "git_source_files": len(tree),
            "receipt_inputs_verified_against_git": len(inputs),
            "source_archive_files_verified_against_git": len(checked),
            "source_archive_required": receipt["kind"] == "firmware",
            "retained_media": media,
            "physical_board_tested": False}


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("package", type=Path)
    parser.add_argument("--repository", type=Path, default=ROOT)
    parser.add_argument("--expected-commit")
    parser.add_argument("--output", type=Path)
    args = parser.parse_args()
    report = verify(args.package.resolve(), args.repository.resolve(), args.expected_commit)
    text = json.dumps(report, indent=2) + "\n"
    if args.output:
        args.output.parent.mkdir(parents=True, exist_ok=True)
        args.output.write_text(text)
    print(text, end="")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
