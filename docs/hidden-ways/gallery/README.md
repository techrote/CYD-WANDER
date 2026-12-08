# The Hidden Ways — terrain authoring study

These images are genuine **320×240 shared C++ terrain frames**, captured with
explicit renderer fixture state. They show authored route composition and
before/after geometry; they are not ordinary-input playthrough witnesses. The
separate cumulative gameplay gallery includes the real Game HUD and inputs.

![Four individually authored reaches](hidden-ways.png)

From top left: Broken Meridian, Copperglass Delta, Ashen Signal Works and the
Last Crossing. All four views are at the upper branch and its native scale.
The mineral ridge, broad delta, roofless works and open high basin have different
silhouettes and palettes. New geometry is a solid heightfield throughout.

## Gates and safe route changes

![Matched closed and opened route views](hidden-gates.png)

Each pair has an identical fork camera. The left view is waiting; the right
has the relevant persistent restoration state. Closed central routes have an
actual raised terrain barrier. Open ones lower to a solid walkable surface,
with low paired route marks. The last reach's central road is always available;
its final crossing gate is farther ahead and opens only at the wayhouse.

## Authoritative maps and records

| Reach | Waiting map | Open map | Editable inspection |
| --- | --- | --- | --- |
| Meridian | [Map](meridian-map-waiting.png) | [Map](meridian-map-open.png) | [Nodes, edges, sites](meridian-graph.tsv) |
| Delta | [Map](delta-map-waiting.png) | [Map](delta-map-open.png) | [Nodes, edges, sites](delta-graph.tsv) |
| Works | [Map](works-map-waiting.png) | [Map](works-map-open.png) | [Nodes, edges, sites](works-graph.tsv) |
| Crossing | [Map](crossing-map-waiting.png) | [Map](crossing-map-open.png) | [Nodes, edges, sites](crossing-graph.tsv) |

The maps inspect actual terrain data and graph routes. Solid pale lines are
open, dashed orange closed, gold sites required, and mint sites optional. A
white square is a graph node. The compact 128×128 maps can be enlarged with
nearest-neighbour scaling; their topology does not invent unrestricted paths.

[The complete manifest](hidden-manifest.csv) records all 83 authored fixture
frames and their source-level pose/state identity. This selected checked-in
study includes entry, fork, upper branch and join poses plus matched gates.
Regenerate every frame and the browsable inspector with:

```sh
python tools/preview_worlds.py --hidden-only
```

## Actual findings and limits

The first fork view exposed how strongly a raised central gate fills the lower
world area. Actual ordinary-input HUD review confirmed that its top remains
visible above the normal controls. This is an intended closed route, not a
collision proxy hidden inside an otherwise open road. The [gameplay gallery](../gameplay/README.md)
retains its actual HUD, physical route witnesses and the separate matched
[Meridian sightline correction](../review/README.md).

These maps and fixture captures were regenerated after the final Works and
Crossing node adjustment to x54/x72, which lengthens their final descent and
reduces per-step heading change. The source receipt identifies the exact terrain
capture snapshot; it is not a claim about a later cumulative release head.

A generic restored-view assertion at every upper-branch camera was too broad:
a changed gate can lie behind that camera. Matched before/after gate comparisons
therefore use the fork, where the affected geometry is in view. This correction
does not relax the separate exhaustive open-route clearance or replay tests.
The gallery retains all upper-branch state captures in its reproducible output
so invisible responses can be assessed at their actual viewpoint.

The first gallery conversion removed PPM intermediates before its contact-sheet
helper read them, causing a `FileNotFoundError`. Cleanup now occurs after contact
creation, and the whole authoring command was rerun successfully. No game frame
or test was replaced by a fabricated image.

An independent state review found that the Works' numeric default MID setting
was enough to light a terrain wire before its relay had been inspected. That
presentation contradicted the authoritative dark-window feedback. The visual
state now carries each relay's configured flag, and terrain glow requires it.
A dedicated raster-state test exercises dark → first link → wrong outgoing
setting → both links → reset. The waiting Works views were regenerated.

Instrument bodies were also shortened to the actual three-line panel limit;
record/dialogue text retains its separate, larger layout. A compile-time bound
now distinguishes those two uses.
