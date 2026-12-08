# Resources and measured reference workloads

**Physical device tested: no.** These are linked firmware/target ABI sizes and
shared-host measurements. They do not establish CYD FPS, input latency, DMA
duration, runtime free heap or fragmentation. The default reference renderer
and its image quality were retained; there is no benchmark-only quality reduction.

## Exact sources and toolchains

| Item | Identity |
| --- | --- |
| Intake | `e376edd06ef5416a61dbdeb195a496d0c8812784`, tree `64c07900c501678b578cdc1d8e7889460d765ac7` |
| Runtime candidate | `0408f814d9823e40ca849dd20b6211284867ee43`, tree `b5f2b0c898bf4eeff938feaf09d1159606eafa31` |
| Target | Classic ESP32-2432S028R, ILI9341, 320×240, 4 MB, no PSRAM, 240 MHz CPU, 40 MHz LCD SPI |
| Firmware compiler | Xtensa GCC 8.4.0, crosstool-NG esp-2021r2-patch5 |
| Build contract | PlatformIO 6.1.18, Espressif32 7.1.3; pinned Arduino framework from platformio.ini |
| Host compiler | c++ (Debian 14.2.0-19) 14.2.0 |
| Host | Linux-6.18.64-x86_64-with-glibc2.41; shared scheduling, not a dedicated benchmark machine |
| Browser | Emscripten 3.1.74; qualification Playwright 1.62.0 |
| Profile harness SHA-256 | `d230a0fbaa5c2602b59b47be889adc2b2d5e2f238141da1e4d0b08a56a564668` |

Both profile sources were clean. The same candidate harness compiled against
both the intake and continuation cores. Firmware ABI probes use the actual
Arduino/ESP32 defines; the older probe without ARDUINO was superseded.
The resource JSON includes full compile commands and exact linked ELF hashes.

## Linked and target-ABI memory

| Bytes | Exact intake | Runtime candidate | Change |
| --- | ---: | ---: | ---: |
| Static DRAM | 25,248 | 25,480 | +232 |
| Application usage | 513,345 | 534,125 | +20,780 |
| Application image | 513,712 | 534,496 | +20,784 |
| Game, includes World/arena | 103,152 | 103,216 | +64 |
| World, includes arena | 101,904 | 101,904 | +0 |
| Campaign | 124 | 140 | +16 |
| Progress | 32 | 48 | +16 |
| UiModel | 80 | 116 | +36 |
| Terrain scene object | 76 | 80 | +4 |
| Terrain arena (included above) | 101,376 | 101,376 | +0 |
| Two separate DMA strips | 10,240 | 10,240 | +0 |
| Requested worker stack | 4,096 | 4,096 | +0 |
| Campaign payload | 80 | 128 | +48 |
| One journal record | 96 | 144 | +48 |
| Save/load adapter local arrays | 272 | 416 | +144 |
| Static transfer parser | 0 | 152 | +152 |
| Requested UART receive buffer | 256 | 512 | +256 |
| Known persistent heap requests | 117,820 | 118,144 | +324 |

Application usage is the sum of the five loadable sections used by the
PlatformIO report; binary image bytes include image framing/alignment. The
previously documented 513,329-byte usage was for 370795c. Exact intake e376edd
is 513,345 bytes. The candidate adds 20,780 bytes (about 4.05%) to that matched
application usage and 232 bytes of static DRAM. Content is compact compiled
tables and deterministic terrain recipes, not runtime external assets.

The 118,144-byte known heap-request floor is Game 103,216 + current scene 80 +
two 5,120-byte internal DMA allocations + 4,096-byte worker stack + requested
512-byte UART receive buffer. The 101,376-byte terrain arena is already inside
Game: **do not add it again**. A scene transition requests another 80-byte scene
before disposing of the previous one. The largest explicit single request is
103,216 bytes. The fixed transfer parser is static and already in linked DRAM.

This floor excludes framework/display/NVS allocations, task-control blocks,
scheduler metadata, loop/other task stacks, allocator overhead and fragmentation.
Save/load adapter arrays use 416 stack bytes before nested codec frames and
compiler spills. The actual largest free internal/DMA blocks, stack high-water
marks and minimum/free heap require the physical telemetry matrix.

Enforced gates are static DRAM ≤32,768 bytes, application image ≤573,440 bytes
(560 KiB), image within the 1,310,720-byte app partition, Game ≤106,496 bytes,
scene ≤128, UI model ≤192 and transfer parser ≤320. The arena and strip capacities
are exact invariants. The candidate passes every gate. There is no full
153,600-byte device RGB565 framebuffer, PSRAM dependency or overclock.

## Matched original scenes

Twelve identical original scenes cover two poses per reach: x=24 and x=62
terrain cells, lane=0, source-defined seed, calm stationary camera, reference
320×240 quality. Each phase uses 64 samples after warm-up. All twelve terrain
hashes and all twelve terrain-plus-UI hashes are exactly equal between intake
and candidate. The JSON retains every seed, pose, p50/p95/max and generation
measurement. Its RGB565 digest is a custom word-wise XOR/multiply rolling
hash, not standard byte-wise FNV-1a.

The table below is the median of the twelve per-scene medians, in microseconds.
It is not an aggregate frame time and does not include LCD transfer.

| Phase | Intake µs | Candidate µs |
| --- | ---: | ---: |
| Projection | 328.673 | 294.293 |
| Terrain rows | 206.694 | 204.215 |
| UI overlay | 68.752 | 68.136 |
| Bounded strip CPU, no LCD | 315.322 | 293.485 |
| Moving world tick | 0.177 | 0.178 |

Shared-host scheduling produces substantial variation; some scenes/phases are
faster and some slower. For the paired strip medians the median relative change
is approximately −0.04%, while the terrain-row paired median change is +7.47%.
The distributions do not justify a firmware speedup claim. Projection and row
rendering dominate these host samples; preserving the existing reference path
was preferable to an unqualified approximation or quality reduction.

## Every new reach, unrestored and restored

Each reach has four fixtures: entry and mid-route poses in unrestored and fully
restored state. These fixtures intentionally set bounded renderer state for
equal-scene profiling; gameplay reachability is proven separately by ordinary
input. Values are the range of four p50 measurements, in microseconds.

| Reach | Projection | Terrain rows | UI | Strip CPU, no LCD | Generation, once |
| --- | ---: | ---: | ---: | ---: | ---: |
| Aether Terraces | 381.0–411.8 | 124.4–125.2 | 71.0–75.4 | 206.7–216.5 | 1389.1–1882.5 |
| Silent Foundry | 312.8–407.7 | 87.2–94.5 | 68.6–78.8 | 163.7–188.1 | 1322.0–1539.4 |
| Verdant Mechanism | 338.8–371.2 | 101.0–107.5 | 71.4–75.1 | 174.4–183.4 | 1591.9–1803.7 |
| Far Lantern Observatory | 339.7–387.7 | 179.5–206.8 | 69.7–72.2 | 252.0–271.5 | 1623.4–3285.3 |

For those four fixtures per reach, the largest projection p95 is 663.5 µs
(Aether), 759.5 µs (Foundry), 686.7 µs (Verdant), and 920.2 µs (Observatory).
The corresponding largest strip-CPU p95 values are 460.1, 559.3, 397.3 and
653.1 µs. These tails include shared-host scheduling effects. New-reach moving
world ticks have p50 ranges of 0.048–0.066 µs; each profile verifies a total
1,024 Q8 movement delta across 64 ticks. These are World ticks, not total Game
simulation/input service cost.

Terrain rows and UI are measured separately. Strip CPU runs the actual bounded
pipeline into a discard sink, so it includes row/UI composition but no LCD
transfer. These phases overlap conceptually and **must not all be added together**.
Game markers and platform input acquisition are excluded from the scene harness.
The target telemetry separately reports input, complete tick, projection, rows,
submission, explicit wait, strip ownership and service spans; worker dispatch,
main-column work, worker work and synchronous join are separate counters.
Those counters are implemented and compile-tested; their physical values remain
unmeasured. Joined native-thread parity establishes correctness, not ESP32
scheduling performance.

## Reproduce and inspect

- [Raw intake profile](evidence/profile-baseline.json): twelve reference scenes.
- [Raw candidate profile](evidence/profile-candidate.json): those twelve plus sixteen continuation fixtures.
- [Resource comparison](evidence/resource-comparison.json): exact source/ELF identities, target layout, gates and matched image hashes.
- [Target ABI probe](evidence/target-abi.json): complete compiler invocation and explicit heap accounting.
- [Physical matrix](PHYSICAL-TESTS.md): the measurements that remain necessary on the actual CYD.

Run `tools/profile_runtime.py --source-root <checkout> --samples 64 --output <file>`
against each clean source. Run `tools/firmware_resources.py` after the pinned
firmware compile. The workflow stores the actual map, ELF receipt and generated
resource report with the firmware artifacts. Host timings and target sizes are
reported separately throughout.
