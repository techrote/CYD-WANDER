#!/usr/bin/env python3
"""Build actual shared-terrain authoring previews, without changing game saves.

All camera locations are explicit visual fixtures, not a gameplay witness.
The route maps inspect the same height/material arrays used by the firmware.
"""
from pathlib import Path
import argparse
import csv
from html import escape
import os
import shlex
import subprocess
from gallery import read_ppm, write_png, contact

ROOT=Path(__file__).resolve().parents[1]

def main():
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--output',type=Path,default=ROOT/'build'/'world-preview')
    args=parser.parse_args();output=args.output.resolve();output.mkdir(parents=True,exist_ok=True)
    executable=output/'world_preview'
    sources=['tools/world_preview.cpp','src/render/world.cpp','src/render/palette.cpp','src/render/sine.cpp','src/game/content.cpp']
    subprocess.run(shlex.split(os.environ.get('CXX','c++'))+['-std=c++17','-O2','-Wall','-Wextra','-Wpedantic','-I'+str(ROOT/'include')]+[str(ROOT/s) for s in sources]+['-o',str(executable)],check=True)
    subprocess.run([str(executable),str(output)],check=True)
    for path in output.glob('*.ppm'):
        width,height,pixels=read_ppm(path);write_png(path.with_suffix('.png'),width,height,pixels)
    names=['aether','foundry','verdant','observatory']
    contact(output,output/'continuation.png',[f'{name}-44-waiting' for name in names],2)
    contact(output,output/'restoration.png',[f'{name}-68-{state}' for name in names for state in ['waiting','restored']],2)
    contact(output,output/'intermediate-states.png',[f'foundry-state-{state}' for state in [0,2,6]]+[f'verdant-state-{state}' for state in [0,1,3]],3)
    rows=list(csv.DictReader((output/'manifest.csv').open()))
    cards=[]
    for r in rows:
        filename=Path(r['file']).with_suffix('.png').name
        if int(r['region'])>=6:
            cards.append(f'<figure><img src="{escape(filename)}" width="320" height="240"><figcaption>{escape(filename)}<br><small>RGB565 {r["rgb565_fnv1a64"]}</small></figcaption></figure>')
    html='''<!doctype html><html lang="en"><meta charset="utf-8"><meta name="viewport" content="width=device-width,initial-scale=1"><title>Far Lantern authoring atlas</title><style>body{max-width:1100px;margin:30px auto;padding:0 20px;background:#070f19;color:#e1eee9;font:16px/1.6 system-ui}main{display:flex;flex-wrap:wrap;gap:20px}figure{margin:0}img{image-rendering:pixelated;border:1px solid #41605d}small{color:#a0b8b0}</style><h1>Far Lantern authoring atlas</h1><p>Actual shared C++ terrain, 320 by 240 RGB565-derived frames. Explicit camera fixtures evaluate framing and restoration visibility; these are not claims of a playthrough, physical LCD appearance or CYD frame rate.</p><p>Regenerate with <code>python tools/preview_worlds.py</code>. Terrain source: <code>src/render/world.cpp</code>. Story and route anchors: <code>src/game/content.cpp</code>. Yellow route-map points are mechanisms, mint is optional keepsake, white is the beacon. The shaded corridor is the bounded travel lane.</p>'''
    for name in names:html+=f'<figure><img src="{name}-route.png" width="256" height="256"><figcaption>{name.title()} route inspection</figcaption></figure>'
    html+='<main>'+''.join(cards)+'</main></html>'
    (output/'index.html').write_text(html)
    print(f'Authoring gallery: {output / "index.html"}')

if __name__=='__main__':main()
