# Free Walk 004 · Roofed Atlas controls on the original reaches

Experimental classic-CYD profile: `cyd-free-walk`. No main merge. Regular `cyd`
retains its existing controls. Visual reference (kept read only): [Roofed Atlas
Session](https://github.com/techrote/CYD-WANDERER/blob/175fc307f129c066dd4a750c3d0d962f9d500a89/experiments/voxel-frontiers-003/cavern/session.hpp)
and the same commit's `Cavern::tick`. The terrain renderer, seeded worlds and
campaign remain WANDER's. This is planar yaw/drive, not a port of the 3D cavern.

- Hold the world, drag left/right, and hold the offset to keep turning. Release
  to keep your new facing. Full circles and real U-turns are possible.
- From the same touch anchor, pull up to drive forward or down to back up. Release
  to ease to a stop, unless the independent footer WALK button is latched. STOP
  is explicit. A tap or short swipe in the world cannot operate either button.
- Survey explicitly with the named middle footer. The original reaches accept a
  four-unit approach radius instead of the old two-unit coordinate window.
  Latched walking slows near unread survey sites, but manual throttle remains
  available. Survey sites still require inspection; optional keepsakes and
  beacon progression are unchanged.
- Movement uses heading in world x/y, with terrain radius probes and wall
  sliding. Authored reach ends remain bounded. The original six reaches have
  a widened 24-unit envelope around the old route centre, not unlimited map
  roam. Far, Hidden and Living retain their previous route/graph behavior.
- Import existing journals normally. The opt-in profile writes exact widened
  x/lane within v4; stock firmware rejects an out-of-old-lane v4 pose. Keep the
  prior firmware and a verified pre-trial export together for rollback. Older
  export formats clamp wide positions to their original envelope; discovery
  state is not changed by the free movement itself. Facing remains transient.

Host witness exercises 360° yaw, a physical U-turn, off-old-lane travel,
swipe/latch separation, three surveys, beacon and wide journal round-trip.
Physical touch feel, moving LCD cadence, and full six-reach hands-on traversal
are separate acceptance checks. The default profile does not opt in.
