# CYD WANDER

### The Lantern Atlas · Far Lanterns continuation

A quiet exploration game for the **classic ESP32-2432S028R CYD**, with an offline browser edition built from the same C++ game. Cross six forgotten reaches and restore the Lantern Atlas. After its homecoming, choose a second expedition through four new landscapes: compare bearings, route water through an abandoned foundry, teach a garden its remembered call, and bring the far lantern's reply home. Both journeys have their own ending, and both worlds stay open afterward.

**Experimental / Draft / HOLD.** Begin with [START-HERE](START-HERE.md), then see the [current qualification record](docs/renaissance/QUALIFICATION.md). No physical-board acceptance or public release is implied.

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

### The Far Lanterns

After the original homecoming, open the atlas, choose **FAR LANTERNS**, then **BEGIN FAR LANTERNS**. Existing completed saves can begin immediately. Previewing the second atlas does not start it; beginning it preserves every original discovery and the first ending.

| Reach | Landscape and purpose | Restoration |
| --- | --- | --- |
| Aether Terraces | Mineral shelves, exposed ridges and distant signal pylons | Compare two inscribed bearings and align a receiver |
| Silent Foundry | Industrial mesas, a reservoir, cooling channels and a kiln | Adjust two reversible valves, test the gauge, then latch the balanced flow |
| Verdant Mechanism | Rooted crowns, stepped gardens and a rain instrument | Play a three-note call; correct notes survive mistakes and reloads |
| Far Lantern Observatory | Open night panorama, crater rim and stepped bowl | Read homeward records, align the meridian, and return its light |

Lighting Aether's beacon opens Foundry and Verdant together; they can be completed in either order. Their replies open the Observatory. Return to **Aether camp** after lighting all four new beacons for the independent ending. Four new keepsakes are optional; the journal has 54 bounded pages across both expeditions. An optional-free journey may show 80% collection progress while its ending is complete.

Instruments use three large choices, explicit feedback and no timing test. Foundry settings can be reversed until its beacon preserves the balanced result. The living mechanism remembers each correct note. Restoration changes the rendered channels, ground traces and garden beds on later visits, including with calm motion enabled. Bearing puzzles compare written environmental clues; they do not require free aiming or numerical triangulation.

Editable definitions, terrain recipes and the shared-core route inspector are documented in [content authoring](docs/continuation/AUTHORING.md).

![The four authored continuation reaches](docs/continuation/gallery/continuation.png)

The [authored gallery](docs/continuation/gallery/README.md) includes genuine renderer frames, route maps, restoration comparisons and retained rejected compositions. The [final gameplay gallery](docs/renaissance/gallery/README.md) records ordinary-input arrivals, instruments and the separate ending at the frozen runtime source.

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

Inside the atlas, Left/Right selects a reach, Up/Down switches atlas pages after homecoming, and Enter/Space begins or travels.

The browser pauses when it loses focus. Touch, pointer and keyboard input all drive the same controller. Its surrounding buttons offer pause, atlas, journal, help and fullscreen. The lower page includes journal backup and restore; a backup is a small `.wander` file.

### Comfort and guidance

The settings menu exposes gentle/normal/brisk walking pace, steering sensitivity, CYD backlight brightness, handedness, inverted steering, compass visibility, objective hints, calm motion and a high-contrast HUD. **Calm motion freezes ambient water/sky animation while keeping camera motion continuous.** The camera has no walking bob or flashing transitions. Browser brightness follows your display; the backlight setting applies to the CYD.

## Saving and recovery

The campaign automatically saves after discoveries, beacon activation, travel, settings changes, entering pause and periodically during exploration. You can also save explicitly from pause. Continuing a journey restores the exact region, route position, side lane, progress and settings; it resumes standing still.

The current payload is **128 bytes** inside a **144-byte version-2 journal**, with explicit little-endian fields, semantic validation and two CRCs. The core migrates original **80-byte payloads** with their discoveries, ending, position and settings intact. Public Restore and serial import accept complete **96-byte legacy or 144-byte current journal files**, not bare payloads. Both platforms retain two alternating slots. Invalid newest records fall back to the preceding valid slot, including across format versions; a new slot is read back before it becomes active. The codec does not rely on C++ struct packing.

**Back up journal** preserves the complete current game. **Export original only** exports the old 96-byte format for an older binary: it keeps the first journey and settings, omits the continuation, and moves a traveller in a new reach to the original shore camp. Older binaries reject full new-format saves. Keep the complete backup too.

If browser storage is disabled or full, the game remains playable and shows a save failure. Use **Back up journal** to download a file; restore validates the complete record before replacing your current journey. Clearing site data, deleting the browser profile or erasing the device's NVS removes those local saves. A new journey requires confirmation when a valid save already exists.

## Build from source

### Native checks and renderer captures

```sh
python tools/build.py host
ASAN_OPTIONS=detect_leaks=0 python tools/build.py host --sanitize
python tools/verify_legacy_compatibility.py
python -m unittest discover -s tools -p 'test_*.py'
python tests/journal_transfer_cli_test.py
python tests/serial_dispatch_test.py
ASAN_OPTIONS=detect_leaks=0 python tests/serial_dispatch_test.py --sanitize
```

Requires a C++17 compiler and Python 3. Native tests exercise the **actual gameplay and terrain implementation**, including complete original and expanded playthroughs using regular controls. The preview executable writes genuine 320×240 frames and a manifest into `build/previews`. `python tools/gallery.py` converts them to the checked-in screenshot gallery without third-party Python dependencies. The old-reader check needs full Git history. ASan/UBSan runs above disable LeakSanitizer in unsupported execution environments; no leak-sanitizer coverage is claimed.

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
| Campaign | Six original and four opt-in reaches, two endings, both branch orders, ten optional keepsakes and persistent instruments |
| Real movement | Full route witness reaches every objective and off-lane keepsake through the terrain camera and ordinary controls |
| Input | Press/release fencing, invalid acquisition handling, drag rejection, menu isolation, held key cancellation, and stop/reverse tested |
| Saving | Every record bit corruption, all truncated-write lengths, invalid progress with a valid CRC, sequence wrap and recovery tested |
| Rendering | All six original terrain styles, fixed-memory overlays, pure split-span compositing, clipping guards, actual UI and story layouts tested |
| Comfort | Stationary calm mode produces a stable world viewport; physical clues remain when guidance is disabled |
| Firmware | Classic ESP32 target is compiled in CI and packaged with all required flash images |
| Browser | The compiled game runs offline; browser checks cover input, persistence and recovery |

The original terrain arena is **101,376 bytes**: a 128×128 height map, packed materials and a 320×240 indexed image. The display uses two **5,120-byte DMA strips**. Gameplay, journal and rendering allocate no memory per frame. Terrain projection runs once per presented frame; movement uses a separate 60 Hz fixed step. The preserved synchronous worker can divide projection across both ESP32 cores; a sequential fallback remains valid. Serial `?` reports live frame timing, heap, input queue and progress on real hardware.

Host timing, browser timing and firmware compiler resource reports are separate from **physical CYD measurements**. Physical frame rate, LCD colour/orientation, touch calibration, backlight operation and power interruption recovery still need confirmation on the owner's board. See [current qualification](docs/renaissance/QUALIFICATION.md) and the [retained baseline record](docs/QUALIFICATION.md) for measured builds and checks, and [the source provenance](docs/PROVENANCE.md) for exact donor identities.

## Source and notices

This is an owner-directed game adaptation of `techrote/CYD-WANDERER` and the identified `techrote/CYD-VISI0NS` terrain/display components. It does not change those repositories. Original code is not assigned a new blanket public license here; that decision remains with the owner. Dependency notices and the Diviner hardware-reference notice are retained in [THIRD_PARTY_NOTICES.md](THIRD_PARTY_NOTICES.md).
