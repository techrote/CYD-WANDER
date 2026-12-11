#!/usr/bin/env python3
"""Fresh equivalent-work replay of the immutable003 and exact-setup checkpoints.

This replaces no lost raw bytes. It produces a new independently reproducible
experiment and records every timing sample, state/pixel hash and both link orders.
The selected final water geometry is intentionally not part of this exact-image
comparison. No host timings are converted to physical CYD FPS.
"""
import csv
import hashlib
import json
import os
from pathlib import Path
import platform
import statistics
import subprocess

ROOT=Path(__file__).resolve().parents[1]
REFERENCES={"old_":("1b17d3523ab399d8ddba6f8fa81ef9f12a02b7c0","7e49b4d9b77df81eb155873e706e280ec4959e14"),
            "new_":("ae2712371cec9da7b94a7db99d0b79461e40933e","82b58da58f398cbe8d3eaa8d20a19424c9d766ed")}

def git(*args):return subprocess.check_output(["git",*args],cwd=ROOT)
def digest(path):return hashlib.sha256(path.read_bytes()).hexdigest()

def main():
    out=ROOT/"build/render-setup-pair";out.mkdir(parents=True,exist_ok=True)
    harness=ROOT/"tools/render_setup_pair"
    receipt={"schema":1,"kind":"fresh-replay-of-frozen-equivalent-renderers","physical_device_tested":False,
        "host":platform.platform(),"compiler":subprocess.check_output(["c++","--version"],text=True).splitlines()[0],
        "harness":{p.relative_to(ROOT).as_posix():digest(p) for p in [*sorted(harness.glob("*")),Path(__file__)]},
        "source":{},"commands":[],"executables":{}}
    base=["-std=c++17","-O2","-DNDEBUG"];objects={}
    for variant,(commit,tree) in REFERENCES.items():
        if git("rev-parse",commit+"^{tree}").decode().strip()!=tree:raise RuntimeError("Pinned tree mismatch")
        src=out/variant;src.mkdir(exist_ok=True);inputs={}
        for name in git("ls-tree","-r","--name-only",commit).decode().splitlines():
            if not name.startswith(("include/","src/game/","src/render/","src/display/","src/ui/")):continue
            data=git("show",commit+":"+name);p=src/name;p.parent.mkdir(parents=True,exist_ok=True);p.write_bytes(data);inputs[name]=hashlib.sha256(data).hexdigest()
        receipt["source"][variant]={"commit":commit,"tree":tree,"inputs":inputs}
        flags=base+["-Dwander=paired_"+variant+"wander","-Dvisions=paired_"+variant+"visions","-DBENCH_PREFIX="+variant,"-I"+str(src/"include"),"-I"+str(harness)]
        objects[variant]=[]
        for name in [n for n in inputs if n.endswith(".cpp")]+["bridge.cpp"]:
            source=harness/name if name=="bridge.cpp" else src/name
            obj=out/(variant+name.replace("/","_")+".o")
            cmd=["c++",*flags,"-c",str(source),"-o",str(obj)];receipt["commands"].append(cmd)
            subprocess.run(cmd,check=True);objects[variant].append(str(obj))
    driver=out/"driver.o";cmd=["c++",*base,"-I"+str(harness),"-c",str(harness/"driver.cpp"),"-o",str(driver)]
    receipt["commands"].append(cmd);subprocess.run(cmd,check=True)
    core=min(os.sched_getaffinity(0));summary={}
    for order,variants in (("AB",["old_","new_"]),("BA",["new_","old_"])):
        exe=out/("paired-"+order);cmd=["c++",*base,str(driver),*[o for v in variants for o in objects[v]],"-o",str(exe)]
        receipt["commands"].append(cmd);subprocess.run(cmd,check=True);receipt["executables"][order]=digest(exe)
        with (out/(order+"-result.json")).open("w") as stdout,(out/(order+"-execution.log")).open("w") as stderr:
            subprocess.run([str(exe),str(out/order),str(core)],stdout=stdout,stderr=stderr,check=True)
        rows=list(csv.DictReader((out/(order+"-timings.csv")).open()));scopes={}
        for scope,accept in (("all16",lambda r:True),("unchanged10",lambda r:r<10),("routed6",lambda r:r>=10),("rainward2",lambda r:r>=14)):
            phases={}
            for phase in sorted({r["phase"] for r in rows}):
                selected=[r for r in rows if r["phase"]==phase and accept(int(r["region"]))]
                ratios=[]
                for fixture in sorted({r["fixture"] for r in selected}):
                    values=[r for r in selected if r["fixture"]==fixture]
                    a=statistics.median(int(r["thread_cpu_ns"]) for r in values if r["variant"]=="A")
                    b=statistics.median(int(r["thread_cpu_ns"]) for r in values if r["variant"]=="B")
                    ratios.append((b/a-1)*100)
                dist={}
                for tag in ("A","B"):
                    dist[tag]={}
                    for metric in ("wall_ns","thread_cpu_ns"):
                        values=sorted(int(r[metric]) for r in selected if r["variant"]==tag)
                        dist[tag][metric]={"p50":statistics.median(values),"p95":values[(len(values)-1)*95//100],"p99":values[(len(values)-1)*99//100],"max":values[-1]}
                phases[phase]={"median_fixture_change_percent":statistics.median(ratios),"min_fixture_change_percent":min(ratios),"max_fixture_change_percent":max(ratios),"distribution":dist}
            scopes[scope]=phases
        summary[order]=scopes
        print(order,json.dumps({phase:round(v["median_fixture_change_percent"],3) for phase,v in scopes["routed6"].items()}),flush=True)
    (out/"source-receipt.json").write_text(json.dumps(receipt,indent=2)+"\n")
    (out/"summary.json").write_text(json.dumps(summary,indent=2)+"\n")
    records={p.name:{"bytes":p.stat().st_size,"sha256":digest(p)} for p in out.iterdir() if p.suffix in (".json",".csv",".log")}
    (out/"inventory.json").write_text(json.dumps(records,indent=2)+"\n")
if __name__=="__main__":main()
