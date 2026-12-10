# Living Landscapes 003 — qualification and delivery

**Experimental / Draft / HOLD for applicable owner physical acceptance.** This
successor adds Rainward Commons to the complete original Lantern Atlas, Far
Lanterns and Hidden Ways. It is16 authored reaches, four independently recorded
endings and93 full-collection journal pages. No physical board has been accessed,
flashed, reset, erased or accepted. New public production releases, merge and
Ready promotion are outside this candidate's disposition.

## Source identity and preservation

The authenticated predecessor is Hidden Ways PR2 / branch
`renaissance/hidden-ways-002`, commit
`6c3a013c1957daa47b718a858ca4d8a9f75ece2d`, tree
`cc00462366b02fe02903b5cac60c943941e16299`, qualified by successful run48175316137.
The isolated successor is `renaissance/living-landscapes-003`. Earlier releases,
qualified packages, authoring experiments and the original14 scenes remain in
the repository/history. The new archive manifest identifies its own exact clean
commit/tree; a predecessor success does not qualify this successor.

The first implementation checkpoint starts exact-source CI. This document's
initial local results precede final archive and hosted Windows qualification;
those later source-bound receipts must be inspected with the package/run. Do not
infer hosted success or physical acceptance from a pending job or this table.

## Implemented playable outcome

Two connected reaches share a reversible source/distribution system. A dry
spillway, mill crossing, remote maintenance stair and garden steps respond to
actual water state. Wrong receiving routes collect live water in a visible
basin. Walking to separate repair sites makes the wheel catch and root wall
permanent, in either order. Both repairs open a high return road; walking it to
Rainward Lookout completes the independent fourth ending. Six optional finds
add context without gating completion. All earlier campaigns and completed-game
access remain functional.

Native material/geometry comparisons show the same camera with different supply,
repair and dry-return states. Actual ordinary-control clips record gentle travel
with hints off/on. These are shared C++ Game/renderer outputs, not generated art,
JavaScript substitutes or physical LCD recordings.

## Executed local evidence at implementation checkpoint

| Work | Result and boundary |
| --- | --- |
| Fresh ordinary-control four-journey chain | Passed; real held keys and native pointer hit maps, no position/progression injection |
| Genuine completed-v3 upgrade | Passed; garden-first optional-free Rainward ending, partial saves/reloads, return to all four charts |
| Shared state/reversal/migration |8170 assertions and52 exact round trips; all nine water pairs, both repair orders, every reversal after partial/full repair |
| Terrain and renderer |634493 assertions without capture; all72 region/control/repair clearance states, every edge forward/reverse, same-pose serial/joined output, split spans, calm hold and regeneration |
| Original visual preservation |24 original and32 Far Lanterns golden RGB565 frames retained;44 matched profile scenes across the old14 regions have identical scene, terrain and terrain/UI hashes |
| Long ordinary-control soak |576000 fixed updates,587520 simulation ticks,9792000 simulated ms,4800 full frames,192 visits,384 reloads and576 menu/settings visits; all four endings/settings/repairs preserved |
| Narrative/layout |488 live story/event/journal layouts, all93 journal pages; new fourth atlas and ending included in24480 full/split guarded UI rows |
| Allocation |4800 full Game frames across16 reaches, including new physical route transitions, with zero C++ hot-path allocations |
| Firefox offline |Full four-journey ordinary-input completion plus genuine v2/v3 upgrades passed on a development snapshot; no HTTP requests or page errors; actual browser touch context exercised |
| CLI/protocol |All four complete record lengths, CRCs, malformed/partial/torn input and recovery;15 CLI tests passed after fixing the384-character v4 response guard |
| Linked stock target |Pinned classic ESP32 toolchain build succeeded; no physical execution |

Native and ASan/UBSan qualification run the same complete suite. Development
runs found and preserved failures rather than hiding them: an extreme-lateral
spillway obstruction, wrong reused ending artwork, stale v4 protocol guard and
a blocked benchmark fixture. A later fourth-atlas stale-selection test was added
while an older sanitizer object was running; that mixed-build run is not final
qualification. The source now normalizes the fourth atlas selection and its
native UI check passes. Final clean-source sanitizers remain a required gate.
See [preserved adverse evidence](adverse/README.md).

## Target resources and timing boundaries

The current linked development image before the final UI normalization was
570848 bytes; linked application usage570477 bytes, static DRAM25528 bytes.
The existing573440-byte image and32768-byte static-DRAM gates are retained.
The configured application partition is1310720 bytes; that is flash capacity,
not runtime RAM. Final clean ELF/image identities and exact counts are generated
by `tools/firmware_resources.py` and included in the package resource report.

The Xtensa ABI probe reports Game103360 bytes including its101376-byte arena,
World101904, Campaign184, Progress92, UiModel148, scene object88, two DMA
strips10240, requested worker stack4096, payload176, journal192 and static
parser200. Game grows16 bytes over the retained Hidden Ways target layout; the
arena, scene object, DMA buffers and task stack are unchanged. Save/load adapter
local arrays total560 bytes before nested codecs/compiler spills. Framework,
NVS, driver, scheduler and allocator overhead are not inferred from these values.

The52-scene host profile separates world tick, projection, terrain rows, UI and
serial strip CPU without an LCD.44 predecessor scenes match exact pixels; the
new eight cover both Rainward scenes/states/poses. Host scheduling is noisy and
no ESP32 FPS or speed improvement is claimed. Moving-tick displacement is
recorded, and blocked fixtures are rejected before accepting a measurement.

Gentle native recordings sample actual Game output every34ms of simulation.
Crown's hints-off sequence has41 identical adjacent moving frames among308
samples; Willow has31 among472. Their camera poses still advance through
ordinary fixed-point movement. This exposes low-resolution temporal stepping
for owner review rather than treating unchanged pixels as faster rendering.
Physical presentation intervals, input latency, runtime heap margins and low
speed touch feel remain unmeasured.

## Download and reproduce

The exact-source Actions lanes build native/sanitized checks, Linux Firefox and
Chromium, extracted Windows Firefox and Chromium, stock firmware, and verified
archives. The parent publication records the Draft PR and successful run/artifact
links. Until those receipts exist, this is an implementation checkpoint, not a
hosted-qualified or physically accepted package.

The browser archive contains the cumulative embedded C++/WASM game,
`000PLAY.bat`, full controls, four-era journal transfer, an explicitly labelled
ordinary-input v3 evaluation journal and this documentation. The firmware archive
contains all compatible boot/application components, ELF, source archive,
complete reconstruction patch from6c3, build receipt, resource report, checksums
and owner procedures. `manifest.json`, `SHA256SUMS`, `verify.py` and independent
archive inspection bind exact inventories and outputs. [Evaluation instructions](EVALUATE-RAINWARD.md)
make the new expedition accessible without replaying the predecessor or silently
replacing a user's journal.

Key local commands are `python tools/build.py host`, the same with `--sanitize`,
all three frozen-reader scripts, `python tests/serial_dispatch_test.py`,
`python tests/journal_transfer_cli_test.py`, and the pinned `pio run -e cyd`.
Browser build uses Emscripten3.1.74; `tools/test_browser.py --browser firefox
--campaign` drives all four journeys. Use `capture_living_game.py`,
`capture_living_world.py` and `record_living_motion.py` for distinct source-bound
input, rendering and motion evidence. Every device action requires separate
owner authorization; [the physical matrix](PHYSICAL-TESTS.md) is explicitly unrun.
