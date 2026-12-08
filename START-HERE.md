# Start here — The Lantern Atlas and the Far Lanterns

**Experimental / Draft / HOLD.** This is an owner-evaluation build of CYD-WANDER
for the classic ESP32-2432S028R and an offline browser. The first six-reach game
remains complete. Four new reaches open as a freely chosen second expedition
after its homecoming. Nothing in the new expedition removes the first ending.

## Play the offline browser edition

Extract the complete `CYD-WANDER-Browser-…zip` into a folder. On Windows,
double-click **000PLAY.bat**; on other systems, open **index.html** in Chromium
or Firefox. Keep the files together. The C++ game and terrain are compiled into
embedded WebAssembly, so play needs no internet connection, account, server or
package installation. Browser and firmware use the same simulation and renderer.

An Actions artifact may contain the named game ZIP. Extract that inner ZIP too
before launching. `manifest.json` identifies the exact source commit and tree;
`python verify.py` checks the packaged files. Choose the intended successful
candidate run, rather than a historical baseline artifact with a similar name.

For a new journey, **Enter** or **Begin journey** opens the introduction. Continue through
the help card. You arrive standing at the Crystal Floodlands shore camp. The page
also provides fullscreen, journal, atlas, help and save controls.

## Travel and discover

| Action | Touchscreen | Keyboard |
| --- | --- | --- |
| Move | Tap the centre to walk/stop | Hold W/Up or S/Down |
| Steer into a side lane | Hold the left/right side | Hold A/D or Left/Right |
| Reverse cruise direction | Lower reverse button | R |
| Use a nearby site or instrument | Large lower-centre button | Space |
| Continue a story card | Continue button | Enter |
| Choose an instrument setting | Tap one of three large choices | Left/Right selects; Enter applies |
| Atlas / journal | Atlas button or pause menu | M / J |
| Choose a reach in the atlas | Tap a reach, then its travel/start button | Left/Right selects; Up/Down changes atlas page after homecoming; Enter/Space begins or travels |
| Pause or go back | Upper-right menu / Back | Escape |

Travel follows a continuous, bounded trail with side lanes. Sites and optional
keepsakes lie at deliberate points along it. Move forward or reverse and steer
toward a side light. There is no unrestricted free-roam camera, combat, hunger,
damage or race against a timer. Stop whenever you want to look.

The objective and distance at the top give a gentle route hint. The large context
button changes when a nearby interaction is available. Menus stop movement.
Release a touch or held key after a screen change before choosing another action;
this prevents an old press from activating the new screen. The browser also
pauses on focus loss.

Use **Return to camp** in pause, or select the current reach in the atlas, to
return to its entry. You keep discoveries and mechanism progress. Atlas travel
also lets you revisit an unlocked reach without repeating its route.

## Finish the original Lantern Atlas

Read three sites in each reach, then wake its beacon. Crystal opens Basalt and
Mycelial; both together open Cloudfall; Cloudfall opens Obsidian and Spectral.
Each pair can be explored in either order. Six optional keepsakes invite short
side-lane excursions and add stories, but never block a route or ending.

After all six beacons answer, travel to **Crystal Floodlands** and interact at
the shore camp to complete the Atlas. The ending stays recorded. The original
world remains available for keepsakes, journal reading and quiet exploration.

## Begin and finish the Far Lanterns

Once the original ending is complete, open the atlas and tap **FAR LANTERNS** at
the top. You can inspect this page without starting. Choose **BEGIN FAR LANTERNS**
to opt in and arrive at Aether camp. A completed original save can do this
immediately; no old objectives need replaying.

| Reach | What to investigate | What changes |
| --- | --- | --- |
| Aether Terraces | Compare two shelf inscriptions, then set the receiver | A signal trace connects the terraces; lighting Aether's beacon opens Foundry and Verdant |
| Silent Foundry | Set an intake and bypass, then explicitly test the gauge | The reservoir and cooling runs reflect the routing; the beacon preserves balanced flow |
| Verdant Mechanism | Learn the garden's call, then play it at the resonator | Correct notes remain remembered; root beds and gardens wake in stages |
| Far Lantern Observatory | Read two homeward records and align the meridian | The observation bowl and meridian answer; its beacon completes the network |

Foundry and Verdant can be completed in either order. Both beacons open the
Observatory. After lighting all four new beacons, return to **Aether Terraces
camp** and choose **Complete Far Lanterns** for the second ending.

The mechanisms are patient. Wrong bearings are harmless. Foundry valves can be
changed or reset before its beacon is lit; their current configuration is saved.
The resonator keeps each correct note after a mistake, a visit elsewhere or a
restart. There is no hidden timer or reflex requirement. The journal retains
clues, and the instrument panel explains its current state.

Each new reach has one optional keepsake. Collection percentages include them:
**80% with an ending complete is valid** when optional items were left behind.
Both atlas pages remain open after both endings.

<details>
<summary>Instrument answers, if you want direct help</summary>

Aether's shelves agree on **EAST**. At the Foundry, choose **FULL** intake and
**DIVERT** bypass, then test the flow at the gauge. The garden call is
**ROOT → SKY → RAIN**; an incorrect choice leaves the remembered prefix intact.
The Observatory's records agree on **HOME**. Light each reach's beacon after its
three sites are complete. These are comparisons of authored inscriptions and
reversible settings, not numerical triangulation or free aiming.

</details>

## Save, move and recover a journey

The game saves after discoveries, travel and settings changes, when entering
pause, and periodically while exploring. Pause offers an explicit save. Continue
restores region, route position, side lane, discoveries and settings, standing
still. Watch the save feedback: unavailable storage does not stop play, but it
means you should make a backup.

In the browser, **Back up journal** downloads a complete `.wander` file.
**Restore journal** imports that file in another copy of the game. Restore
validates the complete record before replacing the live journey. Back up before
moving the folder, changing browsers or clearing browser data: local-file
storage identity can depend on the browser profile and location. Browser storage
is separate from ESP32 NVS; a web page does not silently read a connected board.

Current saves contain a 128-byte version-2 campaign inside a 144-byte journal.
The core migrates original 80-byte campaign payloads without changing progress,
ending, settings or position. Public Restore and serial import accept complete
**96-byte legacy or 144-byte current journal files**, not bare payloads. Two alternating slots recover a previous
valid record when the newest is truncated, corrupted or semantically impossible,
including during an upgrade.

Older binaries cannot read full new saves. **Export original only** in the
browser's save notes makes a deliberate 96-byte old-format export. It keeps the
original journey and settings and omits the continuation. If you were in a new
reach, it places the exported original journey at the shore camp. Keep the full
backup too, so you can return to the continuation in this build.

### Transfer a backup to or from the CYD

The firmware package includes `tools/transfer_journal.py`. Close other serial
monitors, pause the game, and identify the board's actual port. Install
`pyserial==3.5` only for this optional transfer tool. It never discovers ports or
flashes firmware. Replace `YOUR_VERIFIED_PORT` below with the port you identified:

```sh
python -m pip install pyserial==3.5
python tools/transfer_journal.py backup --port YOUR_VERIFIED_PORT atlas.wander
python tools/transfer_journal.py verify atlas.wander
python tools/transfer_journal.py restore --port YOUR_VERIFIED_PORT atlas.wander
```

A device backup can be restored with the browser's **Restore journal** control;
a browser backup can be restored to the device with the same tool. Both old and
new journal formats are accepted. Local `verify` checks exact framing and both
CRCs; the device's shared C++ codec additionally validates campaign semantics.
The device acknowledges import only after NVS write/readback and replacement of
the live game succeed. Rejected input or failed persistence leaves the live
journey intact. A storage cleanup failure explicitly warns that the stored
import may load at restart. Keep a backup when investigating any such error.

The protocol/parser and CLI have native/simulated tests. Physical USB/serial,
reset-line behaviour and NVS power-loss acceptance still require the real board.
No port was opened as part of these host tests. Choose a fresh backup filename;
replacing an existing backup requires the tool's explicit `--overwrite` option.
If a destination filesystem rejects the default hard-link publication, choose a
fresh filename and use `--overwrite` to select atomic replacement instead.

## Comfort and the small display

Pause → Settings offers gentle/normal/brisk walking pace, steering sensitivity,
handedness, steering inversion, compass, guidance, calm motion and a high-contrast
HUD. Settings have two pages. Calm motion freezes ambient animation while camera
motion stays continuous; persistent channels and garden clues remain visible.
The camera has no walking bob or flashing transitions. CYD brightness controls
its backlight; browser brightness follows your display.

## Evaluate the classic CYD build

Use the **separate firmware ZIP**, for the classic **ESP32-2432S028R / ILI9341 /
XPT2046 / 4 MB / no PSRAM** board. It includes four flash images, explicit
offsets, source, ELF, receipts, checksums and verification/flash scripts. Identify
your actual board and serial port before running a script. This work does not
flash hardware or assume a COM port identity.

| Image | Offset |
| --- | --- |
| bootloader.bin | 0x1000 |
| partitions.bin | 0x8000 |
| boot_app0.bin | 0xe000 |
| firmware.bin | 0x10000 |

The scripts preserve NVS; ordinary application updates can migrate an existing
save. Do not erase the chip to update the game. The physical matrix in the firmware package's
`PHYSICAL-TESTS.md` (repository: `docs/renaissance/PHYSICAL-TESTS.md`) covers LCD colour/orientation, touch, input
fences, sustained timing, heap, DMA ownership and power-loss recovery. Serial
**?** at 115200 reports frame phases, memory and input service. Compiler resource
figures and browser/native timings do not establish physical CYD FPS.

For source builds, authoring and exact qualification evidence, see `README.md`,
`docs/continuation/AUTHORING.md` and `docs/renaissance/QUALIFICATION.md` in the
repository or the firmware package's source archive.
