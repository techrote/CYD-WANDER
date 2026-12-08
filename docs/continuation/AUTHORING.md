# Far Lantern continuation: content and terrain authoring

The four reaches are an optional continuation of the original completed Lantern
Atlas. IDs 0–5 and their story, routes and RGB565 images retain their meaning.
The continuation uses IDs 6–9; it does not replace the first homecoming.

## Authored reaches

| ID | Reach | Physical composition | Interaction language | Optional excursion |
| --- | --- | --- | --- | --- |
| 6 | Aether Terraces | Broad mineral terraces, open ridges, low sighting shelves and distant asymmetric signal pylons | Compare two recorded bearings, then set the receiver | Folded Horizon in the left lane at route 61 |
| 7 | Silent Foundry | Separate industrial mesas, a kiln, retaining walls, cooling channels and low valve consoles | Reversible intake/bypass routing, followed by an explicit gauge test | Apprentice's Stamp in the right lane at route 62 |
| 8 | Verdant Mechanism | Solid rooted crowns, broad green valleys, reclaimed terraces and three waiting seedbeds | Preserve the correct prefix of the ROOT / SKY / RAIN call | Copper Seed in the left lane at route 63 |
| 9 | Far Lantern Observatory | A low breached crater rim, an open night panorama, meridian stones and a concave stepped observation bowl | Compare the two homeward bearings and align the final lantern | Unnamed Star in the right lane at route 65 |

The bearing puzzles compare explicitly authored inscriptions. They do not claim
numerical triangulation or a player-controlled free aiming camera. The HEIGHTFIELD
is solid: crowns, bowls, terraces and instruments contain no suspended roofs,
arbitrary overhangs, underground voids or bridges over open space.

## Editing the content

`src/game/content.cpp` is the immutable campaign table. It holds region IDs,
names, introductions, three site anchors and their useful clues, optional items,
beacons, seeds and route coordinates. New names fit 24 characters and story
paragraphs fit 180 characters. A C++17 compile-time validator checks these
limits, unique names, region/preset identity, route bounds, landmark order and
beacon separation in every firmware/browser build. Native narrative tests also
check display fit. Do not change old IDs or repurpose old progress bits.

`src/render/world.cpp` contains the actual terrain recipes. The continuation
uses presets 9–12 internally, independently of the six retained presets 3–8.
The small `offsets[4][9]` table specifies each new route's centreline at sixteen
cell intervals. Q8 interpolation and a bounded interpolated tangent retain
continuous travel. `buildContinuation` composes low-frequency relief with
explicit solid landforms; `terrace` supports stepped rectangular and rounded
footprints. Each route keeps a nine-cell low corridor for the legal +/-3 lanes.

The authored sky and palette tables are immutable and small. New scenes reserve
palette entries 240–247 for root accents and 248–255 for signal/water accents.
Their ordinary terrain uses entries 1–239. The original palette and projection
index rules are untouched, as checked against 24 recorded original RGB565 frames.
No additional image buffer or height map is introduced.

## Restoration is presentation of authoritative state

The game calls `World::setProgress` followed by
`World::setRestoration(kind, state)` before projection. World rendering never
writes campaign state and cannot award a discovery. The bounded encodings are:

| Kind | State interpretation | Visible consequence |
| --- | --- | --- |
| 0 | Original expedition | Existing survey and beacon response |
| 1 | Aether alignment, 0 or 1 | A continuous low signal trace links the shelves and receiver |
| 2 | Intake in bits 0–1; bypass in bits 2–3 | The left supply and holding reservoir fill before the right cooling run; only the separately tested survey state lights the distant kiln |
| 3 | Correct resonance prefix, 0–3 | Each correct note wakes a low seedbed, its root branch and a separate interlaced ground-garden band |
| 4 | Final alignment, 0 or 1 | The meridian trace and observation-bowl rim answer in gold |

Low channel accents only paint actual ground cells. Adjacent instrument walls
are excluded, so water does not appear to climb a console. Bed growth occurs
outside the protected movement corridor. The height maximum is recomputed after
these bounded changes, preserving projection culling correctness. Revisit and
reversal tests compare exact pixel output, including interrupted configurations.
Calm motion preserves these physical clues while keeping stationary views fixed.
The ground traces extend beyond the final beacon into the visible landscape.
These scenic extensions do not enlarge the bounded travel lane. The forward
garden bands and distant receiver are deliberately framed above the exploration
HUD from their ordinary instrument positions; bare-world captures alone do not
establish visibility in the actual game.

## Preview and inspect

```sh
python tools/preview_worlds.py
```

Open `build/world-preview/index.html`. The tool builds the real C++ terrain core
and writes RGB565-derived images at route 24, 44, 68 and 84 in each region, before
and after restoration. It also writes terrain route maps and isolated Foundry /
Verdant intermediate-state comparisons with the same survey/beacon lighting.
`manifest.csv` records region, position, mechanism kind/state, survey/beacon
lighting, arena bytes, scene-object bytes and the actual RGB565 FNV-1a frame hash.

These are explicit visual fixtures, not a gameplay witness. They never create a
production teleport/unlock path. The independent game tests drive the ordinary
controller and campaign through the complete journey. The route maps inspect
read-only height and material data from the same arrays used by firmware.

A new structure must be reviewed from entry, approach, interaction and departure
positions. A beautiful remote silhouette is insufficient if it masks an actual
interaction or blocks a legal lane. Always examine native-size 320x240 images;
zoomed contact sheets are convenient but cannot replace the actual pixel scale.

## Regression obligations

`tests/world_test.cpp` checks 24 fixed original RGB565 frames, ordinary
`World::tick` travel to every new anchor and off-lane keepsake, end-to-end route
bounds, genuine joined-thread versus sequential projection, guarded split-span
composition, invalid clipping calls, stationary calm invariants and exact
restoration/revisit/reversal equivalence. An isolated mechanism matrix holds
survey and beacon lighting fixed, so a changed image must come from the actual
mechanism response. It also bounds the arena, scene object
and world owner sizes. The actual game campaign tests cover input and progression.

The first authoring pass retained tall symmetric legacy-style posts at every new
site. Native captures showed those posts overpowering the distinct landforms.
That composition was rejected: the new reaches now use lower, asymmetric
consoles, more open approaches, individual skies and a lower observatory rim.
A later isolated-state review found water accents climbing adjacent post columns;
low-channel painting was restricted to ground heights. These were visual defects
found through genuine renderer output, not hypothetical concerns.

An actual Game HUD review then showed that much of the Verdant response sat
under the standing/control bars. The accepted revision lowered only that reach's
fixed horizon from row 100 to 84, reduced foreground bed growth and introduced
cool-mint interlaced ground bands. There is no dynamic pitch animation. At the
same ordinary instrument pose, the ROOT-one to ROOT-three comparison now changes
1,431 world pixels in rows 60–179, including 668 in rows 150–169. The rejected
composition and accepted matched pair are retained in the gallery's negative
evidence. These counts describe that exact captured pose, not universal visual
legibility or physical-screen acceptance.

Physical CYD frame time, heap fragmentation, DMA timing and LCD/touch appearance
remain device measurements. Native pixel parity and host timing do not establish
those properties. The complete mission qualification record identifies which
source-bound firmware, browser and physical obligations actually ran.
