# The Hidden Ways — actual native gameplay review

These are **186 actual 320×240 Game frames**, including **106 from the new
expedition**. The witness starts fresh, finishes the original journey and Far
Lanterns, and enters The Hidden Ways through normal controls. It then repeats
all three journeys in the other middle-reach order without the optional finds.
No position, unlock, discovery or mechanism flag is assigned by this witness.

The retained captures and 10,711-step graph input trace belong to the first,
all-discoveries chain. Both chains execute and contribute to the test result.
The read-only route planner supplies normal held keys; dedicated fork/return
steps exercise one pointer contact. Saved interruptions use the production
save/restore API. This is native software evidence, not a physical board test
or a real-browser qualification.

![The four new reaches with the actual HUD](hidden-reaches.png)

## Identity and reproduction

The capture snapshot is clean commit
`7ca6450e84358a15e97ac94415ae942602840cdc`, tree
`023f96984bec720e87ffa1bfee52c890ca41b16b`. Its source, compiler, executable and
output hashes are recorded in [source-receipt.json](source-receipt.json).
The local specialist commit is an evidence identity; the cumulative candidate
will have its own identity and must be qualified separately.

- [Browse all native frames](index.html).
- [Capture positions, route edges, gate masks and mechanism state](manifest.csv).
- [Actual graph-driver inputs and resulting poses](graph-driver-key-input.csv).
- [Executed test log](input.log).

Reproduce from a stable source snapshot with:

```sh
python tools/capture_hidden_game.py
```

The runner compiles the shared core, executes the ordinary-input witness and
creates the gallery plus its receipt. It rejects a source change during the
run. The source receipt distinguishes this input witness from the separate
explicit terrain fixtures in the authoring gallery.

## What the review established

![Authoritative map, opened causeway, connector and touch-selected fork](hidden-route-witnesses.png)

The local map uses actual nodes and gated edges. The Delta causeway is a solid
surface that becomes traversable when the sluice routes water safely. Its
latched completion leaves the route usable after later changes. The Works'
cross-yard path connects the two relays without making the player repeat its
lower approach. Physical steering can select the upper Meridian fork and
reverse back to camp.

The unmodified Meridian fork was visually cramped: a nearby ridge read as a
wall beside the clear lane. The [matched before/after review](../review/README.md)
retains that adverse frame. A new-reach-only shoulder taper improves the
sightline, with no change to graph connectivity, lateral bounds or gate rules.

![Mechanism clues and feedback at native size](hidden-mechanisms.png)

The receiver, sluice, relay and final dial bodies fit their actual three-line
panels. Wrong choices produce visible feedback without losing the required
route. The relay windows distinguish an inspected first link from a missing
outgoing link; numeric defaults no longer illuminate an uninspected relay.
The ground channels and route markers remain present with guidance disabled,
and calm mode preserves the mechanism cues.

Optional spur records describe the workers who maintained the roads, while
each reach's keepsake remains separate from its completion. Both alternatives
at the Meridian provide a usable bearing. The culminating dial combines the
safe water route and an answering signal; completion occurs after walking
through the opened crossing rather than returning to another beacon.

![The third ending reached through ordinary input](172-hidden-ending.png)

The ending text and continued-travel control fit the native screen. The input
witness then revisits earlier reaches and their journal entries. All three
journeys remain available.

## Executed scope and limits

The recorded run passed **213,053 assertions**. It exercised both middle-reach
orders, optional-free and all-discoveries completion, incorrect settings,
spurs, reconnections, shortcuts, interruptions, hints off, calm mode and all
three endings. Across 17,139 graph movement updates, the measured largest
Manhattan position step was 123 Q8 units and heading step was 652 turn units.
These are simulation-step bounds, not displayed frame-rate measurements.

The same terrain correction passed 682,573 hidden-world checks and the retained
44,620-check world suite, including 24 original and 32 independent Far Lanterns
RGB565 references. Logs live in [the evidence directory](../evidence/).
Final cumulative sanitizers, browsers, firmware packages, exact-head CI and
physical acceptance remain separate gates.
