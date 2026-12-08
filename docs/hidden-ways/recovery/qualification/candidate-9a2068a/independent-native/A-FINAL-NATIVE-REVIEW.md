# Independent final native and profile review

Reviewed source: `9a2068a58410f474e3df8bc3e4e457bd9d35254a`, tree `af8e6a1ed3c5e7e3e15b11d503eef86cc69e20e6`. The main candidate remains frozen at this source.

Run: https://github.com/techrote/CYD-WANDER/actions/runs/48174081997. Native job **147859346944 passed**. Firmware and Linux browser jobs also passed; Windows was still running when this review retrieved job status.

## Actual downloaded native evidence

Artifact **16223143827**: **3,018,409 bytes**, SHA-256 `24245095d292a284f8a481679593c67ce59bee262bfeeff23f88db32c2362690`. All **416 ZIP entries** are inventoried by size and SHA-256 in the companion JSON.

The native and address/undefined-sanitizer lanes passed all 18 native executables. The latter retains `detect_leaks=0`; it does not qualify leak detection. Python packaging tools passed 21 tests, the transfer CLI passed 15, and the production serial-dispatch adapter passed 3,240 checks in each regular/sanitized run.

The immutable Far Lanterns reader is byte-exact to qualified `3254d833` in all five recovered source files. It passed nine cases: five genuine v2 journals and the two deliberate v2 recovery exports were admitted, while the full v3 payload and journal were rejected.

The actual Hidden gameplay gallery is clean-source-bound to `9a2068a`: 40 source inputs and all 195 receipt outputs independently verified, 186 frames including 106 Hidden frames, 213,069 assertions, and 10,711 trace steps in the captured first chain. The two-chain test performed 17,139 graph ticks. Capture executable identity is recorded by its producer, but its temporary executable is not retained in this artifact.

## Matched output and measured host phases

The baseline is now exactly qualified `3254d833`, with 28 scenes; the candidate has those 28 plus 16 Hidden scenes. Both receipts are clean, use the same harness hash and contain 64 samples per phase. All 28 matched world-state, terrain RGB565, terrain-plus-UI RGB565, moving-pose-delta and arena-usage values are identical.

For the 16 new scenes, the table gives the range of per-scene medians and the largest reported p95, p99 and observed sample across those scenes. Units are **host microseconds**. These are isolated rendering fixtures.

| Phase | Scene p50 range | Highest scene p95 | Highest scene p99 | Largest sample |
| --- | ---: | ---: | ---: | ---: |
| Projection | 318.648–389.300 | 671.048 | 675.025 | 684.654 |
| Terrain rows | 164.699–276.178 | 322.204 | 391.273 | 410.309 |
| UI overlay | 69.691–70.833 | 131.376 | 141.636 | 146.334 |
| Strip CPU, no LCD | 240.962–358.703 | 455.454 | 563.056 | 563.697 |
| Isolated World tick | 0.090–0.100 | 0.101 | 0.180 | 1.563 |

Across the 28 matched scenes, median candidate/baseline ratios of per-scene p50 values were projection **0.988**, terrain rows **1.044**, UI overlay **1.075**, strip CPU **1.070**, and isolated World tick **1.006**. The largest terrain-row ratio was **1.360**. This observed overhead is retained; the result does not support a general speedup claim.

With 64 observations, the profiler’s p99 is the second-largest observation. Tails describe this run and do not bound future latency. Strip CPU excludes LCD transfer; World tick excludes the full Game/controller/UI work. No CYD frame rate, touch latency or physical worker/DMA behavior is inferred.

## Target resource boundary

The actual final firmware log reports application flash usage **557,901 bytes**. The separately hashed `firmware.bin` contains **558,272 bytes**. These are distinct measurements; each is 23,776 bytes above the corresponding qualified predecessor figure. The binary fits the 1,310,720-byte application partition and has 15,168 bytes remaining under the project’s stricter 573,440-byte image budget.

| Target quantity | Qualified 3254 | Candidate 9a | Change |
| --- | ---: | ---: | ---: |
| Static DRAM | 25,480 | 25,512 | +32 |
| Game, including arena | 103,216 | 103,344 | +128 |
| Campaign | 140 | 172 | +32 |
| Progress | 48 | 80 | +32 |
| UiModel | 116 | 144 | +28 |
| Terrain scene object | 80 | 88 | +8 |
| Terrain arena, already inside Game | 101,376 | 101,376 | +0 |
| Two separate DMA strips | 10,240 | 10,240 | +0 |
| Requested worker stack | 4,096 | 4,096 | +0 |
| Campaign payload | 128 | 160 | +32 |
| Journal record | 144 | 176 | +32 |
| Save/load adapter local arrays | 416 | 512 | +96 |
| Static transfer parser | 152 | 184 | +32 |
| Requested UART receive buffer | 512 | 512 | +0 |
| Known explicit persistent requests | 118,144 | 118,280 | +136 |

The explicit request floor is Game + current scene + two DMA strips + worker stack request + UART receive request. The arena must not be counted twice, and the parser is already included in static DRAM. A region transition temporarily requests another 88-byte scene. Framework/display/NVS allocations, task-control blocks, other stacks, allocator overhead and real free/minimum/largest-block heap remain unmeasured.

Final ELF SHA-256: `f043d75b792f4e89b971b125626a1438a7e9d49c7483f315b8c42eaebaa6680c`. Final binary SHA-256: `ca842f543b7f7a36b37cd4bf170e65f631a77e46a7e31852546ab4fadcbb49a0`. A reread these exact files from B’s independently extracted artifact; no local target compilation, serial access or device operation was performed.
