#!/usr/bin/env python3
"""Extract and independently inspect a clean CYD-WANDER delivery ZIP.

This never opens a serial port. Browser launch is a separate real-browser step.
"""
from __future__ import annotations
import argparse
import hashlib
import json
from pathlib import Path,PurePosixPath
import shutil
import zipfile
from package_verify import verify
from review_assets import verify_review_assets

def inspect(archive:Path,output:Path)->dict:
    if output.exists():
        if any(output.iterdir()):raise ValueError('Extraction destination must be empty')
    else:output.mkdir(parents=True)
    with zipfile.ZipFile(archive) as z:
        infos=z.infolist();names=[i.filename for i in infos]
        if len(names)!=len(set(names)):raise ValueError('Duplicate archive entries')
        if len(names)>1000 or sum(i.file_size for i in infos)>100_000_000:raise ValueError('Unexpected archive size')
        for item in infos:
            name=PurePosixPath(item.filename)
            if name.is_absolute() or '..' in name.parts or '\\' in item.filename or ':' in item.filename or ((item.external_attr>>16)&0o170000)==0o120000:
                raise ValueError('Unsafe archive entry')
        roots={PurePosixPath(name).parts[0] for name in names}
        if len(roots)!=1:raise ValueError('Package must have one root folder')
        z.extractall(output)
    root=output/roots.pop();count=verify(root)
    manifest=json.loads((root/'manifest.json').read_text())
    actual={p.relative_to(root).as_posix() for p in root.rglob('*') if p.is_file()}
    if actual!=set(manifest['files'])|{'manifest.json'}:raise ValueError('Unlisted or missing package inventory')
    if manifest.get('source_dirty') is not False:raise ValueError('Candidate is not a clean-source package')
    receipt=json.loads((root/'build-receipt.json').read_text())
    fingerprint=hashlib.sha256(json.dumps(receipt['inputs'],sort_keys=True).encode()).hexdigest()
    if fingerprint!=receipt['input_fingerprint'] or fingerprint!=manifest['build_input_fingerprint']:raise ValueError('Receipt fingerprint differs from manifest')
    for name,record in receipt['outputs'].items():
        relative=PurePosixPath(name)
        if receipt.get('kind')=='browser':
            if relative.parts[:2]!=('build','web') or '..' in relative.parts or len(relative.parts)<3:
                raise ValueError('Unexpected browser build output path: '+name)
            path=root.joinpath(*relative.parts[2:])
        else:
            path=root/relative.name
        if not path.is_file() or len(path.read_bytes())!=record['bytes'] or hashlib.sha256(path.read_bytes()).hexdigest()!=record['sha256']:
            raise ValueError('Compiled output differs from build receipt: '+name)
    browser=(root/'000PLAY.bat').is_file()
    if browser:
        if not (root/'index.html').is_file() or not (root/'wander.js').is_file() or (root/'wander.wasm').exists():raise ValueError('Offline embedded WASM inventory incomplete')
    else:
        expected=[{'offset':'0x1000','file':'bootloader.bin'},{'offset':'0x8000','file':'partitions.bin'},{'offset':'0xe000','file':'boot_app0.bin'},{'offset':'0x10000','file':'firmware.bin'}]
        if manifest.get('segments')!=expected:raise ValueError('Firmware flash segments differ from classic CYD contract')
        if not all((root/name).is_file() for name in ('firmware.elf','source.tar.gz','flash.bat','flash.sh')):raise ValueError('Firmware recovery/debug/source inventory incomplete')
    review=verify_review_assets(root)
    report={'archive':str(archive.resolve()),'archive_sha256':hashlib.sha256(archive.read_bytes()).hexdigest(),'archive_bytes':archive.stat().st_size,'source_commit':manifest['source_commit'],'source_tree':manifest['source_tree'],'source_dirty':False,'package_type':'browser' if browser else 'firmware','package_root':str(root.resolve()),'verified_file_count':count,'exact_inventory':True,'build_receipt_outputs_match':True,'offline_review':review,'physical_board_tested':False,'inventory':sorted(actual)}
    (output/'inspection.json').write_text(json.dumps(report,indent=2)+'\n')
    return report

def main():
    parser=argparse.ArgumentParser(description=__doc__);parser.add_argument('archive',type=Path);parser.add_argument('--output',type=Path,required=True);args=parser.parse_args()
    print(json.dumps(inspect(args.archive,args.output),indent=2))
if __name__=='__main__':main()
