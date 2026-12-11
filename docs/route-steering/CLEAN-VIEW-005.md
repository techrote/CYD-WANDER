# WANDER Free Walk 005 · clean view

Experimental COM14 continuation of [Free Walk 004](FREE-WALK-004.md).
Build `pio run -e cyd-free-walk`. The stock profile and the authored worlds
are not changed.

- In exploration, tap physical **BOOT** to hide all HUD, touch buttons,
  compass and markers. Tap it again to restore controls. Neither press
  enters a menu or clears a latched WALK. A lifted/reapplied touch is needed
  after crossing the UI boundary, preventing stale input.
- When hidden, hold and drag anywhere to drive/look. With no drag, tap
  near a site to inspect and get a brief notification. Entries still go
  to the journal; autosave won't replace the discovery message. To use
  an instrument panel, bring the controls back. No invisible menu hitboxes.
- The visible Free Walk UI uses a 16 px title/goal strip and 25 px footer,
  with no standing compass or large objective overlay. Near-site prompts
  still name the available action. Direction uses camera-relative vectors,
  with a symmetric rear cone reporting SITE BEHIND rather than unstable
  left/right near 180°. Distance includes lateral separation.
- Original-reach pace rises from 10/16/23 to 16/24/34 Q8 units per tick.
  The normal pace is 50% higher. Survey approach still slows a latched walk.
- The rendered eye lowers by up to 14 terrain height units, limited by
  local clearance. Markers and occlusion use that same eye. Collision and
  authored geometry still use the earlier simulation eye. No save changes
  relative to 004; keep the previous binary and journal for rollback.

Host witness compares clean display rows against terrain-only rows,
verifies notice appearance/expiry and a second BOOT restores touch controls,
checks both rear offsets and the lateral directions, and keeps the full turn,
U-turn, journal, 3/3 survey and beacon checks. Actual on-board feel and moving
frame cadence are separate from this verification.
