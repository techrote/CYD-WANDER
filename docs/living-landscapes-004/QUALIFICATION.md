# Living Landscapes 004 — qualification boundaries

Disposition: **Experimental / Draft / HOLD**. Physical acceptance is **NOT RUN**.

## Authenticated predecessor and exact optimization checkpoint

Qualified 003: commit `1b17d3523ab399d8ddba6f8fa81ef9f12a02b7c0`, tree
`7e49b4d9b77df81eb155873e706e280ec4959e14`, unchanged Draft PR #3.

Exact setup optimization: commit `ae2712371cec9da7b94a7db99d0b79461e40933e`,
tree `82b58da58f398cbe8d3eaa8d20a19424c9d766ed`. It preserves all 52 initial
profile hashes, all 2,112 frozen-renderer comparison frames and the scalar
route/sky oracle. The complete local native and ASan/UBSan suites passed.
LeakSanitizer was disabled in that environment and is not claimed.

A same-process comparison before the executor disconnected alternated ABBA/BAAB
with four independent Worlds, both link orders and 52 fixtures per order.
All 14,976 quartets / 59,904 timed calls preserved pose, state and pixels.
For six routed reaches, median per-fixture CPU changes were:

| Measured work | AB link order | BA link order |
| --- | ---: | ---: |
| World entry | -45.85% | -46.40% |
| Terrain RGB565 rows | -53.20% | -53.20% |
| Actual forward tick + projection + rows | -18.42% | -18.79% |
| Actual reverse tick + projection + rows | -18.16% | -18.75% |

The Rainward-only forward combined results were -15.67% / -14.50%.
This does not measure the LCD, SPI transfer, input acquisition or physical FPS.
It is an equivalent-pixel setup study, not a comparison of different water
geometry. Adverse tails were retained: AB reverse wall maximum increased
6.767 to 7.245 ms; BA reverse p99 increased 1.056 to 1.075 ms. Shared-host
scheduling and code layout remain relevant. Durable initial raw profiles and
target/parity receipts are under `evidence/exact-setup/`. The additional paired
raw files existed only in the disconnected executor at this checkpoint; their
availability must be checked before claiming a complete recovered raw archive.

The exact optimization's local firmware image is **571,296 bytes** (2,144 below
the unchanged 573,440 gate), static DRAM **25,528**, Game **103,360**, scene **112**,
arena **101,376**, image **76,800**, strips **10,240** and worker-stack request
**4,096** bytes. These are distinct from the qualified 003 hosted image, 571,424
bytes. The source receipts retain each identity.

## Reconstructed water refinement

The initial local water refinement passed its native all-72-state terrain,
route and regeneration witness, and produced a **571,456-byte** local image.
That was an implementation experiment, not a selected owner package. Later
local changes were interrupted when the executor became unavailable.

The published water successor is reconstructed from the authenticated exact
optimization plus the recorded edits; it does not claim the lost local commit,
original bytes or binary. It includes the reviewed effective-frame ripple guard.
A proposed game_calm_ guard would let calm and live frame zero share a cache key
while requesting different pixels. The corrected shader depends on frame_ as
the cache does. `living_feedback_test` covers that transition, and
`verify_calm_ripple_regression.py` must reproduce the rejected draft's specific
mismatch while the candidate passes.

Its exact-source hosted gates remain pending at this checkpoint. Compilation
or the earlier local image never qualifies a later reconstructed source.

## Required gates and media provenance

The ordinary four-journey and both-repair-order witnesses remain. A new
post-ending controller witness changes all nine water settings, traverses every
currently open Rainward edge, reloads exact 192-byte journals and retains all
four endings. Historical readers, actual boot-slot v3 admission, mixed-slot
fallback, semantic corruption, sanitizer and bounded hot-path tests remain.

The projection-reuse study keeps the unchanged frozen renderer gate for the
first fourteen reaches. All sixteen also compare with the frozen uncached logic
carrying only current authored Rainward presentation. That reference remains
uncached; intentional water geometry never becomes permission to ignore cache
or pose differences. Serial/joined projection and guarded partial spans remain.

Browser and firmware packages consume newly generated native galleries and
recordings from the same successful native job. The packager's
`--media-root` is explicit. Independent source verification still checks every
media input against the exact Git commit and every output against its receipt.
An old 003 image is never relabelled as a current capture.

Linux Firefox/Chromium and extracted Windows Firefox/Chromium run the actual
WASM game and current media. Windows retains `000PLAY.bat`. The stock target
build and stricter image/static-DRAM/layout gates remain unchanged.

## Retained adverse evidence

Earlier source-bound 003 adverse records remain intact. This continuation also
retains the first shared-host Emscripten clang processes reporting Killed, the
subsequent executor disconnection, and the rejected independent calm-flag
ripple condition. The available evidence does not prove a particular kernel
termination cause. A serial Emscripten retry was started; its completion was
not observed before disconnection.

No hardware access or acceptance is implied by any of these software results.
