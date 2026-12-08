# CYD-WANDER engineering

This repository is a complete classic-CYD exploration game. Read README.md,
docs/PROVENANCE.md and docs/QUALIFICATION.md before changing its runtime.

- Preserve the playable six-region campaign, ending, postgame, journal and save compatibility.
- The browser and ESP32 must compile the same C++ game, UI, world and save codecs.
- Target the classic ESP32-2432S028R, ILI9341, 4 MB flash, no PSRAM. Do not introduce a framebuffer-sized RGB565 allocation on the device.
- The native VISI0NS terrain/display lineage is deliberate. Keep attribution and distinguish changes from preserved donor components.
- One controller owns simulation. Projection workers join synchronously; display DMA buffers remain borrowed until the sink releases them. Do not mutate the game from a service hook.
- No allocation is allowed in tick, projection, overlay or row rendering. Keep all route coordinates, input queues and stored state bounded.
- Save decoding must be atomic and validate semantic invariants as well as checksums. Preserve the older valid journal slot on a failed write.
- Menus stop movement; input needs a valid physical release after transitions. Preserve calm motion, accessible settings and contextual controls.
- Run meaningful gameplay/input/save/render tests, a target compile, and browser checks for changes affecting those areas. Do not claim physical qualification from compilation or host screenshots.
- Retain negative results and source-bound delivery receipts. Never flash a board without explicit owner authorization and verified board/port identity.
