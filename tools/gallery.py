#!/usr/bin/env python3
"""Convert reproducible native PPM captures into a browsable PNG gallery.

Uses only the Python standard library. Run tools/build.py host first, then:
  python tools/gallery.py --input build/previews --output docs/screenshots
Images are exact native RGB565-derived software renders, not device captures.
"""
from __future__ import annotations
import argparse
import binascii
import csv
from html import escape
from pathlib import Path
import shutil
import struct
import zlib


def read_ppm(path: Path) -> tuple[int, int, bytes]:
    data = path.read_bytes()
    lines = data.split(b"\n", 3)
    if len(lines) != 4 or lines[0] != b"P6" or lines[2] != b"255":
        raise ValueError(f"Unsupported native capture: {path}")
    width, height = map(int, lines[1].split())
    pixels = lines[3]
    if len(pixels) != width * height * 3:
        raise ValueError(f"Incomplete native capture: {path}")
    return width, height, pixels


def write_png(path: Path, width: int, height: int, pixels: bytes) -> None:
    def chunk(kind: bytes, payload: bytes) -> bytes:
        return struct.pack(">I", len(payload)) + kind + payload + struct.pack(">I", binascii.crc32(kind + payload) & 0xffffffff)
    scanlines = b"".join(b"\0" + pixels[y*width*3:(y+1)*width*3] for y in range(height))
    path.write_bytes(b"\x89PNG\r\n\x1a\n" +
                     chunk(b"IHDR", struct.pack(">IIBBBBB", width, height, 8, 2, 0, 0, 0)) +
                     chunk(b"tEXt", b"Source\0CYD-WANDER actual shared C++ RGB565-derived software render; not physical LCD") +
                     chunk(b"IDAT", zlib.compress(scanlines, 9)) + chunk(b"IEND", b""))


def contact(source: Path, output: Path, names: list[str], columns: int) -> None:
    gap = 8
    width = columns * 320 + (columns + 1) * gap
    rows = (len(names) + columns - 1) // columns
    height = rows * 240 + (rows + 1) * gap
    image = bytearray(bytes((7, 15, 25)) * width * height)
    for index, name in enumerate(names):
        w, h, pixels = read_ppm(source / f"{name}.ppm")
        if (w, h) != (320, 240):
            raise ValueError("Contact sheets require original 320x240 frames")
        x = gap + (index % columns) * (320 + gap)
        y = gap + (index // columns) * (240 + gap)
        for row in range(h):
            start = ((y + row) * width + x) * 3
            image[start:start + w*3] = pixels[row*w*3:(row+1)*w*3]
    write_png(output, width, height, image)


def main() -> None:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--input", type=Path, default=Path("build/previews"))
    parser.add_argument("--output", type=Path, default=Path("docs/screenshots"))
    parser.add_argument("--ordinary-input", action="store_true", help="Captures were made by the complete ordinary-input witness")
    args = parser.parse_args()
    args.output.mkdir(parents=True, exist_ok=True)
    manifest = list(csv.DictReader((args.input / "manifest.csv").open(encoding="utf-8")))
    for item in manifest:
        source = args.input / item["file"]
        width, height, pixels = read_ppm(source)
        write_png(args.output / source.with_suffix(".png").name, width, height, pixels)
    groups={"worlds":[f"10-{name}-entry" for name in ("crystal", "basalt", "mycelial", "cloudfall", "obsidian", "spectral")],
            "journey":["00-title", "31-atlas-first-routes", "35-journal", "30-first-discovery", "34-settings-comfort", "40-homecoming"],
            "trails":[f"20-{name}-trail" for name in ("crystal", "basalt", "mycelial", "cloudfall", "obsidian", "spectral")]}
    if args.ordinary_input:
        groups={"expedition":[Path(item["file"]).stem for item in manifest if any(tag in item["file"] for tag in ("ending","arrival","alignment","balanced","restoration"))]}
    sheets=0
    for name,names in groups.items():
        if names and all((args.input/(item+".ppm")).is_file() for item in names):
            contact(args.input,args.output/(name+".png"),names,3);sheets+=1
    shutil.copyfile(args.input / "manifest.csv", args.output / "manifest.csv")
    cards = []
    for item in manifest:
        filename = Path(item["file"]).with_suffix(".png").name
        label = Path(filename).stem.partition("-")[2].replace("-", " ").title()
        provenance=item.get("provenance",", ".join(f"{key}: {value}" for key,value in item.items() if key!="file"))
        summary=""
        if "rain_intake" in item and int(item["region"])>=14:
            label=label.replace("Hidden", "Rainward")
            supply=("HOLD","MILL","GARDENS")[int(item["rain_intake"])]
            route=("BASIN","RETURN","TERRACES")[int(item["rain_bypass"])]
            repairs=int(item["rain_repairs"]).bit_count()
            summary=f'<br><small>{supply} → {route} · {repairs}/2 repairs</small>'
        cards.append(f'<figure><a href="{escape(filename)}"><img src="{escape(filename)}" width="320" height="240" alt="{escape(label)}"></a><figcaption><strong>{escape(label)}</strong>{summary}<details><summary>Frame identity</summary><small>{escape(provenance)}</small></details></figcaption></figure>')
    html = '''<!doctype html><html lang="en"><meta charset="utf-8"><meta name="viewport" content="width=device-width,initial-scale=1"><title>CYD-WANDER native gallery</title><style>body{max-width:1100px;margin:40px auto;padding:0 20px;background:#070f19;color:#e1eee9;font:16px/1.6 system-ui,sans-serif}h1{font-size:36px;letter-spacing:.12em;margin-bottom:0}a{color:#7de6c6}p{max-width:800px;color:#a8bdc5}.gallery{display:flex;flex-wrap:wrap;gap:24px}figure{margin:0;width:320px}img{display:block;max-width:100%;height:auto;border:1px solid #284150;image-rendering:pixelated}figcaption{padding:8px 0}small{font-size:11px;color:#8da8b5}footer{margin:32px 0}</style><h1>WANDER</h1><p>Twenty-four views from the actual portable game. The six terrain regions, campaign overlays, menus and story screens use the same C++ renderer as the CYD firmware and browser evaluator.</p><p>These are native 320 × 240 software captures. They do not claim physical LCD appearance or device performance. Test location fixtures are loaded through the production save format after normal campaign interactions. <a href="manifest.csv">Frame identities and provenance</a>.</p><div class="gallery">'''
    if args.ordinary_input:
        html=html.replace("Twenty-four views",str(len(manifest))+" views").replace("The six terrain regions","The original and continuation terrain regions").replace("Test location fixtures are loaded through the production save format after normal campaign interactions.","Every location and discovery is reached through ordinary held movement, menu and contextual inputs, including a save/reload. No progression flags or player positions are assigned by the witness.")
    if manifest and "rain_intake" in manifest[0]:
        html=html.replace("The original and continuation terrain regions","Rainward and the retained journey regions")
    html += "\n".join(cards) + '</div><footer>Regenerate with the native witness and <code>python tools/gallery.py --input build/game-preview --output build/game-gallery --ordinary-input</code>.</footer></html>'
    (args.output / "index.html").write_text(html, encoding="utf-8")
    print(f"Wrote {len(manifest)} native PNG captures and {sheets} contact sheets to {args.output}")

if __name__ == "__main__":
    main()
