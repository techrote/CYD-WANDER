# Living Landscapes — preparation, movement and target resources

## What changed

The native renderer now reuses its existing 76,800-byte indexed image when the
calm camera and visible world state are unchanged. It previously cleared and
projected that image again for every presentation, including stationary
observation and unchanged discovery cards. The change adds a 24-byte key to the
small scene object. It adds no image buffer, terrain allocation or task stack.

The key covers full fixed-point camera x/y, eye height, heading, horizon and the
effective ambient frame. Discovery, material, mechanism and network changes
invalidate it. Scene construction and other projection paths invalidate it too.
A key becomes valid only after the projection's synchronous worker barrier has
returned. The display rows, contextual markers, current HUD and SPI transfer
remain separate work. Simulation continues on its existing fixed step.

This is an improvement in repeated stationary preparation. Moving and turning
still require new projection. Reusing an unchanged image does not establish
faster terrain traversal, an ESP32 frame rate or a physical input latency gain.

## Matched-source invalidation experiment

`tools/verify_projection_reuse.py` reconstructs the unchanged portable renderer
from commit `73679ab249cd36517c6f86b8429fa54231b96c3e`, tree
`09664f7ccede22b0c9ac8791eacd8821df51d6ea`, and builds it with the exact same
fixture harness as the candidate. It compares every pose, authoritative world
hash and RGB565 image hash. Neither fixture writes campaign progression; these
are explicit rendering studies. Ordinary-control game captures qualify the
separate gameplay path.

The initial retained experiment compared **2,112 frames across all 16 reaches
with zero mismatches**. Its job counters distinguish omitted preparation from
ordinary rendering work:

| Work population | Frames | Uncached projection jobs | Reuse candidate jobs |
| --- | ---: | ---: | ---: |
| Initial views | 16 | 16 | 16 |
| Repeated calm views | 192 | 192 | 0 |
| Forward motion | 512 | 512 | 512 |
| Steering while stationary | 384 | 384 | 384 |
| Animated ambient frames | 192 | 192 | 192 |
| Reverse motion | 256 | 256 | 256 |
| Discovery changes | 80 | 80 | 80 |
| Shared network changes | 120 | 120 | 120 |
| Scene re-entry | 16 | 16 | 16 |

The remaining cases cover returning to calm mode, repeated discovery/network
states and valid or rejected Far Lanterns mechanism settings. A rejected or
unchanged mechanism setting can correctly retain the existing image. The JSON
receipt and both CSV traces include every case, not only the table's subset.
Worker calls use actual joined threads, and each return checks that no callback
is still active. The older renderer contract tests now compare separate cold
serial and worker worlds and assert a real worker call.

The same actual four-journey Game driver produced byte-identical native images,
maps, input traces and state CSVs before and after the experiment: 121 compared
files, including the Rainward ordinary-control captures. That comparison
includes menu transitions, partial-state reloads, repairs, return travel and
postgame. No alternate JavaScript game or rendered concept image is involved.

## Timing boundaries

`tools/profile_runtime.py` records 52 explicit scene/state/pose fixtures. The
same harness can build the qualified 14-reach predecessor, which supplies 44
matching old fixtures. Pixel hashes and source input hashes bind each profile.

- `projection` measures repeated stationary preparation. With reuse it measures
  the bounded key check after the first completed image.
- `moving_world_tick` measures the fixed movement step alone.
- `moving_projection` measures preparation after each actual forward tick.
  The harness rejects a fixture whose camera does not advance.
- `terrain_rows`, `ui_overlay` and `serial_strip_cpu_without_lcd` remain separate
  measurements. The strip sink discards output and does not measure SPI.

Host microseconds are retained as experimental measurements, with percentile
tails and maxima. Shared-host scheduling is variable. There is no moving-scene
speedup claim and no conversion of hosted timing into ESP32 FPS. A stationary
or wall-blocked player is never counted as faster physical travel.

## Stock target accounting

The exact qualified Hidden Ways predecessor was rebuilt with the same pinned
classic ESP32 toolchain: application image **558,256 bytes**, static DRAM
**25,512 bytes**, Game owner **103,344 bytes**, scene object **88 bytes**.
The first completed reuse link was **571,408 bytes** with static DRAM
**25,528 bytes**. Final delivery must carry its own clean-commit resource report
and ELF/image hashes; these development figures do not substitute for it.

The candidate target ABI has Game **103,360 bytes**, including its **101,376-byte
arena**; the scene object is **112 bytes**. The two DMA strips still request
**10,240 bytes** and the projection worker still requests **4,096 stack bytes**.
The journal remains 192 bytes; bounded save/load adapter arrays total 560 bytes
before nested codec frames and compiler spills. The serial parser is 200 bytes
of static storage and the configured UART receive buffer is 512 bytes.

The explicit persistent heap requests total **118,320 bytes**. The separately
allocated replacement scene temporarily adds another 112 bytes during a scene
transition. Framework, allocator, NVS, scheduler, driver and other task-stack
overheads are not inferred from these sums. Runtime minimum/largest contiguous
internal and DMA heap, stack high-water marks and physical presentation timing
remain owner tests. The existing image, static-DRAM and scene-size gates remain
in force; the 1,310,720-byte application partition is flash capacity.
