#!/usr/bin/env python3
"""Compile the unchanged v1 decoder and exercise deliberate recovery exports.

Run tools/build.py host first. This gate requires the pinned baseline Git object,
available in a full checkout. It never changes the working tree or downloads
code. It proves old-binary compatibility instead of trusting the new v1 reader.
"""
from __future__ import annotations
import argparse
import json
import os
from pathlib import Path
import shlex
import subprocess

ROOT=Path(__file__).resolve().parents[1]
BASE="e376edd06ef5416a61dbdeb195a496d0c8812784"
TREE="64c07900c501678b578cdc1d8e7889460d765ac7"
READER=r'''
#include "wander/storage.h"
#include <array>
#include <fstream>
#include <iostream>
#include <string>
int main(int argc,char** argv) {
  if(argc!=4)return 2;
  std::ifstream f(argv[1]);std::string hex;if(!(f>>hex)||hex.size()%2||hex.size()>1024)return 3;
  std::array<uint8_t,512> bytes{};
  for(size_t i=0;i<hex.size()/2;++i){unsigned value=0;const auto piece=hex.substr(i*2,2);try{value=std::stoul(piece,nullptr,16);}catch(...){return 4;}bytes[i]=uint8_t(value);}
  const bool record=std::string(argv[2])=="journal",expect=std::string(argv[3])=="accept";
  wander::Campaign c;bool valid=false;
  if(record){std::array<uint8_t,wander::kSaveSize> payload{};uint32_t seq=0;valid=wander::storage::decodeRecord(bytes.data(),hex.size()/2,payload.data(),seq)&&c.deserialize(payload.data(),payload.size());}
  else valid=c.deserialize(bytes.data(),hex.size()/2);
  if(valid!=expect){std::cerr<<"Unexpected original decoder result for "<<argv[1]<<'\n';return 5;}
  if(valid){std::array<uint8_t,wander::kSaveSize> output{};c.serialize(output.data(),output.size());constexpr char digits[]="0123456789abcdef";for(uint8_t b:output)std::cout<<digits[b>>4]<<digits[b&15];std::cout<<'\n';}
  else std::cout<<"REJECTED\n";
}
'''

def main() -> int:
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--cxx",default=os.environ.get("CXX","c++"))
    args=parser.parse_args()
    tree=subprocess.check_output(["git","rev-parse",BASE+"^{tree}"],cwd=ROOT,text=True).strip()
    if tree!=TREE:raise RuntimeError("Legacy source tree identity mismatch")
    output=ROOT/"build"/"legacy-decoder"
    for relative in ("include/wander/campaign.h","include/wander/storage.h","src/game/campaign.cpp","src/game/storage.cpp"):
        target=output/relative;target.parent.mkdir(parents=True,exist_ok=True)
        target.write_bytes(subprocess.check_output(["git","show",BASE+":"+relative],cwd=ROOT))
    reader=output/"reader.cpp";reader.write_text(READER)
    executable=output/("reader.exe" if os.name=="nt" else "reader")
    command=shlex.split(args.cxx)+["-std=c++17","-O1","-I"+str(output/"include"),str(reader),str(output/"src/game/campaign.cpp"),str(output/"src/game/storage.cpp"),"-o",str(executable)]
    subprocess.run(command,check=True)
    fixtures=ROOT/"tests/fixtures/legacy"
    cases=[]
    for name in ("new-journey","partial-side-lane","completed-postgame","required-only"):
        for kind,suffix in (("payload","payload"),("journal","wander")):
            cases.append((fixtures/(name+"."+suffix+".hex"),kind,True))
    for name,kind,accept in (("original-recovery-payload","payload",True),("original-recovery-journal","journal",True),("current-payload","payload",False),("current-journal","journal",False)):
        cases.append((ROOT/"build"/("migration-"+name+".hex"),kind,accept))
    checks=[]
    for path,kind,accept in cases:
        if not path.is_file():raise RuntimeError(f"Missing {path}; run the native migration test first")
        result=subprocess.check_output([str(executable),str(path),kind,"accept" if accept else "reject"],text=True).strip()
        if accept:
            data=bytes.fromhex(path.read_text().strip())
            expected=data[12:92] if kind=="journal" else data
            if bytes.fromhex(result)!=expected:raise RuntimeError("Old decoder changed recovery fields")
        checks.append({"file":path.name,"old_binary":"accepted" if accept else "rejected","byte_exact":accept})
    report={"legacy_commit":BASE,"legacy_tree":TREE,"checks":checks,"checks_passed":len(checks),"new_records_readable_by_old_binary":False,"original_recovery_export_readable_by_old_binary":True}
    (output/"report.json").write_text(json.dumps(report,indent=2)+"\n")
    print(json.dumps(report,indent=2))
    return 0
if __name__=="__main__":raise SystemExit(main())
