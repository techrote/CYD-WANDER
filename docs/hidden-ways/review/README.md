# Meridian first-fork sightline correction

The same ordinary single-contact route reached both frames below. This is an
actual Game HUD comparison, not a renderer camera fixture. Both runs use region
10, edge 1, world x 10,496 Q8 and world lane −1,048 Q8, immediately after the
upper fork. The source and PNG hashes are in
[sightline-comparison.json](sightline-comparison.json).

| Before | After |
| --- | --- |
| ![Original mineral shoulder](meridian-fork-before.png) | ![Tapered mineral shoulder](meridian-fork-after.png) |

The original ridge occupied most of the view and could be read as a blocked
path, although the controller's route was clear. Tapering mineral relief from
four to ten cells away from the immutable graph exposes the horizon and
reduces that apparent obstruction. The four-cell protected corridor, gates,
route choices and all ten legacy terrain recipes remain unchanged.

The after frame is retained in the complete ordinary-input gallery. The two
fresh three-journey chains still passed 213,053 assertions. Exhaustive open-route
clearance, gentle forward/reverse travel and independent legacy pixels also
passed after the correction. This visual review does not establish physical
LCD appearance or resistive-touch accuracy.
