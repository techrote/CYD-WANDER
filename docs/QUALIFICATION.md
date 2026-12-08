# CYD-WANDER original qualification record

This historical record is retained. The clean-source correction subsequently passed at `e376edd06ef5416a61dbdeb195a496d0c8812784`, run [47967650934](https://github.com/techrote/CYD-WANDER/actions/runs/47967650934). See [Renaissance qualification](renaissance/QUALIFICATION.md) for the current expansion; its artifacts are separate.

Validation date: **8 December 2026**. These are actual local and GitHub-hosted
source/build executions. Physical CYD evaluation is a separate step; none is claimed here.
The [CI workflow](../.github/workflows/ci.yml) repeats host, browser and firmware
qualification and retains downloadable artifacts for each committed revision.

## Executed checks

| Layer | Result | What was exercised |
| --- | --- | --- |
| Campaign | PASS, 14,577 checks | Both route branch orders, all six regions, survey/relic/beacon prerequisites, ending and postgame, exact save round trips and invalid-save rejection |
| Integrated game | PASS, 37,577 checks | A complete six-world journey driven through the actual controller, all 18 surveys, six keepsakes and six beacons, homecoming, all menus, save/resume, input release fences, route boundaries, visible world cues and reduced-motion stability |
| Narrative | PASS, 101 layouts | Actual campaign dialogue, event and journal text, all 32 journal pages, objective wrapping without clipping |
| Storage journal | PASS, 6,529 checks | Every one of 768 single-bit record corruptions, every torn-write boundary, invalid inner semantics despite repaired CRC, unchanged outputs after failure, sequence wrap/ties and previous-slot recovery |
| UI raster | PASS, 7,200 row comparisons | Full rows versus variable partial spans across every screen, guard words, clipping, hit targets, settings and handedness |
| Native previews | PASS, 24 screens | Actual `Game::renderSpan` output with camera/region identity and frame hashes, including six landscapes and game menus |
| AddressSanitizer + UBSan | PASS, all five C++ suites above | Same final source under memory-access and undefined-behavior instrumentation |
| Build/package tools | PASS, 16 tests | Corrupt/missing package files, wrong/truncated partitions, altered source/binaries, missing receipts and source changes during compilation |
| Offline browser | PASS, 17 flows | Actual C++ WebAssembly game loaded from `file://` with network disabled; details below |
| ESP32 target | PASS | Pinned PlatformIO build linked and produced a bootable-format firmware image plus bootloader and partition images |

Native execution used GCC **14.2.0** on Linux. The sanitizer run used
`ASAN_OPTIONS=detect_leaks=0` because LeakSanitizer cannot operate under this
container's ptrace environment. AddressSanitizer and UBSan remained enabled;
this is not a claim of LeakSanitizer coverage. CI runs the sanitizer command
without that local override.

## Browser execution

Playwright **1.62.0** drove the installed Chromium **158.0.8127.0**. The tested
page was the extracted static build opened directly as a file, with offline mode
enabled. It made **zero HTTP requests** and produced **zero page errors**.
WebAssembly is embedded in `wander.js`; a local server is optional.

The browser checks traversed the title, prologue, help and exploration through
normal input; verified native Enter/Space activation of the toolbar; moved the
actual terrain camera; paused and cleared held input on blur; opened journal
and atlas while paused; and exercised fullscreen and a **390-pixel-wide** layout.
Scaled canvas hit-testing reached the correct pause control without horizontal
page overflow.

Persistence checks created both 96-byte journal slots, downloaded an actual
backup, rejected a corrupt import without changing the live journey, restored
the backup, then reloaded a fresh WASM instance at exactly the saved position.
An intentionally corrupted newest record recovered the previous complete slot.
An unavailable localStorage adapter displayed backup guidance while play
continued.

GitHub-hosted [run 47966951016](https://github.com/techrote/CYD-WANDER/actions/runs/47966951016)
at commit `370795c9663ef2c17deb92683d5bc110b9e05b63` independently passed the
same **17/17 offline browser checks in Chromium 151.0.7922.34 and Firefox 153.0**.
Both reported zero HTTP requests and zero page errors. The run's native job,
including the sanitizer checks, and its complete firmware build/package job
also succeeded.

That first hosted run was **not fully green**: after both browser tests passed,
the browser packaging step correctly rejected a dirty checkout. The Emscripten
setup action had created its untracked `emsdk-cache/` directory at the repository
root. The corrective workflow change puts that generated cache under the already
ignored `build/emsdk-cache/` directory. The packaging clean-source requirement is
unchanged; no `--allow-dirty` override was introduced. The correction's subsequent
workflow result remains a separate check from the successful browser executions
recorded above.

Host/browser performance is not presented as ESP32 or LCD performance.

## Compiled target resources

| Item | Measured or bounded value |
| --- | --- |
| Board profile | Classic ESP32-2432S028R, 240 MHz CPU, 4 MB flash, no PSRAM |
| Platform / compiler | Espressif32 7.1.3 / Xtensa GCC 8.4.0+2021r2-patch5 |
| Linker-reported static RAM | 25,248 / 327,680 bytes, 7.7% |
| Application flash usage | 513,329 / 1,310,720 bytes, 39.2% |
| Application binary | 513,696 bytes |
| Terrain arena | 101,376 bytes, dynamically allocated inside the game owner |
| Two DMA strips | 10,240 bytes total, 320 x 8 x RGB565 per strip |
| Projection worker stack request | 4,096 bytes; sequential projection remains the fallback |
| LCD transfer configuration | 40 MHz, original RGB565 stream/DMA strip path |

The static RAM figure excludes the dynamically allocated game/terrain, strip
buffers, worker stack, framework heaps and task metadata. It must not be read
as total runtime memory usage. Allocation failures produce a visible/serial
failure state. Device telemetry reports live free/minimum heap, arena/strip
bytes, frame presentation time and touch-poll gaps for physical qualification.

Application binary SHA-256 at this source checkpoint:

```text
bb99438aee2798fe58815d7e0c89da5eb40ce6b483e943fe6510d8cef2bf2b7c
```

Build-input fingerprints (source file hashes and outputs are retained in each
package's `build-receipt.json`):

```text
firmware 29362a7c717618a5e0919f94a5a07fb0ec406b6bb4d88cc1f9602de4d52536c5
browser  b98169c0cdf9f15eb8a04c2473ee9be0b7b486a3fa06a921fc1f072509ff13ca
```

Package manifests record the final full Git commit/tree and each delivered
file's size/SHA-256. Package creation refuses stale source/output pairs and
normally requires a clean committed checkout. Flash scripts verify the
extracted files before opening a serial port. No physical upload, GitHub release
or board performance claim is part of this local qualification.

## Repeating the qualification

```sh
python tools/build.py host
python tools/build.py host --sanitize
python -m unittest discover -s tools -p 'test_*.py'
python tools/build.py web
python -m pip install playwright==1.62.0
python -m playwright install chromium firefox
python tools/test_browser.py
python tools/test_browser.py --browser firefox
python -m platformio run -e cyd
python tools/package_firmware.py
python tools/package_browser.py
```

Use `--emxx /path/to/em++` for an Emscripten installation outside PATH and
`--executable /path/to/chromium` when supplying an existing Chromium runtime.
The local outputs are `build/native-tests.log`, `build/native-sanitizer.log`,
`build/previews/`, `build/browser-checks/` and the PlatformIO build directory.
The gallery in `docs/screenshots/` is generated from actual native game frames.

## Physical qualification still needed

The firmware has not been flashed to a physical board in this session. Actual
LCD color/orientation, resistive touch calibration, USB/serial flashing,
sustained memory headroom, physical frame timing and power-loss recovery on the
board remain device checks. [HARDWARE.md](HARDWARE.md) records the exact target,
pin configuration, build/flash commands and practical evaluation path.
