#!/usr/bin/env python3
"""Capture the ordinary-input four-journey witness and exact source receipts.

The C++ witness drives the real Game through held keys, taps and normal menus.
This tool never assigns a player position, discovery or mechanism state.
"""
from __future__ import annotations

import argparse
import csv
import hashlib
import json
import os
from pathlib import Path
import shutil
import subprocess
import sys
import tempfile

from build import ROOT, compiler, core_sources
from gallery import contact


def digest(path: Path) -> str:
    return hashlib.sha256(path.read_bytes()).hexdigest()


def identity(sources: list[str]) -> dict[str, str]:
    paths = {Path(name) for name in sources}
    paths.update((ROOT / 'include').rglob('*.h'))
    paths.update((ROOT / 'src' / 'render').rglob('*.h'))
    paths.update(ROOT / name for name in (
        'tests/living_game_test.cpp', 'tests/hidden_game_test.cpp', 'tests/continuation_test.cpp',
        'tools/capture_living_game.py', 'tools/gallery.py',
        'tools/build.py', 'tools/build_identity.py'))
    return {p.relative_to(ROOT).as_posix(): digest(p) for p in sorted(paths)}


def git(*args: str) -> str:
    return subprocess.check_output(['git', '-C', str(ROOT), *args], text=True).strip()


def main() -> None:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--output', type=Path, default=ROOT / 'build' / 'living-game-gallery')
    parser.add_argument('--cxx', help='C++17 compiler, default CXX or c++')
    args = parser.parse_args()
    output = args.output.resolve()
    output.mkdir(parents=True, exist_ok=True)
    sources = core_sources()
    initial = identity(sources)
    receipt = {'schema': 1, 'kind': 'ordinary-input-four-journey-gameplay',
               'commit': git('rev-parse', 'HEAD'), 'tree': git('rev-parse', 'HEAD^{tree}'),
               'dirty': bool(git('status', '--porcelain')), 'inputs': initial}
    cxx = compiler(args.cxx or os.environ.get('CXX'), 'c++')
    receipt['compiler'] = subprocess.check_output(cxx + ['--version'], text=True).splitlines()[0]
    build = ROOT / 'build'
    build.mkdir(exist_ok=True)
    with tempfile.TemporaryDirectory(prefix='living-input-capture-', dir=build) as temporary:
        native = Path(temporary)
        executable = native / 'living_game_test'
        command = cxx + ['-std=c++17', '-O2', '-Wall', '-Wextra', '-Wpedantic',
                         '-I' + str(ROOT / 'include'), str(ROOT / 'tests' / 'living_game_test.cpp'),
                         *sources, '-o', str(executable)]
        receipt['compile_command'] = command
        with (output / 'compile.log').open('w') as log:
            subprocess.run(command, cwd=ROOT, stdout=log, stderr=subprocess.STDOUT, check=True)
        receipt['executable_sha256'] = digest(executable)
        with (output / 'input.log').open('w') as log:
            subprocess.run([str(executable), str(native)], cwd=ROOT,
                           stdout=log, stderr=subprocess.STDOUT, check=True)
        subprocess.run([sys.executable, str(ROOT / 'tools' / 'gallery.py'), '--input', str(native),
                        '--output', str(output), '--ordinary-input'], cwd=ROOT, check=True)
        shutil.copyfile(native / 'graph-driver-key-input.csv', output / 'graph-driver-key-input.csv')
        shutil.copyfile(native / 'living-states.csv', output / 'living-states.csv')
        rows = list(csv.DictReader((native / 'manifest.csv').open()))
        selected=[]
        for label in ('raincatcher-first-arrival','rainward-reach-entry','mill-crossing-restored','garden-crossing-restored','rainward-return-road','rainward-ending'):
            candidates=[r['file'][:-4] for r in rows if label in r['file'] and (label!='rainward-reach-entry' or r['region']=='15')]
            selected.append(candidates[0])
        contact(native, output / 'rainward-commons.png', selected, 2)
    if identity(sources) != initial:
        raise RuntimeError('Game source changed during capture; repeat from a stable snapshot')
    rows = list(csv.DictReader((output / 'manifest.csv').open()))
    receipt['frame_count'] = len(rows)
    receipt['rainward_frame_count'] = sum(int(row['region']) >= 14 for row in rows)
    receipt['graph_input_steps'] = sum(1 for _ in (output / 'graph-driver-key-input.csv').open()) - 1
    receipt['input_fingerprint'] = hashlib.sha256(json.dumps(initial, sort_keys=True).encode()).hexdigest()
    outputs = [p for p in output.iterdir() if p.suffix in ('.png', '.csv', '.html', '.log')]
    receipt['outputs'] = {p.name: {'bytes': p.stat().st_size, 'sha256': digest(p)} for p in sorted(outputs)}
    (output / 'source-receipt.json').write_text(json.dumps(receipt, indent=2) + '\n')
    print((output / 'input.log').read_text().splitlines()[-1])
    print(f'Actual gameplay gallery and source receipt: {output}')


if __name__ == '__main__':
    main()
