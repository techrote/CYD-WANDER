# CYD WANDER

### The Lantern Atlas

A complete, quiet exploration campaign for the **classic ESP32-2432S028R CYD**, with an offline browser edition built from the same C++ game. Cross six forgotten reaches, survey their landmarks, recover hidden keepsakes, and restore a chain of beacons. When all six lights answer, return to the first camp to finish the Atlas. The world stays open afterward.

![The six playable reaches](docs/screenshots/worlds.png)

Built from the current [CYD-WANDERER](https://github.com/techrote/CYD-WANDERER) example: its Wanderer 004 / original VISI0NS terrain lineage. This game retains the native heightfield landscapes, RGB565 output, classic CYD pinout, and bounded DMA display pipeline. It adds a campaign, authored landmarks, contextual interaction, an atlas, journal, save recovery, and an accessible game interface. The archived standalone WANDERER shore prototype is not the engine here.

## Play

The [Actions page](https://github.com/techrote/CYD-WANDER/actions/workflows/ci.yml) builds a **browser offline package** and a **complete CYD firmware package** for each source revision. Open a successful run and download its named artifact.

**Browser:** extract the `CYD-WANDER-Browser-…zip` package, then open `index.html`. On Windows, `000PLAY.bat` opens it in your default browser. The WebAssembly game is embedded in the local script, so no server, installation, account, or network connection is needed during play. The browser edition uses exactly the firmware's game, terrain, campaign, UI and save codecs. Local browser saves and device saves are separate.

**CYD:** the firmware is for the **classic ESP32-2432S028R with an ILI9341 panel**, 4 MB flash and no PSRAM. Use the package's `flash.bat COMx` on Windows or `flash.sh /dev/ttyUSBx` on Linux, replacing the example with the port you have verified. The package verifies its files and writes the bootloader, partition table, boot application and game at their explicit offsets. See [hardware and flashing](docs/HARDWARE.md). A successful compilation is not a physical screen/touch qualification.

## Your expedition

| Reach | Landscape | What opens the route |
| --- | --- | --- |
| Crystal Floodlands | Moonlit water, mineral islands and crystal groves | Starting reach |
| Basalt Cathedral | Descending black columns and stepped halls | Restore the Crystal beacon |
| Mycelial Expanse | Rolling fungal hills and luminous growth | Restore the Crystal beacon |
| Cloudfall Gorge | A river through stratified canyon walls | Restore both Basalt and Mycelial beacons |
| Obsidian Metropolis | Empty boulevards, terraces and towers | Restore the Cloudfall beacon |
| Spectral Dunes | Wide, flowing ridges beneath a violet sky | Restore the Cloudfall beacon |

Each reach has **three authored survey sites**, **one optional keepsake** off the centre of the trail, and **one beacon**. Survey the three sites before lighting its beacon. The two branches can be explored in either order. An objective diamond, distance readout, world markers and atlas explain where to go. Turn the guidance off to discover the routes for yourself; physical keepsake lights remain visible.

The landscapes use the example's continuous, bounded trail navigation. Walk forward or back, steer into side lanes, stop to observe, and travel between unlocked reaches using the atlas. There is no time limit, combat, hunger meter or loss of discoveries. A region's camp is always reachable through the atlas or pause menu. This is a focused expedition along authored trails, not an unrestricted open-world terrain editor.

Discoveries add their stories to the field journal. Restored landmarks and beacons visibly light up in the landscape. Collecting all six optional keepsakes fills the remaining pages; they are not required to complete the main journey. The ending and postgame journal persist across restarts.

![The title, discoveries, atlas, journal and ending](docs/screenshots/journey.png)

## Controls

### On the CYD or a touchscreen

| Control | Action |
| --- | --- |
| Tap the middle of the world view | Start or stop walking |
| Hold the left / right side of the world view | Steer into the side lanes |
| Lower left button | Reverse or face forward along the route |
| Lower centre button | Survey, collect, restore, rest, or walk/stop when nothing is nearby |
| Lower right button | Open the atlas |
| Upper right menu icon | Pause |
| Physical **BOOT** button after startup | Open or close the pause menu |

Movement stops in menus and discovery cards. A held touch cannot leak into a newly opened screen. Dragging does not count as a tap. The left-handed option exchanges the reverse and atlas buttons. Hold BOOT during reset only when you deliberately want the ESP32 flashing bootloader.

### On a keyboard

| Key | Action |
| --- | --- |
| W / Up | Walk forward while held |
| S / Down | Walk backward while held |
| A / D or Left / Right | Steer |
| Enter | Begin/continue, close a discovery/help card, or toggle walking |
| Space | Context action |
| R | Reverse the touch/cruise walking direction |
| M | Atlas |
| J | Field journal |
| H | Help |
| Escape | Pause/back |
| P | Save now while exploring |

The browser pauses when it loses focus. Touch, pointer and keyboard input all drive the same controller. Its surrounding buttons offer pause, atlas, journal, help and fullscreen. The lower page includes journal backup and restore; a backup is a small `.wander` file.

### Comfort and guidance

The settings menu exposes gentle/normal/brisk walking pace, steering sensitivity, CYD backlight brightness, handedness, inverted steering, compass visibility, objective hints, calm motion and a high-contrast HUD. **Calm motion freezes ambient water/sky animation while keeping camera motion continuous.** The camera has no walking bob or flashing transitions. Browser brightness follows your display; the backlight setting applies to the CYD.

## Saving and recovery

The campaign automatically saves after discoveries, beacon activation, travel, settings changes, entering pause and periodically during exploration. You can also save explicitly from pause. Continuing a journey restores the exact region, route position, side lane, progress and settings; it resumes standing still.

The portable campaign payload is **80 bytes**, with explicit little-endian fields, a version and CRC. The storage journal wraps it in a **96-byte record** with a sequence and its own checksum. Both the CYD's NVS storage and the browser keep two alternating slots. A partial, corrupted or semantically impossible newest record is rejected and the preceding valid one is loaded. A new slot is read back before it becomes active. The codec does not rely on C++ struct packing.

If browser storage is disabled or full, the game remains playable and shows a save failure. Use **Back up journal** to download a file; restore validates the complete record before replacing your current journey. Clearing site data, deleting the browser profile or erasing the device's NVS removes those local saves. A new journey requires confirmation when a valid save already exists.

## Build from source

### Native checks and renderer captures

```sh
python tools/build.py host
python tools/build.py host --sanitize
python -m unittest discover -s tools -p 'test_*.py'
```

Requires a C++17 compiler and Python 3. Native tests exercise the **actual gameplay and terrain implementation**, including a complete playthrough using the regular controls. The preview executable writes genuine 320×240 frames and a manifest into `build/previews`. `python tools/gallery.py` converts them to the checked-in screenshot gallery without third-party Python dependencies.

### Offline browser edition

Install [Emscripten](https://emscripten.org/docs/getting_started/downloads.html) **3.1.74**, activate its environment, then:

```sh
python tools/build.py web
python tools/package_browser.py
```

Open `build/web/index.html`. The package is written to `build/delivery`. It contains the local HTML/CSS, the browser adapter and the embedded-WASM game. Build and package receipts bind outputs to their source inputs and reject stale deliverables.

### ESP32 firmware

```sh
python -m pip install platformio==6.1.18
python -m platformio settings set enable_telemetry No
python -m platformio run -e cyd
python tools/package_firmware.py
```

The exact platform, framework, compiler, display driver and touch driver pins are in [platformio.ini](platformio.ini). The firmware runs at the stock 240 MHz CPU and a 40 MHz LCD SPI clock. It does not require wireless services, SD storage, audio hardware or PSRAM. The package includes source identity, image offsets, SHA-256 checksums, build receipts and flash scripts.

## Engineering and verification

| Area | Implementation and checks |
| --- | --- |
| Campaign | Six regions, 18 surveys, six keepsakes, branched unlocks, an ending and postgame; both branch orders and optional-free completion tested |
| Real movement | Full route witness reaches every objective and off-lane keepsake through the terrain camera and ordinary controls |
| Input | Press/release fencing, invalid acquisition handling, drag rejection, menu isolation, held key cancellation, and stop/reverse tested |
| Saving | Every record bit corruption, all truncated-write lengths, invalid progress with a valid CRC, sequence wrap and recovery tested |
| Rendering | All six original terrain styles, fixed-memory overlays, pure split-span compositing, clipping guards, actual UI and story layouts tested |
| Comfort | Stationary calm mode produces a stable world viewport; physical clues remain when guidance is disabled |
| Firmware | Classic ESP32 target is compiled in CI and packaged with all required flash images |
| Browser | The compiled game runs offline; browser checks cover input, persistence and recovery |

The original terrain arena is **101,376 bytes**: a 128×128 height map, packed materials and a 320×240 indexed image. The display uses two **5,120-byte DMA strips**. Gameplay, journal and rendering allocate no memory per frame. Terrain projection runs once per presented frame; movement uses a separate 60 Hz fixed step. The preserved synchronous worker can divide projection across both ESP32 cores; a sequential fallback remains valid. Serial `?` reports live frame timing, heap, input queue and progress on real hardware.

Host timing, browser timing and firmware compiler resource reports are separate from **physical CYD measurements**. Physical frame rate, LCD colour/orientation, touch calibration, backlight operation and power interruption recovery still need confirmation on the owner's board. See [qualification](docs/QUALIFICATION.md) for the measured build and checks, and [the source provenance](docs/PROVENANCE.md) for exact donor identities.

## Source and notices

This is an owner-directed game adaptation of `techrote/CYD-WANDERER` and the identified `techrote/CYD-VISI0NS` terrain/display components. It does not change those repositories. Original code is not assigned a new blanket public license here; that decision remains with the owner. Dependency notices and the Diviner hardware-reference notice are retained in [THIRD_PARTY_NOTICES.md](THIRD_PARTY_NOTICES.md).
