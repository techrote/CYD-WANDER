# Actual gameplay gallery — Far Lanterns

These are exact 320×240 captures from the shared C++ game and renderer at
`0408f814d9823e40ca849dd20b6211284867ee43`, tree
`b5f2b0c898bf4eeff938feaf09d1159606eafa31`. They are native software frames,
not physical LCD photographs. Every pictured location and mechanism state was
reached through ordinary movement, steering, contextual controls and menus in
`tests/continuation_test.cpp`, including nontrivial save/reload. No teleportation
or assignment of progression flags is used in this witness.

[Source/input identity](source-identity.json), [selected frame manifest](selected-manifest.json)
and [actual execution log](witness.log) record the provenance. The full 78-frame
native gallery and the real WASM campaign captures are in the workflow artifacts
and final evidence bundle. The bundle also includes a 31.64-second real-time
Firefox travel clip through all four new reaches. It begins by restoring the
earned completed witness journal through the ordinary restore control, then uses
atlas choices and held W/D keys with the normal animation clock. It does not use
accelerated test ticks. The video receipt identifies source, file hashes and
measured route displacement; it is browser video, not a CYD performance test.

## Four distinct arrivals

Top row: Aether Terraces and Silent Foundry. Bottom row: Verdant Mechanism and
Far Lantern Observatory. This contact sheet only places unchanged native images
beside one another; it adds no in-world scenery.

![Four ordinary-input arrivals](four-reaches.png)

The terrains use mineral shelves and distant receivers, industrial mesas and
channels, layered gardens and root beds, and a stepped observation bowl with
meridian landmarks. Routes remain bounded trails with lateral excursions. All
large geometry is a heightfield; there are no claimed underground spaces,
arbitrary overhangs or bridges over open space.

## Instruments and persistent consequences

| Inscription comparison | Reversible flow routing |
| --- | --- |
| ![Aether receiver with chosen direction](009-instrument-choice.png) | ![Foundry intake with all three choices](033-instrument-choice.png) |

The receiver compares two authored records. The Foundry stores independent
intake/bypass settings, changes its physical channel presentation and requires
an explicit gauge test. The resonator remembers a correct note prefix after a
mistake or reload. These panels use large choices and have no timer.

The Foundry pair below has the same pose and lane. Restoring FULL intake with
DIVERT bypass fills the reservoir/cooling route. The original dry state remains
recoverable until the beacon latches the balanced result.

| Before intake restoration | After intake restoration |
| --- | --- |
| ![Foundry before flow](031-instrument-approach.png) | ![Foundry after flow](034-instrument-result.png) |

The Verdant pair shows the garden's persistent final response; the root bed
remains visible with calm motion enabled. Earlier rejected framing and the
corrective authoring studies are retained in the [authored gallery](../../continuation/gallery/README.md).

| Before the final note | After the final note |
| --- | --- |
| ![Verdant before final note](058-instrument-approach.png) | ![Verdant restored roots](061-instrument-result.png) |

## A separate ending

After all four new beacons, returning to Aether camp completes Far Lanterns.
The original ending remains recorded and both atlas pages stay open.

![The new ending](073-far-lanterns-ending.png)

## Regenerate

```sh
python tools/build.py host
build/native/continuation_test build/game-preview
python tools/gallery.py --input build/game-preview --output build/game-gallery --ordinary-input
```

The manifest's historical `rgb565_fnv64` field name denotes a custom word-wise
XOR/multiply digest, not standard byte-wise FNV-1a. PNG SHA-256 values identify
the converted files separately. Source and state identities distinguish these
ordinary-input frames from performance fixtures and route-inspector images.
