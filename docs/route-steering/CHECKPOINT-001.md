# Living 004 retained-route steering: checkpoint 001

Control: a290b78f8fd3a9e03188447d1f00f34af3080a7e. Research branch
dot/living-free-steering. No renderer, maps, art, journal protocol or default
cyd build mode changed. No target build, physical FPS, upload or touch
acceptance is asserted here.

## What this is, and what it is not

Living uses a longitudinal route coordinate, a bounded lateral offset and
(on Hidden Ways and Rainward) an edge in an authored fork/gate graph.
Camera projection can display other headings, but the exploration state,
collision transitions and save/reload still live in those corridors. An
unbounded 90-degree world turn with persistent travel would need a genuine
two-dimensional walkable-space model and a new mapping onto progress. It
would be misleading to fake it with camera yaw.

This is the smaller, actual movement option: an opt-in route-relative
course. Horizontal world drag changes the retained heading offset (about
±35° on earlier regions and ±26° on graphed reaches). The heading no
longer recentres on release; the camera still follows the route tangent
around curves. Signed travel now splits into longitudinal and lateral
components using the same course, and biased headings can select a fork
after the finger lifts. Normal wall/edge/gate rejection remains in charge.
At a lateral limit the player remains in the corridor; no free sideways
travel or arbitrary facing is promised.

The middle of the world view toggles latched travel/STOP. The existing
reverse control selects the signed direction (while moving, it reverses
the latch); the direction persists until the next toggle or scene reset.
UI controls retain first ownership over the gesture. Menu/region changes
stop walking and fence queued touch. Save format is unchanged: position
and route restore; transient facing and walking latch are intentionally
not stored and are reset by reload. Default input remains hold-and-recentre.

## Host evidence
The full native suite also passed: 25 test executables and 24 previews,
including original RGB565 goldens and legacy journal migration.

    g++ -std=c++17 -O2 -Iinclude tests/route_steering_test.cpp src/game/*.cpp       src/render/*.cpp src/display/*.cpp src/ui/*.cpp -o /tmp/route-steering-test
    /tmp/route-steering-test

The real controller held a 6,400-unit angle when stationary (full turn
65,536); forward movement after release was +325 longitudinal / +225
lateral in Q8, reverse moved -130 / -90, and STOP did not move. At the
selected graph fork, opposite retained headings picked edges 1 and 2
without an active drag; masking edge 2 blocked it. The witness exercised
a menu fence, exact payload round-trip, restored location and intentionally
cleared walking and heading after load. It exercised inputs in software,
not a physical screen. There is no 90-degree course pass.

## Next

Build the explicit cyd-route-steering PlatformIO environment (the default
cyd profile is not this experiment). Authenticate the firmware and retain
Living 004 rollback before any bench plan. Compare the actual Rainward
forks, junction approaches, reverse after a retained turn, STOP and resume,
touch sensitivity/left-handed mapping, input and save fences and frame pacing.
Use a designated test board only after the current Living save/restart
qualification is complete; never use a successful host probe as admission.
