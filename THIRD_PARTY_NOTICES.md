# Source and third-party notices

CYD-WANDER is an owner-directed game adaptation of
[CYD-WANDERER](https://github.com/techrote/CYD-WANDERER) and its selected
[CYD-VISI0NS](https://github.com/techrote/CYD-VISI0NS) renderer. Original project
source is not assigned a new public license by this work. The owner retains
that decision. Dependency licenses remain attached to their components.

| Component | Source and terms | Use |
| --- | --- | --- |
| CYD-WANDERER | [`c6e517f8e944f3591f6745862ce76149a28e50f5`](https://github.com/techrote/CYD-WANDERER/tree/c6e517f8e944f3591f6745862ce76149a28e50f5), original source license not specified | Wanderer 004 movement, reverse, release fencing and no-reset travel reference |
| CYD-VISI0NS | [`8a5cab55e814993361ba0aa3724746eacaa110a4`](https://github.com/techrote/CYD-VISI0NS/tree/8a5cab55e814993361ba0aa3724746eacaa110a4), original source license not specified | Adapted original landscape projection, RGB565 palette/math, bounded DMA display pipeline and compact overlay glyphs |
| Diviner hardware reference | MIT, copyright 2026 numbpill3d; [notice](third_party/notices/Diviner-MIT.txt) | CYD LCD and touchscreen pin/orientation facts, inherited through VISI0NS; no font asset imported |
| LovyanGFX 1.2.32 | [Supplied BSD-style and component notices](third_party/notices/LovyanGFX-1.2.32.txt) | LCD driver, fetched through the pinned PlatformIO dependency |
| XPT2046_Touchscreen v1.4 | MIT, copyright 2015 Paul Stoffregen; [source header notice](third_party/notices/XPT2046-v1.4.txt) | Resistive touch acquisition, pinned to `d57f64c8b5f2bc5b8d10d121550806eeff7b06d9` |
| Arduino ESP32 core | [LGPL-2.1](third_party/notices/LGPL-2.1.txt), as declared by the package | ESP32 Arduino framework, sources supplied by the pinned framework package |
| ESP-IDF components | Component-specific licenses, predominantly [Apache-2.0](third_party/notices/Apache-2.0.txt) | Platform runtime inside the Arduino framework; individual upstream headers retain their terms |
| Emscripten 3.1.74 | [Retained MIT / University of Illinois notices](third_party/notices/Emscripten-3.1.74.txt) | Browser compiler/runtime; not a firmware dependency |

The game content, campaign text, UI layout and test/tools additions were authored
for this project. No external sound, font, photograph or model asset is required.
The retained Diviner notice also lists components of Diviner itself; that list
does not mean those components are bundled in CYD-WANDER.

See [source provenance](docs/PROVENANCE.md) for dependency pins and adaptation
boundaries. The complete source and build recipe accompany firmware packages.
