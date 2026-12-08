# The Hidden Ways: routes, landscape and environmental records

The third expedition appends regions **10–13**. The original six and the four
Far Lanterns reaches retain their IDs, terrain, seeds, paths and content. The
new expedition has four individually authored landscapes. Two middle reaches
can be restored in either order before the final crossing; neither earlier
ending is replaced. Optional archaeology and keepsakes never gate completion.

## Source authority

| Source | Responsibility |
| --- | --- |
| `src/game/routes.cpp` and `include/wander/routes.h` | Immutable nodes, edges, gate identities, continuous Q8 curves, physical branch selection and route signs |
| `src/game/hidden_content.cpp` | Site IDs, names, useful clues, optional records, keepsakes, edge-local anchors and narrative bounds |
| `src/game/hidden.cpp` | Persistent mechanism transitions, prerequisites, refusal feedback, unlocks, objective selection and semantic validation |
| `src/game/content.cpp` | Appended atlas entries, reach introductions, identities, palettes and seeds; old rows remain intact |
| `src/render/hidden_landscapes.h` | Four new terrain recipes, protected graph corridors, low instrument geometry, material responses, palettes and skies |
| `src/render/world.cpp` | Shared projection, graph-camera adapter and bounded state-to-terrain updates |

The renderer consumes authoritative gate masks and mechanism state. It cannot
award completion, open a route in the campaign or modify a save. The terrain is
one solid height per map cell: the Delta crossing is a solid causeway; industrial
shells and the wayhouse are roofless walls. There are no suspended surfaces,
underground passages or fluid simulation.

## Campaign and route design

```mermaid
flowchart TD
    Far["Far Lanterns ending"] --> Start["Connect Broken Meridian"]
    Start --> Water["Restore Copperglass Delta"]
    Start --> Signal["Restore Ashen Signal Works"]
    Water --> Final["Last Crossing: both repairs required"]
    Signal --> Final
    Final --> End["Third ending and continued travel"]
```

The two middle repairs can be completed in either order. The graph's join means
both are required; it does not repeat either repair. Optional spur discoveries
do not add a prerequisite. Earlier endings remain recorded throughout.

| Reach | Composition | Local exploration | Required work |
| --- | --- | --- | --- |
| Broken Meridian | Broad displaced mineral ridges and a fallen measuring scale, with an open blue-grey survey valley | Upper and lower bearings give the same useful information from different routes; an omitted ledger spur is optional | Inspect either bearing and connect the junction receiver |
| Copperglass Delta | Broad water basin, stepped banks, retaining reservoir and a low industrial shore | The long embankment and basin inspection route remain available; routing water opens a shorter solid causeway | Inspect the gauge, route water safely, then latch the dry crossing |
| Ashen Signal Works | Low ash yards, broad roofless shells and an asymmetric distant signal stack | The cross-yard connector joins upper relay and lower exit relay without retracing the approach; a shift-history spur is optional | Connect both independent relays and test the whole line |
| The Last Crossing | A quiet high basin, low outer rim, roofless wayhouse and a star field | The register terrace and workers' walk form a circuit; the final road is visibly closed until its dial accepts both assurances | Read the freight record, combine water and signal, then walk through and finish at the far side |

Every graph currently has seven nodes. Meridian and Delta have eight edges;
Works and Crossing have nine, including a cross-yard connecting path. Edge 6 is
an optional dead-end spur which can be reversed out of normally. Each reach has
one optional record and one optional keepsake on that spur. The upper and lower
branches rejoin. An open central shortcut is a real new connection, not a region
selection disguised as a path.

Edges use monotonically increasing world x, with Q8 centreline y and bounded
edge-local lateral movement. Shared endpoints have the same position and a
horizontal endpoint tangent. Physical left/right input chooses the branch on
that side; centre continues into an available central route. Reverse travel
uses the same endpoints and connectivity. The route contract, not the terrain
palette, decides whether a closed edge can be entered.

The two required circuits use an additional upper-to-lower connector. Works
places its exit relay at edge 4, x82 and return board at edge 5, x98. Crossing
places its dial at edge 4, x82 and the final interaction at edge 5, x102. This
avoids a mandatory return over the same lower segment to reach a second device.
The old route-end constant remains 98 for old reaches; new graphs own their
separate end at x104.

## Landscape and state rules

New terrain is generated into the existing **101,376-byte arena**. There is no
additional map or device RGB565 framebuffer. All edges, including closed ones,
receive a protected low corridor wide enough for every admitted lateral pose.
The gate then places a solid raised crossbar over the closed route and lowers
that same terrain when it opens. Paired ground marks distinguish path edges by
shape as well as colour. Required clues and site lamps remain present when
optional HUD guidance is disabled.

The bounded visual-state encoding is shared with `hiddenVisualState`:

| Reach | Low bits | Bit 4 |
| --- | --- | --- |
| Meridian | Receiver setting: CROSS / THROUGH / RETURN | Receiver completion retained |
| Delta | Sluice setting: BASIN / CHANNEL / RELEASE | Safe crossing latched |
| Works | Near setting in bits 0–1, far setting in bits 2–3; bits 5/6 confirm the respective relay was actually configured | Whole line tested successfully |
| Crossing | Dial setting: WATER / SIGNAL / BOTH | Final road opened |

`hiddenOpenEdges` independently supplies the exact gate mask. A latched Delta
causeway stays dry and open when other water settings are revisited; a restored
Works service road remains available after a relay reset. Channel glow may
therefore change while the safe road remains open. These are deliberately
different pieces of state. Repainting cannot accidentally close the route or
leave stale gate height behind.

Unchanged state returns before terrain updates. Works signal lines remain dark until a player has actually configured the near
relay, even though its default numeric setting equals MID. The outgoing line
also requires a configured far relay set to HOME. The renderer uses the same
inspection bits as the mechanism feedback.

Changed state repaints bounded
route accents, site lamps, gate columns and a few authored reservoir/furnace
cells. It does not regenerate the landscape during ordinary simulation ticks.
The new palettes and sky functions are isolated from the ten retained worlds.
All four skies are stationary; persistent state cues are not ambient animation.

## Read-only authoring inspector

```sh
python tools/preview_worlds.py --hidden-only
```

Open `build/world-preview/hidden-index.html`. The tool compiles the real shared
C++ core and writes **83 native-size terrain frames**, eight terrain/route maps,
a CSV with exact pose/gate/state/arena/hash identity, a source/output SHA-256
receipt with clean/dirty status, and four editable TSV
inspections of nodes, edge names, gates and site text. Each map comes directly
from the current height/material arrays and the authoritative graph. Dashed
orange routes are closed; solid pale routes are open. Gold site marks identify
required interactions, mint optional ones, and white squares graph nodes.

Omit `--hidden-only` to retain the previous ten-world authoring output as well.
The tool converts actual RGB565-derived PPM output to lossless PNG, makes its
contact sheets, and then removes only those intermediate PPMs. No run-time asset
download or external image generator is used.

These are explicit renderer fixtures. They do not establish a playthrough or
physical LCD appearance, and do not replace the separate actual-game HUD/input
gallery. Use entry, fork, approach, junction and return poses at **320×240**,
then repeat relevant poses through ordinary Game input with its real controls.

The complete three-journey input witness has its own reproducible gallery:

```sh
python tools/capture_hidden_game.py
```

This compiles and executes `tests/hidden_game_test.cpp`, converts the actual HUD
frames, and retains the input log, graph-step trace, full capture manifest and
SHA-256 source/output receipt in `build/hidden-game-gallery`. It never writes a
position or progression flag into the witness. Its two fresh chains exercise
opposite middle-reach orders and optional-free/all-discoveries completion. The
receipt rejects a source change during capture; it records the exact commit,
tree, clean/dirty status, compiled-file hashes and executable identity. The
authoring fixture gallery and this ordinary-input gallery remain distinct.

## Validation and preservation

`tests/hidden_world_test.cpp` checks graph/content validity, every open edge and
all three admitted lateral extremes across every bounded mechanism setting and
latched/unlatched state. It inspects the actual mutated terrain for clearance.
It also walks every edge forward and backward at gentle speed, tests joined
worker versus sequential pixels, guarded split spans, stationary calm frames,
revisit equivalence and exact reversal of gate/material state.

The test retains **32 independent Far Lantern RGB565 hashes** copied from the
qualified predecessor's checked-in `world-manifest.csv`, at four poses before
and after restoration. The existing world test retains **24 original RGB565
goldens**. These 56 references are independent of the new implementation and
must not be regenerated to hide a regression. The initial new-world review ran
both suites successfully; final exact-source qualification belongs to the
cumulative mission report.

New names fit 24 characters, record prose fits 180 and instrument bodies fit
125, enforced at compile time. The instrument panel has only three body lines;
longer archaeological records use the separate dialogue/journal layout.
The content validator checks graph-bound positions, site identity, one optional
keepsake per reach and each immutable table's bounds. Save semantics and complete
ordinary-input campaign witnesses are owned by the campaign qualification lane.

Physical LCD contrast, resistive touch, actual frame times, heap/stack headroom
and power-loss recovery remain separate owner-board measurements. A host frame,
clearance proof or target compile does not establish them.
