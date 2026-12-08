#!/usr/bin/env python3
"""Capture the ordinary-input three-journey witness and exact source receipts.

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
        'tests/hidden_game_test.cpp', 'tests/continuation_test.cpp',
        'tools/capture_hidden_game.py', 'tools/gallery.py',
        'tools/build.py', 'tools/build_identity.py'))
    return {p.relative_to(ROOT).as_posix(): digest(p) for p in sorted(paths)}


def git(*args: str) -> str:
    return subprocess.check_output(['git', '-C', str(ROOT), *args], text=True).strip()


def main() -> None:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--output', type=Path, default=ROOT / 'build' / 'hidden-game-gallery')
    parser.add_argument('--cxx', help='C++17 compiler, default CXX or c++')
    args = parser.parse_args()
    output = args.output.resolve()
    output.mkdir(parents=True, exist_ok=True)
    sources = core_sources()
    initial = identity(sources)
    receipt = {'schema': 1, 'kind': 'ordinary-input-three-journey-gameplay',
               'commit': git('rev-parse', 'HEAD'), 'tree': git('rev-parse', 'HEAD^{tree}'),
               'dirty': bool(git('status', '--porcelain')), 'inputs': initial}
    cxx = compiler(args.cxx or os.environ.get('CXX'), 'c++')
    receipt['compiler'] = subprocess.check_output(cxx + ['--version'], text=True).splitlines()[0]
    build = ROOT / 'build'
    build.mkdir(exist_ok=True)
    with tempfile.TemporaryDirectory(prefix='hidden-input-capture-', dir=build) as temporary:
        native = Path(temporary)
        executable = native / 'hidden_game_test'
        command = cxx + ['-std=c++17', '-O2', '-Wall', '-Wextra', '-Wpedantic',
                         '-I' + str(ROOT / 'include'), str(ROOT / 'tests' / 'hidden_game_test.cpp'),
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
        contact(native, output / 'hidden-reaches.png', [
            '078-hidden-expedition-begins', '097-hidden-reach-entry',
            '130-hidden-reach-entry', '160-hidden-reach-entry'], 2)
        contact(native, output / 'hidden-mechanisms.png', [
            '083-hidden-mechanism', '099-hidden-mechanism',
            '137-hidden-mechanism', '164-hidden-mechanism'], 2)
        contact(native, output / 'hidden-route-witnesses.png', [
            '079-hidden-local-map', '115-opened-delta-shortcut',
            '135-cross-yard-link', '184-single-contact-left-fork'], 2)
    if identity(sources) != initial:
        raise RuntimeError('Game source changed during capture; repeat from a stable snapshot')
    rows = list(csv.DictReader((output / 'manifest.csv').open()))
    receipt['frame_count'] = len(rows)
    receipt['hidden_frame_count'] = sum(int(row['region']) >= 10 for row in rows)
    receipt['graph_input_steps'] = sum(1 for _ in (output / 'graph-driver-key-input.csv').open()) - 1
    receipt['input_fingerprint'] = hashlib.sha256(json.dumps(initial, sort_keys=True).encode()).hexdigest()
    outputs = [p for p in output.iterdir() if p.suffix in ('.png', '.csv', '.html', '.log')]
    receipt['outputs'] = {p.name: {'bytes': p.stat().st_size, 'sha256': digest(p)} for p in sorted(outputs)}
    (output / 'source-receipt.json').write_text(json.dumps(receipt, indent=2) + '\n')
    print((output / 'input.log').read_text().splitlines()[-1])
    print(f'Actual gameplay gallery and source receipt: {output}')


if __name__ == '__main__':
    main()
