#!/usr/bin/env python3
"""Measure fixed shared-core scenes on a host; never infer physical CYD FPS."""
from __future__ import annotations
import argparse
import hashlib
import json
import os
from pathlib import Path
import platform
import shlex
import subprocess

ROOT=Path(__file__).resolve().parents[1]

def main() -> int:
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--source-root",type=Path,default=ROOT)
    parser.add_argument("--output",type=Path,default=ROOT/"build"/"runtime-profile.json")
    parser.add_argument("--samples",type=int,default=64)
    parser.add_argument("--cxx",default=os.environ.get("CXX","c++"))
    args=parser.parse_args();source=args.source_root.resolve();output=args.output.resolve()
    output.parent.mkdir(parents=True,exist_ok=True)
    build=output.parent/"profile-build";build.mkdir(exist_ok=True)
    executable=build/"profile-runtime"
    compiler=shlex.split(args.cxx)
    sources=[path for folder in ("game","render","display","ui") for path in sorted((source/"src"/folder).rglob("*.cpp"))]
    command=compiler+["-std=c++17","-O2","-DNDEBUG","-I"+str(source/"include"),str(ROOT/"tests"/"profile_runtime.cpp"),*[str(path) for path in sources],"-o",str(executable)]
    measured_inputs = sources + list((source/"include").rglob("*.h")) + list((source/"src/render").rglob("*.h"))
    def source_bytes():return {path.relative_to(source).as_posix():hashlib.sha256(path.read_bytes()).hexdigest() for path in sorted(set(measured_inputs))}
    initial_inputs=source_bytes()
    subprocess.run(command,check=True)
    measured=subprocess.run([str(executable),str(args.samples)],text=True,capture_output=True)
    if measured.returncode:
        output.with_suffix(".failure.json").write_text(json.dumps({"returncode":measured.returncode,"stdout":measured.stdout,"stderr":measured.stderr,"source_input_sha256":initial_inputs},indent=2)+"\n")
        raise RuntimeError("Profile rejected an invalid measurement: "+measured.stderr.strip())
    data=json.loads(measured.stdout)
    if source_bytes()!=initial_inputs:raise RuntimeError("Profiled source changed during compilation/measurement")
    data["source_input_sha256"]=initial_inputs
    data["source_input_fingerprint"]=hashlib.sha256(json.dumps(initial_inputs,sort_keys=True).encode()).hexdigest()
    def git(*args):return subprocess.check_output(["git",*args],cwd=source,text=True).strip()
    data.update({"source_commit":git("rev-parse","HEAD"),"source_tree":git("rev-parse","HEAD^{tree}"),"source_dirty":bool(git("status","--porcelain","--untracked-files=all")),"host":platform.platform(),"compiler":subprocess.check_output(compiler+["--version"],text=True).splitlines()[0],"build_command":command,"harness_sha256":hashlib.sha256((ROOT/"tests"/"profile_runtime.cpp").read_bytes()).hexdigest(),"notes":["Host timing is not physical CYD or LCD timing.","Terrain rows and UI overlay are measured separately; strip CPU measures the shared bounded pipeline with a discard sink, no display transfer.","The fixed scene uses an identical pose, source-defined seed and reference quality with calm motion; RGB565 hashes bind the compared images.","Scene fixtures explicitly label unrestored or fully restored terrain; these are rendering profiles, not a gameplay progression witness.","RGB565 hashes use a custom word-wise XOR/multiply rolling hash, not standard byte-wise FNV-1a.","Game markers and platform input acquisition are not included in these host scene timings; device telemetry reports their combined frame phase and input/service spans."]})
    data["notes"].append("The projection metric is repeated stationary preparation and includes completed-image reuse when supported. moving_projection measures preparation after each actual forward tick; it is distinct from moving_world_tick and neither includes an LCD transfer.")
    output.write_text(json.dumps(data,indent=2)+"\n")
    print(json.dumps({"profile":str(output),"source":data["source_commit"],"scenes":len(data["scenes"]),"physical_device_tested":False}))
    return 0
if __name__=="__main__":raise SystemExit(main())
