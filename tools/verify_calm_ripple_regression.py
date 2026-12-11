#!/usr/bin/env python3
"""Witness the rejected draft ripple guard against the zero-frame cache key.

The rejected expression is a 004 implementation draft, not qualified 003.
Neither replay mutates campaign progress or a physical board.
"""
import hashlib
import json
from pathlib import Path
import shutil
import subprocess

ROOT=Path(__file__).resolve().parents[1]

def main():
    out=ROOT/"build/calm-ripple-regression";out.mkdir(parents=True,exist_ok=True)
    bad=out/"rejected-source";bad.mkdir(exist_ok=True)
    tracked=subprocess.check_output(["git","ls-files"],cwd=ROOT,text=True).splitlines()
    names=[n for n in tracked if n.startswith(("include/","src/game/","src/render/","src/display/","src/ui/"))]
    inputs={}
    for name in names:
        source=ROOT/name;target=bad/name;target.parent.mkdir(parents=True,exist_ok=True)
        data=source.read_bytes();target.write_bytes(data);inputs[name]=hashlib.sha256(data).hexdigest()
    path=bad/"src/render/world.cpp";text=path.read_text()
    good="material==FlowChannel&&frame_!=0&&"
    rejected="material==FlowChannel&&!game_calm_&&"
    if text.count(good)!=1:raise RuntimeError("Expected one effective-frame ripple guard")
    path.write_text(text.replace(good,rejected))
    result={"source_commit":subprocess.check_output(["git","rev-parse","HEAD"],cwd=ROOT,text=True).strip(),
            "input_sha256":inputs,"mutation":{"from":good,"to":rejected},
            "physical_device_tested":False,"variants":{}}
    for tag,source in (("candidate",ROOT),("rejected-draft",bad)):
        cores=[str(p) for folder in ("game","render","display","ui") for p in sorted((source/"src"/folder).glob("*.cpp"))]
        exe=out/tag
        command=["c++","-std=c++17","-O2","-I"+str(source/"include"),str(ROOT/"tests/living_feedback_test.cpp"),*cores,"-o",str(exe)]
        subprocess.run(command,check=True,cwd=ROOT)
        r=subprocess.run([str(exe)],cwd=ROOT,text=True,capture_output=True)
        (out/(tag+".log")).write_text(r.stdout+r.stderr)
        result["variants"][tag]={"returncode":r.returncode,"stdout":r.stdout,"stderr":r.stderr,
            "compile_command":command,"executable_sha256":hashlib.sha256(exe.read_bytes()).hexdigest()}
    (out/"report.json").write_text(json.dumps(result,indent=2)+"\n")
    if result["variants"]["candidate"]["returncode"]!=0:raise RuntimeError("Candidate feedback failed")
    failure=result["variants"]["rejected-draft"]
    if failure["returncode"]==0 or "image(calmFirst,false)==image(liveFirst,false)" not in failure["stderr"]:
        raise RuntimeError("Rejected draft did not reproduce the specific frame-zero cache mismatch")
    print("PASS candidate; rejected draft reproduces the frame-zero calm/live cache mismatch")
if __name__=="__main__":main()
