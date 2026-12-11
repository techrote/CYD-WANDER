# Fresh paired render-setup replay

This research branch runs one dedicated hosted study. It does not replace the
Living Landscapes 004 product source or its workflow.

The old and new implementation inputs are pinned independently:
- qualified 003: `1b17d3523ab399d8ddba6f8fa81ef9f12a02b7c0`,
  tree `7e49b4d9b77df81eb155873e706e280ec4959e14`;
- exact setup checkpoint: `ae2712371cec9da7b94a7db99d0b79461e40933e`,
  tree `82b58da58f398cbe8d3eaa8d20a19424c9d766ed`.

The first local paired study completed before executor disconnection, but its
original raw files were not durably published. This is a **new reproduction**
from authenticated source and a recorded reconstruction of its measurement
harness. It is not recovery of the original bytes. The updated water geometry
in product candidate `612ceec621cde8e221fd5cda332f90227291c64b` is excluded from
this exact-geometry comparison.

Each link order uses four independent renderer states in alternating ABBA/BAAB
order, an allowed pinned CPU, thread CPU and wall timing, all 16 reaches and
52 scene/restoration/pose fixtures. Every quartet checks pose, state and all
76,800 RGB565 pixels. Forward, reverse and steering phases require actual
displacement or heading change. Entry and row-expansion costs are reported
separately. All raw timings, per-quartet pixel hashes, source and executable
hashes are retained, including adverse tails.

The study measures host CPU work. It does not measure CYD frame rates, LCD
transfer, input latency, actual ESP32 scheduler behavior or physical acceptance.
