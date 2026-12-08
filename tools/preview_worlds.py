#!/usr/bin/env python3
"""Build actual shared-terrain authoring previews, without changing game saves.

All camera locations are explicit visual fixtures, not a gameplay witness.
The route maps inspect the same height/material arrays used by the firmware.
"""
from pathlib import Path
import argparse
import csv
import hashlib
import json
from html import escape
import os
import shlex
import subprocess
from gallery import read_ppm, write_png, contact

ROOT=Path(__file__).resolve().parents[1]

def source_identity(sources):
    paths={ROOT/name for name in sources}
    paths.update((ROOT/'include').rglob('*.h'))
    paths.update((ROOT/'src'/'render').rglob('*.h'))
    paths.update([ROOT/'tools'/'preview_worlds.py',ROOT/'tools'/'gallery.py'])
    return {p.relative_to(ROOT).as_posix():hashlib.sha256(p.read_bytes()).hexdigest() for p in sorted(paths)}

def record_receipt(output,sources,initial):
    current=source_identity(sources)
    if current!=initial:raise RuntimeError('Authoring source changed during capture; rerun a stable snapshot')
    def git(*args):return subprocess.check_output(['git','-C',str(ROOT),*args],text=True).strip()
    generated=[p for p in output.iterdir() if p.suffix in ('.png','.csv','.tsv','.html')]
    record={'schema':1,'kind':'explicit-terrain-fixtures','commit':git('rev-parse','HEAD'),
            'tree':git('rev-parse','HEAD^{tree}'),'dirty':bool(git('status','--porcelain')),
            'input_fingerprint':hashlib.sha256(json.dumps(current,sort_keys=True).encode()).hexdigest(),
            'inputs':current,'outputs':{p.name:{'bytes':p.stat().st_size,'sha256':hashlib.sha256(p.read_bytes()).hexdigest()} for p in sorted(generated)}}
    (output/'source-receipt.json').write_text(json.dumps(record,indent=2)+'\n')

def main():
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--hidden-only', action='store_true', help='Inspect only the four new graph reaches')
    parser.add_argument('--output',type=Path,default=ROOT/'build'/'world-preview')
    args=parser.parse_args();output=args.output.resolve();output.mkdir(parents=True,exist_ok=True)
    executable=output/'world_preview'
    sources=['tools/world_preview.cpp','src/render/world.cpp','src/render/palette.cpp','src/render/sine.cpp','src/game/content.cpp','src/game/routes.cpp','src/game/hidden_content.cpp','src/game/hidden.cpp']
    initial=source_identity(sources)
    subprocess.run(shlex.split(os.environ.get('CXX','c++'))+['-std=c++17','-O2','-Wall','-Wextra','-Wpedantic','-I'+str(ROOT/'include')]+[str(ROOT/s) for s in sources]+['-o',str(executable)],check=True)
    subprocess.run([str(executable),str(output)]+(['hidden'] if args.hidden_only else []),check=True)
    for path in output.glob('*.ppm'):
        width,height,pixels=read_ppm(path);write_png(path.with_suffix('.png'),width,height,pixels)
    hidden_names=['meridian','delta','works','crossing']
    contact(output,output/'hidden-ways.png',[f'{name}-upper-waiting' for name in hidden_names],2)
    contact(output,output/'hidden-gates.png',[f'{name}-fork-{state}' for name in hidden_names for state in ['waiting','restored']],2)
    hidden_rows=list(csv.DictReader((output/'hidden-manifest.csv').open()))
    hidden_html='<!doctype html><html lang="en"><meta charset="utf-8"><meta name="viewport" content="width=device-width,initial-scale=1"><title>The Hidden Ways: authored routes</title><style>body{background:#08111e;color:#e7eee8;font:15px/1.5 system-ui;max-width:1200px;margin:24px auto;padding:0 16px}main{display:flex;flex-wrap:wrap;gap:12px}figure{margin:0 0 16px}img{image-rendering:pixelated;border:1px solid #4c676d}small{color:#a8c1bd}a{color:#b4ddc9}</style><h1>The Hidden Ways: authored routes</h1><p>Actual shared C++ terrain output at 320 by 240. These are explicit visual fixtures, not gameplay witnesses. Routes and gate masks come from the same immutable graphs and state functions as the game. Solid pale lines are open; dashed orange lines are closed. Pale squares are nodes; gold sites are required interactions and mint sites are optional. The game adds its real HUD; this authoring view inspects terrain composition separately.</p>'
    for name in hidden_names:
        hidden_html+=f'<h2>{name.title()}</h2><a href="{name}-graph.tsv">Read graph, mechanism and story declarations</a><p><img src="{name}-map-waiting.png" width="256" height="256" alt="Before route map"> <img src="{name}-map-open.png" width="256" height="256" alt="Open route map"></p><main>'
        for r in hidden_rows:
            if not r['file'].startswith(name+'-'):continue
            filename=Path(r['file']).with_suffix('.png').name
            hidden_html+=f'<figure><img src="{escape(filename)}" width="320" height="240"><figcaption>{escape(filename)}<br><small>edge {r["edge"]}, pose {r["x_q8"]}/{r["y_q8"]}, RGB565 {r["rgb565_fnv1a64"]}</small></figcaption></figure>'
        hidden_html+='</main>'
    (output/'hidden-index.html').write_text(hidden_html+'</html>')
    if args.hidden_only:
        for path in output.glob('*.ppm'):path.unlink()
        record_receipt(output,sources,initial)
        print(f'Hidden Ways authoring gallery: {output / "hidden-index.html"}')
        return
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
    for path in output.glob('*.ppm'):path.unlink()
    record_receipt(output,sources,initial)
    print(f'Authoring gallery: {output / "index.html"}')

if __name__=='__main__':main()
