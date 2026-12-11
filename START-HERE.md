# Start here — Living Landscapes 004

**Experimental / Draft / HOLD.** This is an owner-evaluation build of CYD-WANDER
for the classic ESP32-2432S028R and an offline browser. Four journeys span
sixteen reaches. Finish the original Lantern Atlas, opt into Far Lanterns,
rediscover The Hidden Ways, then follow the shared water network of Rainward
Commons. Each has its own ending and remains available afterward.

Begin with the [004 owner guide](docs/living-landscapes-004/OWNER-GUIDE.md) and
[004 qualification record](docs/living-landscapes-004/QUALIFICATION.md).
The qualified 003 Rainward product remains independently recoverable; this
successor refines its water feedback and rendering without adding a new journey.
Earlier qualification documents retain their historical source boundaries.

**To try Rainward immediately:** the browser package includes a completed v3
journal produced by ordinary control playthroughs. [Follow this evaluation
guide](docs/living-landscapes/EVALUATE-RAINWARD.md). Back up your own journal first;
restoring this optional starting point replaces only that copy's live journey.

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
| Steer or choose a physical branch | Hold the left/right side | Hold A/D or Left/Right |
| Reverse cruise direction | Lower reverse button | R |
| Use a nearby site or instrument | Large lower-centre button | Space |
| Continue a story card | Continue button | Enter |
| Choose an instrument setting | Tap one of three large choices | Left/Right selects; Enter applies |
| Atlas / journal | Atlas button or pause menu | M / J |
| Local route map in Hidden Ways / Rainward | Pause → Local routes, or Local map in its atlas | L opens/closes |
| Choose a reach in the atlas | Tap a reach, then its travel/start button | Left/Right selects; Up/Down changes atlas page after homecoming; Enter/Space begins or travels |
| Pause or go back | Upper-right menu / Back | Escape |

The first ten reaches follow continuous bounded trails with side lanes. The
Hidden Ways adds real forks, connecting paths, optional spurs and shortcuts.
Hold the side you want as you approach a junction; its sign describes the paths
in your travel direction. A centre path may be closed until its mechanism is
restored. The local map shows actual connections: a diamond marks your current
position, double lines show visited paths, and dashed lines with an X are closed.
Reverse normally to leave a spur or return to a junction. There is no combat,
hunger, damage or race against a timer. Stop whenever you want to look.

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
Both earlier atlas pages remain open after their endings.

<details>
<summary>Instrument answers, if you want direct help</summary>

Aether's shelves agree on **EAST**. At the Foundry, choose **FULL** intake and
**DIVERT** bypass, then test the flow at the gauge. The garden call is
**ROOT → SKY → RAIN**; an incorrect choice leaves the remembered prefix intact.
The Observatory's records agree on **HOME**. Light each reach's beacon after its
three sites are complete. These are comparisons of authored inscriptions and
reversible settings, not numerical triangulation or free aiming.

</details>

## Begin and finish The Hidden Ways

After the Far Lanterns homecoming, open its atlas page and choose **HIDDEN WAYS**,
then **BEGIN HIDDEN WAYS**. Earlier discoveries, settings, journal entries and
endings are retained. The new journey begins at Broken Meridian camp.

| Reach | What to look for | What the work changes |
| --- | --- | --- |
| Broken Meridian | Upper and lower roads reveal different views of the broken survey scale; either bearing explains the receiver | Connect the receiver to open its shortcut and both middle reaches |
| Copperglass Delta | Inspect a sluice and overflow gauge, then check the work road at its winch | Route water away from a solid causeway and latch the safe crossing |
| Ashen Signal Works | Inspect two relays and their visible line, using the cross-yard connector or another approach | Join the relay windows, test the line and open the service road |
| The Last Crossing | Read the freight register and consider what water and signal each promise at the wayhouse | Open the final crossing, walk through it and complete the journey at the far side |

Delta and Works can be completed in either order. Both repairs open the Last
Crossing. Each new reach also has a story spur and a keepsake; these eight
optional finds do not gate the ending. Completion percentages include optional
discovery, so an ending can be complete below 100%.

Wrong settings are safe to change. The journal keeps discovered clues, and
necessary long routes remain available. A latched shortcut stays open when you
revisit a reversible mechanism. Camp return keeps your work, and an interrupted
journey resumes standing still on its saved route edge. The third ending is at
the far side of the Last Crossing; there is no extra mandatory return to camp.
Afterward, all three atlas pages and earlier journal entries remain accessible.

<details>
<summary>Hidden Ways answers, if you want direct help</summary>

Read either Meridian bearing and set the junction receiver to **THROUGH**.
In the Delta, inspect the overflow gauge, choose **CHANNEL** at the head sluice,
then **LATCH** at the crossing winch. In the Works, physically inspect/configure
the yard relay to **MID** and the exit relay to **HOME**, then **TEST LINE** at
the return board. Read the freight register at the Last Crossing, choose
**BOTH** at its dial, then walk the opened road to **The Common Road**. Optional
spur records and keepsakes can be visited before or after the ending.

</details>

## Begin and finish Rainward Commons

After the Hidden Ways ending, open its atlas and choose **RAINWARD IV**, then
**BEGIN RAINWARD COMMONS**. A genuine completed v3 journal can start immediately.
Both Raincatcher Crown and The Willow Engine are open from the outset. Earlier
endings and every discovery remain intact.

The reservoir's headgate and valley's distribution valve control one network.
Inspect the pressure crest above, then follow the supplied channel below.

| Source headgate | Valley distribution | Physical result |
| --- | --- | --- |
| HOLD | Any | Supply rests; the Crown's spillway is dry and passable |
| MILL | RETURN | Wheel supplied; the lift crossing and remote maintenance stair open |
| GARDENS | TERRACES | Terraces watered; the garden steps open |
| MILL or GARDENS | Other setting | Live water collects in the receiving basin; use safe service paths |

Read the wheel bearings, then visit the far counterweight platform and **PIN
THE CATCH** while the wheel has supply. Read the thirsty bank, then visit its
retaining wall and **SEAT THE STONES** while the terraces have water. Either
repair can come first. The main bank, lower walk and service cut remain open,
so you cannot strand yourself by choosing a different water route.

Each repair makes its path permanent. Deliberately divert or hold water afterward:
the restored routes still work. After both repairs, return to the Crown and
walk the opened high road to **Rainward Lookout**. Its ending remains recorded;
all four journeys are still accessible. Six optional discoveries add context and
keepsakes but never block a crossing or conclusion.

The landscape changes with the network: cyan channels show active supply,
the shallow basin fills when the downstream route does not receive it, the
solid crossing gate lowers, and restored beds remain planted when dry. The
local map shows the same open/closed paths. Hints can be disabled without
changing any of these environmental signals.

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

Current saves contain a **176-byte version-4 campaign inside a 192-byte journal**.
The core reads original v1, Far Lanterns v2 and Hidden Ways v3 saves while retaining their
progress, endings, settings and valid positions. Public Restore and serial import
accept complete **96-byte v1, 144-byte v2, 176-byte v3 or 192-byte v4 journals**. Two alternating
slots recover a previous valid record when the newest is truncated, corrupted or
semantically impossible, including a mixed-version upgrade. Bare campaign
payloads are not public backup files.

**Back up journal** preserves all four journeys. The browser's save notes also
offer three deliberate recovery exports for earlier binaries:

| Export | What it keeps | Position when exported from a later reach |
| --- | --- | --- |
| Export original only | First six reaches, original ending and settings, in a 96-byte v1 journal | Crystal Floodlands shore camp |
| Export Far Lanterns only | Both earlier journeys, their mechanisms/endings and settings, in a 144-byte v2 journal | Aether Terraces camp |
| Export Hidden Ways only | All three earlier journeys, mechanisms, routes and settings, in a 176-byte v3 journal | Meridian camp |

Each compatibility export deliberately omits progress introduced after its reader.
Older binaries cannot read a full v4 record. Keep a full backup
as well as any recovery export. The [save-format guide](docs/living-landscapes/SAVE-FORMAT.md)
documents the exact layouts and migration rules.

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
save. Do not erase the chip to update the game. The
[Rainward owner matrix](docs/living-landscapes/PHYSICAL-TESTS.md) covers linked
water states, both repair orders, permanent return routes and genuine v3 NVS
migration. The retained
[Hidden Ways owner matrix](docs/hidden-ways/PHYSICAL-TESTS.md) adds physical
junction choice, connector return, saved branches and all three journeys to
the retained [classic CYD matrix](docs/renaissance/PHYSICAL-TESTS.md). Record LCD
colour/orientation, touch, input fences, sustained timing, heap, DMA ownership
and power-loss recovery against the exact package. Serial
**?** at 115200 reports frame phases, memory and input service. Compiler resource
figures and browser/native timings do not establish physical CYD FPS.

For source builds, authoring and exact qualification evidence, see `README.md`,
`docs/living-landscapes/AUTHORING.md` and `docs/living-landscapes/QUALIFICATION.md` in the
repository or the firmware package's source archive. The earlier qualification
and authoring records remain available for their own checkpoints.
