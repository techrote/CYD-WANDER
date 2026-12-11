#!/usr/bin/env python3
"""Focused actual-thread review of the frozen Living Landscapes 004 candidate.

All selected core and witness inputs are checked against the pinned Git commit.
An unsupported TSan startup is INCONCLUSIVE and exits nonzero; it is never PASS.
This does not exercise physical FreeRTOS, LCD DMA, touch acquisition or a board.
"""
from pathlib import Path
import hashlib
import json
import os
import platform
import subprocess
import sys
import time

ROOT = Path(__file__).resolve().parents[1]
SUBJECT = "a290b78f8fd3a9e03188447d1f00f34af3080a7e"
TREE = "745f1733713a3da5623821759ec17a7e2b87617a"
TESTS = {"world_test": "PASS world:", "hidden_world_test": "PASS hidden-world:",
         "living_world_test": "PASS Rainward world:",
         "projection_reuse_test": "PASS projection preparation:"}


def sha(path):
    return hashlib.sha256(path.read_bytes()).hexdigest()


def git(*args):
    return subprocess.check_output(["git", *args], cwd=ROOT)


def main():
    out = ROOT / "build/living-thread-review"
    if out.exists() and any(out.iterdir()):
        raise RuntimeError("Preserve existing evidence; output must be empty")
    out.mkdir(parents=True, exist_ok=True)
    if git("rev-parse", SUBJECT + "^{tree}").decode().strip() != TREE:
        raise RuntimeError("Pinned subject tree differs")
    core = [p for folder in ("game", "render", "display", "ui")
            for p in sorted((ROOT / "src" / folder).rglob("*.cpp"))]
    inputs = {p.relative_to(ROOT).as_posix(): sha(p)
              for folder in ("include", "src/game", "src/render", "src/display", "src/ui")
              for p in sorted((ROOT / folder).rglob("*")) if p.is_file()}
    inputs.update({"tests/" + name + ".cpp": sha(ROOT / "tests" / (name + ".cpp"))
                   for name in TESTS})
    for name, digest in inputs.items():
        if hashlib.sha256(git("show", SUBJECT + ":" + name)).hexdigest() != digest:
            raise RuntimeError("Source differs from selected candidate: " + name)
    report = {"schema": 1, "result": "FAIL", "subject_commit": SUBJECT,
              "subject_tree": TREE, "harness_commit": git("rev-parse", "HEAD").decode().strip(),
              "harness_sha256": sha(Path(__file__)), "inputs": inputs,
              "compiler": subprocess.check_output(["g++", "--version"], text=True).splitlines()[0],
              "host": platform.platform(), "commands": [], "witnesses": {},
              "physical_operations": [], "physical_FreeRTOS_DMA": "NOT RUN"}

    def execute(command, log, environment=None):
        command = list(map(str, command))
        report["commands"].append(command)
        try:
            p = subprocess.run(command, cwd=ROOT, env=environment,
                               stdout=subprocess.PIPE, stderr=subprocess.STDOUT, timeout=240)
            data, code, timeout = p.stdout, p.returncode, False
        except subprocess.TimeoutExpired as error:
            data, code, timeout = error.stdout or b"", None, True
        (out / log).write_bytes(data)
        return {"returncode": code, "timeout": timeout, "log": log,
                "log_sha256": hashlib.sha256(data).hexdigest()}, data.decode(errors="replace")

    result_code = 1
    try:
        # A process startup marker is separate from each real witness's PASS.
        # It runs after sanitizer initialization; no production source is edited.
        marker = out / "runtime_marker.cpp"
        marker.write_text('#include <cstdio>\nnamespace {struct Started {Started(){'
                          'std::fputs("LIVING_THREAD_RUNTIME_BEGIN\\n",stderr);}} started;}\n')
        flags = ["-std=c++17", "-O1", "-g", "-pthread", "-fsanitize=thread",
                 "-fno-omit-frame-pointer", "-I" + str(ROOT / "include")]
        objects = []
        for i, source in enumerate([*core, marker]):
            obj = out / ("core-" + str(i) + ".o")
            build, detail = execute(["g++", *flags, "-c", source, "-o", obj],
                                    "compile-" + str(i) + ".log")
            if build["returncode"] != 0:
                report["failed_build"] = build
                raise RuntimeError("Instrumented core compilation failed")
            objects.append(obj)
        environment = os.environ.copy()
        environment["TSAN_OPTIONS"] = "halt_on_error=1:exitcode=66"
        unsupported = False
        failed = False
        for name, expected in TESTS.items():
            executable = out / name
            build, detail = execute(["g++", *flags, ROOT / "tests" / (name + ".cpp"),
                                     *objects, "-o", executable], name + "-build.log")
            item = {"build": build}
            report["witnesses"][name] = item
            if build["returncode"] != 0:
                item["result"] = "BUILD_FAIL"
                failed = True
                continue
            run, detail = execute([executable], name + ".log", environment)
            started = "LIVING_THREAD_RUNTIME_BEGIN" in detail
            warning = "WARNING: ThreadSanitizer:" in detail or "ThreadSanitizer: data race" in detail
            unsupported_start = not started and any(s in detail for s in (
                "FATAL: ThreadSanitizer: unexpected memory mapping",
                "FATAL: ThreadSanitizer can not mmap the shadow memory",
                "FATAL: ThreadSanitizer: unsupported"))
            passed = run["returncode"] == 0 and started and expected in detail and not warning
            status = "PASS" if passed else "UNSUPPORTED_RUNTIME" if unsupported_start else "FAIL"
            item.update({"run": run, "executable_sha256": sha(executable),
                         "runtime_started": started, "result": status,
                         "pass_lines": [line for line in detail.splitlines() if line.startswith("PASS ")]})
            if not passed:
                item["diagnostic_excerpt"] = detail[-2000:]
            unsupported |= unsupported_start
            failed |= not passed and not unsupported_start
        if any(sha(ROOT / name) != value for name, value in inputs.items()):
            raise RuntimeError("Input changed during thread qualification")
        report["result"] = "FAIL" if failed else "INCONCLUSIVE" if unsupported else "PASS"
        result_code = 1 if failed else 2 if unsupported else 0
    except Exception as error:
        report["error"] = str(error)
    finally:
        report["utc"] = time.strftime("%Y-%m-%dT%H:%M:%SZ", time.gmtime())
        report["outputs"] = {p.name: {"bytes": p.stat().st_size, "sha256": sha(p)}
                             for p in out.iterdir() if p.is_file() and p.suffix == ".log"}
        (out / "receipt.json").write_text(json.dumps(report, indent=2) + "\n")
        print(json.dumps({"result": report["result"], "subject_commit": SUBJECT,
                          "witnesses": report["witnesses"], "error": report.get("error")}))
    return result_code


if __name__ == "__main__":
    sys.exit(main())
