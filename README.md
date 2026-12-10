# CYD WANDER

### The Lantern Atlas · Far Lanterns · The Hidden Ways · Rainward Commons

A quiet exploration game for the **classic ESP32-2432S028R CYD**, with an offline browser edition built from the same C++ game. Cross six forgotten reaches and restore the Lantern Atlas. Continue through four Far Lanterns landscapes, then choose a third expedition along forgotten service roads, survey paths and crossings. Continue into Rainward Commons, where two connected landscapes share one reversible water network. Sixteen reaches support four separate endings and continued travel afterward. The earlier fourteen reaches, route semantics, journal entries and three endings remain available.

**Experimental / Draft / HOLD.** Begin with [START-HERE](START-HERE.md), then see [Living Landscapes qualification and delivery status](docs/living-landscapes/QUALIFICATION.md). The [qualified predecessor record](docs/renaissance/QUALIFICATION.md) remains separate. No merge, Ready transition, physical-board acceptance or public release is implied.

![The six playable reaches](docs/screenshots/worlds.png)

Built from the current [CYD-WANDERER](https://github.com/techrote/CYD-WANDERER) example: its Wanderer 004 / original VISI0NS terrain lineage. This game retains the native heightfield landscapes, RGB565 output, classic CYD pinout, and bounded DMA display pipeline. It adds a campaign, authored landmarks, contextual interaction, an atlas, journal, save recovery, and an accessible game interface. The archived standalone WANDERER shore prototype is not the engine here.

## Play

The [Actions workflow](https://github.com/techrote/CYD-WANDER/actions/workflows/ci.yml) contains the **offline browser** and **complete CYD firmware** package lanes. Use the exact successful candidate run and artifact identities recorded in [qualification](docs/living-landscapes/QUALIFICATION.md). The preserved [predecessor run](https://github.com/techrote/CYD-WANDER/actions/runs/48148594875) contains the earlier two-journey product; those archives do not contain Hidden Ways.

**Browser:** extract the `CYD-WANDER-Browser-…zip` package, then open `index.html`. On Windows, `000PLAY.bat` opens it in your default browser. The WebAssembly game is embedded in the local script, so no server, installation, account, or network connection is needed during play. The browser edition uses exactly the firmware's game, terrain, campaign, UI and save codecs. Local browser saves and device saves are separate.

**CYD:** the firmware is for the **classic ESP32-2432S028R with an ILI9341 panel**, 4 MB flash and no PSRAM. Use the package's `flash.bat COMx` on Windows or `flash.sh /dev/ttyUSBx` on Linux, replacing the example with the port you have verified. The package verifies its files and writes the bootloader, partition table, boot application and game at their explicit offsets. See [hardware and flashing](docs/HARDWARE.md). A successful compilation is not a physical screen/touch qualification.

## The original Lantern Atlas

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

## The Hidden Ways

Complete Far Lanterns, open its atlas page, choose **HIDDEN WAYS**, then **BEGIN HIDDEN WAYS**. A completed Far Lanterns save can start immediately. The third expedition appends four reaches and retains the two earlier endings, all earlier instrument meanings and the first 54 journal pages.

| Reach | Landscape and route choice | Environmental work |
| --- | --- | --- |
| Broken Meridian | Displaced mineral ridges, a fallen measuring scale and upper/lower survey roads | Either bearing can explain the receiver; connecting it opens a shortcut and both middle reaches |
| Copperglass Delta | A broad water basin, stepped embankments, a retaining reservoir and a service causeway | Diagnose a sluice and gauge, route the flow, then latch the safe crossing |
| Ashen Signal Works | Roofless industrial shells, low ash yards and a cross-yard connector | Configure two relays, observe their windows and test the connected line |
| The Last Crossing | A quiet high basin, star field and roofless wayhouse | Combine the water and signal repairs, open the road and complete the journey at its far side |

Delta and Works can be completed in either order; both are required before the Last Crossing. New route graphs have physical junctions, reconnections, reversible spur visits and newly opened shortcuts. Ordinary left/right steering selects a branch. The local map shows the same graph and gate state used by movement. Completed shortcuts remain available when reversible mechanisms are revisited.

The expedition contains 21 sites, including eight optional story/keepsake finds. Optional discoveries do not gate its ending. The small records describe the people who kept these roads useful, and the conclusion joins their everyday work to the earlier lantern journeys. There is no combat, inventory grind or timed failure. All three atlas pages remain accessible after the third ending.

![Four new reaches through the actual Game HUD](docs/hidden-ways/gameplay/hidden-reaches.png)

The [ordinary-input gameplay gallery](docs/hidden-ways/gameplay/README.md) contains native 320×240 frames, route and mechanism state, input traces, a third ending and exact source receipts. The separate [terrain authoring study](docs/hidden-ways/gallery/README.md) provides maps and matched restoration views; [visual review](docs/hidden-ways/review/README.md) retains an obstructed first-fork composition and its correction. Editable content and route contracts are in [Hidden Ways authoring](docs/hidden-ways/AUTHORING.md).

## Rainward Commons — Living Landscapes 003

The fourth journey follows a shared water system between **Raincatcher Crown** and **The Willow Engine**. The two reaches open together after Hidden Ways. The work changes actual paths and visible terrain: source water can close the dry spillway, power a crossing and maintenance stair, or water the lower garden. The exposed service routes remain available through every setting. Two physical repairs make the lift and garden paths permanent; the final high road opens only when both hold.

| Place | What you can understand from the landscape | Lasting work |
| --- | --- | --- |
| Raincatcher Crown | A full reservoir, dry or supplied spillway, high pressure crest and two outgoing channels | The mill catch raises a remote maintenance stair; both repairs open the return road |
| The Willow Engine | A timber wheel beside cool masonry, receiving basin, planted terraces and upper/lower work routes | Pin the counterweight and seat the root-wall stones, in either order |

**MILL → RETURN** supplies the wheel. **GARDENS → TERRACES** supplies the planted bank. A live source with the wrong downstream setting collects in the basin. Read the local bearings or thirsty-bank record and physically visit the far repair site. Water controls remain reversible after repair: a restored crossing stays usable when supply is diverted. Return to the Crown and walk to **Rainward Lookout** for a conclusion about a valley that no longer needs its keeper to remain useful.

There are fourteen new authored sites, including six optional records/keepsakes. Optional finds never gate the ending. Full collection extends the journal to 93 pages while preserving the first 77. **L** opens the same authoritative local graph used by movement; all four atlas pages remain connected.

To evaluate the new journey immediately, use the explicitly labelled [ordinary-input evaluation journal](docs/living-landscapes/EVALUATE-RAINWARD.md) included in the browser archive. It was produced by completing the unchanged v3 game. Back up your own progress before restoring it; the package never replaces a save automatically.

[Environmental authoring and mechanism contracts](docs/living-landscapes/AUTHORING.md), [four-era save compatibility](docs/living-landscapes/SAVE-FORMAT.md), [owner acceptance](docs/living-landscapes/PHYSICAL-TESTS.md) and [qualification evidence](docs/living-landscapes/QUALIFICATION.md) describe the exact scope and practical limits.

## Controls

### On the CYD or a touchscreen

| Control | Action |
| --- | --- |
| Tap the middle of the world view | Start or stop walking |
| Hold the left / right side of the world view | Steer; choose a physical branch at Hidden Ways/Rainward junctions |
| Lower left button | Reverse or face forward along the route |
| Lower centre button | Survey, collect, restore, rest, or walk/stop when nothing is nearby |
| Lower right button | Open the atlas |
| Upper right menu icon | Pause |
| Pause → Local routes, or a local-route atlas's Local map | Inspect current, visited and closed paths |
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
| L | Open/close the local route map in Hidden Ways or Rainward |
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

The current payload is **176 bytes** inside a **192-byte version-4 journal**, with explicit little-endian fields, semantic validation and two CRCs. The core retains v1, v2 and v3 decoding, old IDs, discoveries, endings, settings and valid positions. Public Restore and serial import accept complete **96-byte v1, 144-byte v2, 176-byte v3 or 192-byte v4 journals**. Bare payloads are not public backup files. Both platforms retain two alternating slots, with deterministic sequence wrap/tie rules and recovery across mixed versions. The [four-era save contract](docs/living-landscapes/SAVE-FORMAT.md) documents exact layouts and transactions.

**Back up journal** preserves all four journeys. **Export original only** produces a 96-byte v1 record, keeps the first journey/settings and maps a later-region position to Crystal camp. **Export Far Lanterns only** produces a 144-byte v2 record, keeps both earlier journeys/settings and maps a later position to Aether camp. **Export Hidden Ways only** produces a 176-byte v3 record, keeps all three earlier journeys/settings and maps a Rainward position to Meridian camp. Compatibility exports deliberately omit later journeys. Older binaries reject full v4 saves, so keep the complete backup as well.

If browser storage is disabled or full, the game remains playable and shows a save failure. Use **Back up journal** to download a file. Restore validates first, writes and verifies storage, then replaces the live journey. A refused write leaves the live journey unchanged; a failed cleanup explicitly warns that a staged import may load after reopening. Local-file storage can vary by browser profile and folder location. Clearing browser data or erasing device NVS removes its saves. A new journey requires confirmation when a valid save already exists.

## Build from source

### Native checks and renderer captures

```sh
python tools/build.py host
ASAN_OPTIONS=detect_leaks=0 python tools/build.py host --sanitize
python tools/verify_legacy_compatibility.py
python tools/verify_far_compatibility.py
python -m unittest discover -s tools -p 'test_*.py'
python tests/journal_transfer_cli_test.py
python tests/serial_dispatch_test.py
ASAN_OPTIONS=detect_leaks=0 python tests/serial_dispatch_test.py --sanitize
python tools/preview_worlds.py --hidden-only
python tools/capture_hidden_game.py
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
| Campaign | Six original, four Far Lanterns and four Hidden Ways reaches; three endings and independent middle branches |
| Real movement | Legacy trails retain their contracts; new graphs support physical forks, loops, spurs and authoritative gates |
| Input | Press/release fencing, invalid acquisition handling, drag rejection, menu isolation, held key cancellation, and stop/reverse tested |
| Saving | Three admitted journal versions, deliberate older-reader exports, semantic validation, mixed-slot recovery and staged restore |
| Rendering | 24 original and 32 independent Far Lanterns RGB565 references; new graph clearance, fixed-memory overlays and split-span parity |
| Comfort | Stationary calm mode produces a stable world viewport; physical clues remain when guidance is disabled |
| Firmware | Pinned classic ESP32 build and complete four-image packaging lane; candidate result is recorded separately |
| Browser | Shared C++ WebAssembly game with offline packaging and browser input/storage lanes; final candidate passes remain separate |

The original terrain arena is **101,376 bytes**: a 128×128 height map, packed materials and a 320×240 indexed image. The display uses two **5,120-byte DMA strips**. Gameplay, journal and rendering allocate no memory per frame. Terrain projection runs when the camera, visible world state or ambient phase changes; an unchanged calm view reuses its completed indexed image. Movement retains its separate 60 Hz fixed step, and each presentation still draws the current landscape rows and HUD. The preserved synchronous worker can divide required projection across both ESP32 cores; a sequential fallback remains valid. [Preparation measurements](docs/living-landscapes/PERFORMANCE.md) separate held views from actual moving scenes. Serial `?` reports live frame timing, heap, input queue and progress on real hardware.

Host timing, browser timing and firmware compiler resource reports are separate from **physical CYD measurements**. Physical frame rate, LCD colour/orientation, touch calibration, backlight operation and power interruption recovery still need confirmation on the owner's board. See [Hidden Ways qualification](docs/hidden-ways/QUALIFICATION.md), its [owner evaluation matrix](docs/hidden-ways/PHYSICAL-TESTS.md), the [retained Far Lanterns record](docs/renaissance/QUALIFICATION.md) and [source provenance](docs/PROVENANCE.md). Historical passes do not admit a new candidate automatically.

## Source and notices

This is an owner-directed game adaptation of `techrote/CYD-WANDERER` and the identified `techrote/CYD-VISI0NS` terrain/display components. It does not change those repositories. Original code is not assigned a new blanket public license here; that decision remains with the owner. Dependency notices and the Diviner hardware-reference notice are retained in [THIRD_PARTY_NOTICES.md](THIRD_PARTY_NOTICES.md).
