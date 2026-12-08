# Independent review of final 6c native evidence

Source **`6c3a013c1957daa47b718a858ca4d8a9f75ece2d`**, tree **`cc00462366b02fe02903b5cac60c943941e16299`**.

[Exact push run48175316137](https://github.com/techrote/CYD-WANDER/actions/runs/48175316137): **all four jobs independently confirmed successful**—native, firmware, Linux browser and Windows browser. This review concentrates on the actual native artifact, matched profiles and target resource receipts. Physical acceptance remains separate.

## Downloaded artifact and source binding

[Native artifact16225495195](https://github.com/techrote/CYD-WANDER/actions/runs/48175316137/artifacts/16225495195): **3,018,069 bytes**, SHA-256 **`dfce9587c0a07443ce4ea710f46c2424f4a0d40bd0f722292679260dceb8988f`**. Independently downloaded, safely extracted and inventoried: 416 files. The companion `a-6c-native-review.json` retains every file size and SHA-256.

Both profile receipts are clean and use the same harness: qualified3254 has28 scenes; final6c has44. All28 common scene/state hashes, terrain pixels, terrain-plus-UI pixels, moving-pose deltas and arena-use values are exactly equal.

The new capture receipt is bound to clean6c. All40 source inputs and195 output hashes verify. Its186 actual frames include106 Hidden frames; every captured output is byte-identical to the independently reviewed9a gallery. This is a comparison of the new actual artifact, not a relabelling of old images. It records213069 captured-witness assertions and10711 first-chain graph-input steps. The immutable3254 Far reader passes all9 cases and correctly rejects both fullv3 formats.

## Native tests and timing limits

The actual logs pass18 native test executables plus24 previews,18 address/undefined-sanitizer executables,21 Python tool tests,15 journal CLI tests and3240 production serial-dispatch checks per regular/sanitized lane. LeakSanitizer remains excluded by the documented `detect_leaks=0` setting.

The uncaptured Hidden witness passes212509 assertions. The14-reach soak uses504000 input update calls and514080 fixed ticks, covering8568000 simulated milliseconds,4200 complete rendered frames,336 journal reopens and168 reach visits. Its native host loop took2970ms; simulated duration and host wall time are not physical endurance.

The following values come from the16 new Hidden profile scenes,64 samples per phase. The range is the per-scene median range; the p95/p99 columns are the largest such quantile across those scenes. All units are **host microseconds**.

| Phase | Scene p50 range | Highest scene p95 | Highest scene p99 | Largest sample |
| --- | ---: | ---: | ---: | ---: |
| Projection | 163.917–207.603 | 221.435 | 298.972 | 339.463 |
| Terrain rows | 106.230–167.452 | 173.682 | 210.147 | 228.685 |
| UI overlay | 36.265–37.016 | 47.992 | 63.075 | 65.990 |
| Strip CPU, no LCD | 146.581–207.854 | 239.922 | 267.263 | 313.343 |
| Isolated World tick | 0.060–0.060 | 0.070 | 0.080 | 0.200 |

The matched28-scene median ratios of candidate/baseline per-scene p50 are projection0.979, terrain rows1.010, UI1.091, stripCPU1.034 and World tick1.000. The worst row ratio is1.347. Retain the observed UI/row overhead; these data do not justify a general speedup claim. The earlier9a results remain separately identified historical measurements. Absolute timings between separate hosted runs are not a controlled speed comparison.

Empirical p99 is the second-largest of64 observations. World tick excludes the full Game/controller/UI work, and strip CPU uses a discard sink without LCD transfer. No physical CYD FPS, input timing, DMA/worker timing or future worst-case latency is inferred.

## Target memory and flash

The actual6c firmware job reports **557,901 bytes of application usage**; its binary contains **558,272 bytes**. Each is23,776 above its corresponding3254 predecessor value. The binary fits the1,310,720-byte application partition and has15,168 bytes remaining under the stricter573,440-byte image budget.

| Target measurement | Qualified3254 | Final6c | Change |
| --- | ---: | ---: | ---: |
| Static DRAM |25,480|25,512|+32|
| Game, including arena |103,216|103,344|+128|
| Terrain scene object |80|88|+8|
| Terrain arena, already in Game |101,376|101,376|0|
| Two separate DMA strips |10,240|10,240|0|
| Requested worker stack |4,096|4,096|0|
| Requested UART receive buffer |512|512|0|
| Known explicit persistent requests |118,144|118,280|+136|

The final target layout and linked ELF values equal9a and are separately bound to clean6c. A independently reread B’s actual6c extraction and rehashed its ELF/BIN. The arena is not added twice; the static parser is already in linked DRAM. Region transfer briefly adds an88-byte scene object. Framework/display/NVS allocations, task-control blocks, other stacks, allocator overhead and actual free/minimum/largest-block heap remain unmeasured.

Final BIN SHA-256: `ca842f543b7f7a36b37cd4bf170e65f631a77e46a7e31852546ab4fadcbb49a0`. Final ELF SHA-256: `f043d75b792f4e89b971b125626a1438a7e9d49c7483f315b8c42eaebaa6680c`. No local target build, serial access or physical device operation was performed during this review.
