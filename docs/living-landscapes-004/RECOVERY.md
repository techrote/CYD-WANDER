# Living Landscapes 004 — continuation checkpoint

Disposition: experimental / Draft / HOLD. No hardware accessed or accepted.

## Authenticated starting point

Qualified Rainward Commons 003 remains unchanged and recoverable at commit
`1b17d3523ab399d8ddba6f8fa81ef9f12a02b7c0`, tree
`7e49b4d9b77df81eb155873e706e280ec4959e14`, Draft PR #3.
This isolated successor branch is `renaissance/living-landscapes-004`.

## Completed implementation

- A bounded 42-byte local route-column preparation removes repeated curve/tangent
  evaluation while authoring the same terrain cells. No persistent world memory grows.
- A local sky-row preparation reuses the unchanged row gradient, celestial geometry
  and heading; the pixel blend order remains exact. Every full or partial span still
  renders from the existing indexed image. No second image buffer is introduced.
- A frozen-scalar reference test compares all routed terrain cells and native skies
  across six reaches, seven headings and three horizons.

## Executed preliminary qualification

The focused scalar test passed 9,775,872 comparisons. The frozen uncached renderer
comparison passed all 2,112 source-bound frames with zero pose/state/pixel mismatch.
A full stock target build passed; local image is 571,296 bytes, SHA-256
`0a6dfdac117f1cd6ddfed0596265a2e084962b55e1214769b3cffa2d03717365`. Static
DRAM is 25,528 bytes. The 101,376-byte arena, 76,800-byte image, two 5,120-byte
strips, 4,096-byte worker-stack request and 192-byte journal are unchanged.
The image remains below the unchanged 573,440-byte gate.

The first separate-process host profiles preserve all 52 scene/state/terrain/UI
hashes. For the six routed reaches, median per-fixture terrain-row cost fell about
52%, generation about 47%, CPU-only strip composition about 38%. These are
preliminary shared-host results. A paired alternating-order experiment is pending;
there is no moving-projection speedup or ESP32 FPS/input-latency claim. Raw profiles
and target receipts are retained under `evidence/exact-setup/`; their dirty-source
flags correctly describe the implementation experiment before this checkpoint.

## Next concrete work

Run the complete relevant native/sanitizer gates, repeat paired equivalent work,
then refine connected hydraulic presentation within the strict image budget.
Keep progression, both repair orders, all nine water settings, all four endings
and v1/v2/v3/v4 import/export behavior intact. Requalify changed browser/target
packages before selecting a successor for owner evaluation.

Physical touch, live internal/DMA heap, stack high-water marks and LCD intervals
remain NOT RUN. Historical COM assignments never authorize a write.

## Offline executor recovery milestone

The exact optimization above is durably published at
ae2712371cec9da7b94a7db99d0b79461e40933e, tree
82b58da58f398cbe8d3eaa8d20a19424c9d766ed. Local full native and ASan/UBSan
subsequently passed; paired equivalent-work results are summarized in
QUALIFICATION.md with adverse tails and the raw-file availability limitation.

The executor then disconnected. Current water source is reconstructed through
authenticated repository interfaces from that published tree and recorded
edits, with the effective-frame cache correction. The former unpublished local
tree and binary are not asserted to be this commit.

Responsibility: Specialist C owns this successor branch, runtime, tests, media
pipeline and Draft PR. The parent owns the separate consolidated handoff branch.
Next action: complete exact-source hosted native/target/browser/Windows gates;
inspect actual artifacts and source/media receipts, then select a candidate.
The qualified003 remains the fallback until those gates pass.
