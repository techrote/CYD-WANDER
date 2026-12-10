# Authoring Rainward Commons

Rainward is a two-reach expedition organised around a shared environmental
system. It deliberately uses the existing bounded route controller and native
heightfield renderer; the game has no suspended bridges, caves, flowing-fluid
solver or volumetric canopy. The wheel is a solid stepped terrain silhouette,
not a claim of simulated mechanical rotation. Water and repair states change
actual traversal, terrain materials, gate geometry and remote access.

## Content and dependency ownership

| Source | Owns |
| --- | --- |
| `src/game/living.cpp` | Fourteen authored sites, optional classification, observation prerequisites, shared network state, repairs, independent ending and semantic validation |
| `src/game/routes.cpp` | Two eight-node/ten-edge local graphs, physical bends, junction order, named connections and gates |
| `src/game/content.cpp` | Reach identity, seed, introduction and native presentation family |
| `src/render/hidden_landscapes.h` | Reservoir/terrace recipes, water basin, terrain-preserving paths, visible machinery/repair state and two palettes |
| `src/game/game.cpp`, `src/ui/ui.cpp` | Ordinary controller, fourth atlas, local map, journal ordering, discovery/instrument cards and ending presentation |
| `src/game/save_codec.cpp` | Explicit v4 encoding, migration and deliberate v3 recovery |

The same site record supplies location, interaction text, journal entry and
optional classification. The same graph supplies steering/junction choices,
local map, distance guidance, gate validation, preserved corridors and saved
position validation. Adding a display-only road or separate UI progression flag
would break that contract.

## Shared hydrology and lasting work

The upstream source and downstream distribution are independent controls in
separate reaches. A single contact can operate either, then normal atlas travel
returns to the other camp. Their state is shared immediately and persists at
every intermediate point.

| Headgate | Distribution | Live effect | Durable effect after physical repair |
| --- | --- | --- | --- |
| HOLD | Any | Spillway exposed, supply resting | Existing repairs still carry their paths |
| MILL | RETURN | Mill crossing and remote maintenance stair open | Counterweight catch permanently opens both |
| GARDENS | TERRACES | Garden shortcut opens, beds receive water | Root wall permanently supports the steps |
| Nonzero supply | Any other route | Receiving basin fills; neither work route is supplied | Existing repairs remain unchanged |

Crown edge 2 is the reversible spillway, edge 7 the remote mill stair, edge 5 the
final high road. Willow edge 3 is the mill crossing and edge 7 the garden steps.
The source/main-bank, crest return, lower walk, repair-platform approach and
service cut remain available. Both repairs require walking to separate work
sites; neither control configuration automatically completes the task.

The catch requires the Crown pressure record and Willow bearings. The wall
requires the thirsty-bank record. These observations explain real local
conditions; they are not an arbitrary collectible set. Six optional story and
keepsake sites remain excluded from the dependency graph. The ending requires
both repaired paths and actual traversal to Rainward Lookout; optional-free
completion and either repair order are legal.

A transient powered route may close when the source changes, but the player
changes source/distribution at safe instruments, not while standing on the
remote gated edge. Permanent repairs guarantee useful return routes. Saves
retain current settings separately from repair history, so a repaired dry
valley remains valid.

## Native composition and visual feedback

Crown uses a broad retaining basin, striated mountain shoulders, a pressure
crest, low spillway and high return-road silhouette. Willow combines terraced
banks, rounded rooted crowns, a receiving basin, cool masonry and a small warm
timber wheel. Cyan water channels, neutral solid structures and planted greens
communicate state independently of hints. Opening a gate removes its raised
solid barrier; repaired paths retain that opening when water is off.

All immutable route corridors are protected before decorative landforms are
written. Dynamic gates are checked afterward across every open edge and the
full lateral range. A first composition placed the Crown spillway barrier too
close to a neighbouring all-weather bank: the centreline witness passed, but
an extreme-lateral terrain oracle caught an actual obstruction. The barrier now
sits farther along the diverging spillway. The failed log remains in evidence.

The original fourteen region recipes and palettes keep their old mapping. New
material treatment is limited to new presets. Old frame goldens and matched
predecessor rendering profiles are retained as the preservation oracle. New
views use the same 320×240 projection, existing 101376-byte arena and joined
worker lifetime; no additional full-frame buffer or hot-path allocation is added.

The preparation key retains camera x/y, eye height, heading, horizon and effective
ambient frame. An unchanged calm view can reuse the completed indexed image.
Every discovery, mechanism or routed-world mutation must invalidate that key
before changing visible cells. Scene construction and general scene projection
also invalidate it. The key is committed only after the sequential or joined
projection completes; row rendering, markers, UI and display transfer remain
ordinary per-frame work. Add a mutation to the matched invalidation witness if
you introduce another terrain-writing path.

## Validation and ordinary-control witnesses

`validateLivingContent` bounds titles, text, site/edge IDs and positions; the
shared graph validator checks bounded connected authored geometry. The following
native witnesses complement those local authoring checks:

- `living_state_test`: all nine shared control pairs, both repair orders, all
  reversals after partial/full restoration, safe paths to mandatory sites,
  ending dependencies, semantic corruption, genuine migration and exact old
  exports. State tests explicitly use Campaign's location adapter; they do not
  pretend to be user-input playthroughs.
- `living_game_test`: actual held keys and pointer hit maps complete all four
  journeys from fresh start, then complete Rainward in the opposite order from
  the genuine v3 journal. Every partial state is reopened, the high road is
  walked, optional-free completion works and old postgame access survives.
- `living_world_test`: all 72 region/control/repair combinations inspect actual
  terrain under every open edge at three lateral positions. Every edge is
  walked forward and backward. Fixed-camera pairs test serial/joined equality,
  split spans and guard words, calm stillness and regeneration.
- `stability_test`: all 16 reaches undergo 576000 ordinary fixed updates, 4800 full
  frames, 192 visits, 384 journal reloads and 576 menu/settings visits after a real
  four-journey completion. The state and route contract is checked throughout.
- `narrative_test`: every live instrument/event and 93 journal pages fit their
  native display bounds. Allocation tests exercise all 16 reaches and codecs.
- `projection_reuse_test` and `verify_projection_reuse.py`: 2,112 matched render
  fixtures compare pose, authoritative state and RGB565 output against the
  frozen uncached implementation. Cold serial/worker comparisons use separate
  worlds and assert that the joined worker actually ran. Repeated calm views
  cannot make a skipped worker look like a parallel-rendering witness.

`tools/capture_living_game.py` records actual ordinary-input native frames and
input/state receipts. `capture_living_world.py` separately records no-HUD,
identical-camera material/geometry comparisons; these are explicitly rendering
fixtures. `record_living_motion.py` records gentle traversal with hints off/on,
retaining sampled camera positions and source-pixel hashes. Video timing follows
simulation time and does not estimate ESP32 FPS.

The offline browser drives the actual compiled C++/WASM Game. The same read-only
route planner sends ordinary keys/pointers; it never writes positions, gates,
discoveries or completion. Firefox is first class. Chromium and Windows are
covered by exact-source CI where that runner is available.

## Bounded expansion rules

Keep routes monotonically increasing in world x, with bounded bends and an
explicit always-open service route to any reversible mechanism. Test both
forward and reverse arrival at every junction. Place interaction sites on an
edge that can be reached before it is needed. Keep optional objective masks
separate from mandatory mechanism prerequisites. Sample all lateral lanes,
not only a centreline, after every terrain mutation.

Use stable region/site/edge IDs once a save contract is published. Append a new
save era only when genuinely new persistent information requires it, and retain
real old-produced fixtures plus frozen old-reader compilation. All 16 region bits
are now assigned; do not silently overload one for a seventeenth reach. Check
linked flash and static DRAM in addition to object sizes and explicit heap
requests. Application partition space is not runtime RAM.
