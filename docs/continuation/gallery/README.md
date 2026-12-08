# Far Lantern: authored terrain and restoration gallery

These are actual RGB565-derived native renders of the shared C++ core. The
terrain source is commit `25ed17671d602185a53d17ac6c010a85922e70c4`, tree
`f584d0dc2fb831729a94bc90ddad6e0c12ed7572`. This development gallery is evidence
of composition and state presentation; the parent qualification record names
the final integrated firmware/browser candidate and its separate checks.

Open [index.html](index.html) for the local gallery. Nothing is loaded from the
network. [world-provenance.json](world-provenance.json) records the compiler,
flags, source hashes, reference quality and memory figures.

## Four authored places

![Four actual new terrain compositions](continuation.png)

Clockwise from the upper left: Aether Terraces, Silent Foundry, Far Lantern
Observatory, Verdant Mechanism. The images use explicit route-44 camera fixtures.

| Reach | Authored physical structure | Persistent response |
| --- | --- | --- |
| Aether Terraces | Wide mineral shelves, a deliberate open sightline and asymmetric distant pylons | Ground signal traces and the distant receiver answer an agreed bearing |
| Silent Foundry | Separate industrial mesas, retaining walls, a holding reservoir, cooling runs and a distant kiln | Intake fills the supply/reservoir; DIVERT completes the cooling run; the explicit successful gauge test lights the kiln |
| Verdant Mechanism | Broad solid rooted crowns, low terraces and three waiting garden beds | Each remembered note activates a separate root branch and an interlaced ground-garden band |
| Far Lantern Observatory | A low breached crater rim, open night panorama, meridian stones and a concave stepped observing bowl | The homeward trace and the top of the bowl rim answer in gold |

All of these forms are solid heightfield columns. There are no represented
overhangs, underground voids, suspended dishes or bridges over empty space.
Travel remains bounded to the established trail and its side lanes. Distant
traces beyond the final beacon are scenic continuations of the network.

## Restoration and intermediate states

![Fixed-position waiting and restored comparisons](restoration.png)

Each row is one reach at route 68: waiting on the left, fully restored visual
state on the right. These fixtures change survey/beacon lighting as well as the
mechanism; they are useful for overall composition, not for isolating causes.

![Isolated hydraulic and resonance states](intermediate-states.png)

Here survey lighting stays at mask 3, with beacon/relic lighting off. The upper
row shows Foundry states CLOSED/HOLD, FULL/HOLD, FULL/DIVERT at route 40. The
lower row shows Verdant correct prefixes zero, one and three at route 75.
These deliberately isolated render fixtures are not a claim that every
combination is an importable campaign save. The ordinary game witness below
uses only valid transitions.

The full [world manifest](world-manifest.csv) includes all 87 generated frames,
their camera coordinates, exact mechanism and lighting states, arena usage and
RGB565 FNV-1a hashes. Selected PNGs are retained here; regenerate the full atlas
with `python tools/preview_worlds.py`.

## Ordinary-input HUD check and retained negative result

The first garden response was too low in the actual game. The standing and
control bars covered most of the roots, while a nearby post dominated the view.
Bare terrain images had concealed this composition defect.

| Rejected fixed horizon 100 | Accepted fixed horizon 84 |
| --- | --- |
| ![Rejected garden with one note](verdant-rejected-root-one.png) | ![Accepted garden with one note](verdant-accepted-root-one.png) |
| ![Rejected garden with three notes](verdant-rejected-root-three.png) | ![Accepted garden with three notes](verdant-accepted-root-three.png) |

Both columns are matched ordinary-game poses at Q8 position `(19056,-28)`.
Within each column, the top image has ROOT remembered and the bottom has the
complete ROOT, SKY, RAIN sequence. The accepted composition changes only the
Verdant fixed horizon and root accent palette relative to the rejected world
checkpoint. It adds no camera animation or taller structures.

| Changed world pixels, zero-based row range | Rejected | Accepted |
| --- | ---: | ---: |
| 60–179, above the standing bar | 465 | 1,431 |
| 150–169 | 0 | 668 |
| 170–179 | 367 | 665 |

Counts describe this exact captured pose, not universal legibility or physical
LCD acceptance. The pixel calculation and exact game states are retained in
[hud-difference-counts.json](hud-difference-counts.json) and
[hud-manifest.json](hud-manifest.json).

The rejected world is commit `7ccb071e2b4980050c52f23b67cf4069bf66158a`, blob
`6ce8e3ba265120d6644d4dfe35f828e4522b17d1`; the accepted world is commit
`25ed17671d602185a53d17ac6c010a85922e70c4`, blob
`649d5b109fd00871d18526e40294343c19ece485`. Each was compiled against the same
immutable development snapshot of the remaining shared Game/UI inputs. Both
ordinary-input witnesses passed 109,139 checks, including both original and
continuation branch orders, optional-free completion, keepsakes, interruption,
save/reload, reversible hydraulic actions and postgame. This comparison is
explicitly a development snapshot, not clean-source release qualification.

[hud-source-inputs.json](hud-source-inputs.json) lists every snapshot input hash.
The small [replay source archive](hud-comparison-inputs.zip) preserves those exact
inputs and a `replay.py` command, including the rejected world source. This is a
native comparison fixture archive, not either of the downloadable game packages.
The parent reruns final game captures against the final integrated clean source.

## Route inspection and regression evidence

| Aether | Foundry | Verdant | Observatory |
| --- | --- | --- | --- |
| ![Aether route](aether-route.png) | ![Foundry route](foundry-route.png) | ![Verdant route](verdant-route.png) | ![Observatory route](observatory-route.png) |

These maps inspect the real height/material arrays. Yellow anchors are required
sites, mint is the optional keepsake, white is the beacon, and the shaded band is
the legal movement lane. They do not advertise unrestricted free roaming.

The final world suite passes 44,620 checks in both the native build and
ASan/UBSan build, retaining all 24 exact original RGB565 golden views. It checks
ordinary terrain movement to every new site, lane boundaries, real joined-thread
projection parity, guard words, split spans, calm stationary views and isolated
mechanism revisit/reversal. Leak detection was disabled; this is not
LeakSanitizer coverage. [world-sanitizer.log](world-sanitizer.log) retains the run
result. Physical frame time, DMA lifetime, free heap and touch behavior remain
separate board measurements.

The earlier tall symmetric instrument framing and water painted up adjacent
posts were also rejected during visual review. The accepted terrain uses lower,
asymmetric instruments, ground-height filtering for flow/root accents and a
lower, open Observatory rim. All six original terrain recipes and pixel goldens
retain their previous meaning.

File checksums are listed in [SHA256SUMS](SHA256SUMS).
