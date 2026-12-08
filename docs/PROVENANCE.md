# Source and build provenance

## Reference selected for this game

The owner requested CYD-WANDERER as the implementation example. Its latest
reference at intake was commit
[`c6e517f8e944f3591f6745862ce76149a28e50f5`](https://github.com/techrote/CYD-WANDERER/commit/c6e517f8e944f3591f6745862ce76149a28e50f5).
Its README identifies **Wanderer 004** as the current direction and explicitly
archives the root `src/walk.hpp` shore experiment. Wanderer 004 applies to
CYD-VISI0NS commit
[`8a5cab55e814993361ba0aa3724746eacaa110a4`](https://github.com/techrote/CYD-VISI0NS/commit/8a5cab55e814993361ba0aa3724746eacaa110a4).

CYD-WANDER therefore adapts the original landscape renderer and strip display
infrastructure from that named VISI0NS snapshot, along with Wanderer's movement
and transition principles. It adds a persistent exploration campaign, world
content and game UI. The archived shore prototype is not substituted for the
selected renderer. Both reference checkouts are read-only during development.

The reference repositories and this game belong to the same owner, who requested
this adaptation. Their original source has no declared blanket public license.
This work preserves that status rather than labeling it MIT. The separate MIT
Diviner hardware notice and exact library notices are retained in
[THIRD_PARTY_NOTICES.md](../THIRD_PARTY_NOTICES.md).

## Reproducible build inputs

| Input | Version or identity |
| --- | --- |
| PlatformIO Core | `6.1.18` |
| Espressif32 platform | `7.1.3` |
| Arduino ESP32 framework | `4.20017.260907+sha.dcc1105b` |
| Xtensa ESP32 GCC | `8.4.0+2021r2-patch5` |
| esptool PlatformIO package | `2.41100.260830` |
| esptool command-line flasher | `4.11.0` |
| SCons PlatformIO package | `4.40801.0` |
| LovyanGFX | `1.2.32` |
| XPT2046_Touchscreen | `d57f64c8b5f2bc5b8d10d121550806eeff7b06d9` |
| Emscripten | `3.1.74` |
| Playwright (browser checks only) | `1.62.0` |
| Native C++ language | C++17; compiler and host recorded in validation output |

`platformio.ini` is the executable firmware dependency contract. No PSRAM,
wireless coprocessor or S3 instructions are required. Firmware source is shared
with the native and browser game, except for display/input/persistence adapters.
Browser frame rate is not an ESP32 performance measurement.

## Delivery identity

`tools/package_firmware.py` packages bootloader, partition table, boot-app image,
application image, ELF, source archive and explicit-port flash scripts. The
manifest records the full commit/tree identity, each file's bytes and SHA-256,
the flash offsets and whether the source was dirty. A normal package requires
clean committed sources; the explicitly named development override cannot
claim to reproduce uncommitted changes from its committed source archive.
Each build also writes a receipt over its exact source inputs and output bytes.
Packaging rejects source changes or altered/stale binaries until rebuilt.
Browser delivery embeds WebAssembly into `wander.js` and includes
`000PLAY.bat`; the complete extracted game opens directly from `index.html`.

The native campaign checks, sanitizer execution, browser build and ESP32 build
are separate CI jobs. Physical touch calibration, LCD appearance and sustained
board frame times require actual device evaluation and are not inferred from a
successful compiler run.
