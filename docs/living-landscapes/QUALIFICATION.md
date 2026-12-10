# Living Landscapes 003 — qualification and delivery

**Experimental / Draft / HOLD for applicable owner physical acceptance.**
Rainward Commons adds a connected reservoir-and-valley expedition to the complete
Lantern Atlas, Far Lanterns and Hidden Ways: **16 authored reaches, four recorded
endings and 93 full-collection journal pages**. No physical board was accessed,
flashed, reset, erased or accepted. The candidate remains an isolated Draft PR.

## Exact source and preservation

The authenticated predecessor is Hidden Ways PR2, commit
`6c3a013c1957daa47b718a858ca4d8a9f75ece2d`, tree
`cc00462366b02fe02903b5cac60c943941e16299`, qualified by run 48175316137.
The successor branch is `renaissance/living-landscapes-003`,
[Draft PR3](https://github.com/techrote/CYD-WANDER/pull/3).
Earlier releases, source history, qualified artifacts, experiments and original
14 scene recipes remain available. A predecessor success does not qualify a
successor.

The delivered native media and the retained clean-source measurement receipts
were made from commit **`ba9f3bbb978238a0b465b70a70b9d5e82625066f`**, tree
**`4a808310d53069bc293b9a5837d78861ca8f71eb`**. Later delivery commits add those
captures, their receipts, documentation and package/capture qualification. The
archive's `manifest.json` identifies its own exact clean commit/tree.
`verify_package_source.py` independently checks the build inputs against Git,
the complete firmware source archive, and each media input against both the
capture commit and the package commit. A subsequent runtime change cannot keep
these captures silently under a newer source label.

**Do not use the first published `6b862f4e790f1ca12dfdc3aaa8100f0dacdeaf81`
firmware as an owner candidate.** Its ESP32 boot-slot admission omitted the
176-byte Hidden Ways v3 journal, even though the core codec, browser and serial
import accepted it. The correction was published in `73679ab` and is retained
in `ba9f3bbb`. The failing production-source witness is preserved in
[the adverse evidence](adverse/README.md). No NVS write/erase behavior was changed
to correct the read admission.

## The playable result

Raincatcher Crown and The Willow Engine share one reversible water network.
Changing the Crown's headgate affects the visible downstream supply; the Willow
distributor determines whether that supply reaches the wheel, garden or receiving
basin. A dry spillway, powered mill crossing, remote maintenance stair and garden
steps respond to those same authoritative states. Water sent to an unmatched
receiving route collects in a visible basin.

The traveller must inspect the pressure crest and wheel bearings or the thirsty
bank, then physically reach the appropriate repair site. Pinning the wheel catch
and seating the root wall can be done in either order. The repaired crossings
remain available after deliberately closing or redirecting the supply. Both
repairs open the Crown's high return road; walking to Rainward Lookout and
interacting there completes the fourth ending. Six optional discoveries add
context without gating that conclusion. All four atlas pages, prior endings and
completed-game access remain available.

The two new reaches use distinct silhouettes: a broad stone reservoir between
mountain shoulders, then terraces, a timber wheel, retaining walls and planted
banks. Cool masonry, warm timber and living vegetation have separate materials.
The wheel is an authored solid heightfield silhouette, not a claim of open-spoke
volumetric geometry or moving mechanical simulation.

## Executed native, save and input qualification

The [exact-source hosted native log](evidence/ba9f3bbb/hosted-native.log) records
both normal and Address/UndefinedBehavior Sanitizer suites for `ba9f3bbb`, plus
frozen legacy readers, production ESP32 boot/serial extraction, authoring and
resource experiments. The clean native gameplay and renderer captures were also
independently rebuilt locally from that commit.

| Work | Executed result and boundary |
| --- | --- |
| Fresh ordinary-control completion | All four journeys completed through actual held keys, pointer hit maps and menus; no assignment of camera position or campaign progress |
| Genuine completed-v3 upgrade | Garden-first, optional-free Rainward completion, every partial repair save/reload, deliberate water reversal, return and all four charts |
| Shared state and migration | 8,170 checks and 52 exact round trips; all nine water pairs, both repair orders, partial/full repair reversals, semantic rejection and explicit v3 export |
| Physical route/renderer contracts | 634,573 checks without captures; all 72 region/water/repair clearance combinations, every edge forward/reverse, maximum lateral margins, guarded rows, calm hold and regeneration |
| Joined rendering | Separate cold serial and worker worlds, actual joined threads and no callback surviving the return; identical output and split-span bounds |
| Original appearance | 24 original and 32 Far Lanterns RGB565 goldens retained; 44 matching profile poses across the old 14 reaches have identical scene, terrain and terrain/UI hashes |
| Long traversal | 576,000 fixed updates, 587,520 simulation ticks, 9,792,000 simulated ms, 4,800 rendered frames, 192 region visits, 384 journal reloads and 576 menu/settings visits |
| Hot-path allocation | 4,800 full Game frames across all 16 reaches with zero C++ heap allocations during input, tick, projection, overlay, rows, save and parser work |
| Native narrative/UI | 488 live layouts, all 93 journal pages, all four atlases and 24,480 full/split guarded UI rows |
| Actual ESP32 boot/serial source | 3,631 normal and sanitized checks; production `readSlot`, import, UART and `setup` selection/initialization bodies are extracted verbatim; only clock/UART/NVS I/O is fake |
| Journal CLI | 15 tests covering all four complete record lengths, 384-character v4 responses, CRC rejection, malformed/torn input, deadline and recovery behavior |

The boot witness admits genuine v1, v2 and v3 records in either NVS slot, selects
the newest valid mixed v3/v4 slot, and falls back from truncated or corrupted
current records without silently writing old slots. Frozen original, Far
Lanterns and Hidden Ways readers separately accept their explicit compatibility
exports; the unchanged v3 reader rejects a full v4 record. These are source and
native-I/O witnesses. Actual power-loss persistence and physical flash migration
remain owner tests.

## Browser execution and outstanding capture qualification

The local **Firefox 153** run against the exact compiled `ba9f3bbb` browser input
fingerprint passed **697 checks** through an offline `file:` URL. It completed a
fresh four-journey chain, opposite-order optional-free genuine v2 and v3 upgrades,
all older import fixtures, saves/reloads, postgame returns and actual browser
touchscreen contexts. It recorded no page errors or HTTP dependencies. The
[parent shell corrections](evidence/ba9f3bbb/firefox-shell-input.json) passed with
real DOM events: held key aliases remain active until their final release,
foreign pointer cancellation cannot consume the owner contact, and owned capture
is released. Full results are in [the browser receipt](evidence/ba9f3bbb/firefox-offline.json).

Hosted [run 48631304798](https://github.com/techrote/CYD-WANDER/actions/runs/48631304798)
passed native/sanitizers, stock firmware, Linux Chromium/Firefox with extracted
packages, and Windows Firefox. Its Windows Chromium job stopped at the initial
full-page screenshot with `Page.captureScreenshot: Unable to capture screenshot`,
before route assertions. The raw failure is retained. It does **not** establish a
Chromium gameplay failure or a successful Chromium qualification.

The test driver previously treated the shell's ready flag as capture readiness,
although that flag is set before the first scheduled canvas paint. Delivery
qualification now waits for actual painted canvas output and two animation
boundaries. It retries only that exact compositor protocol error, at most three
times, preserving every attempt. The same full-page screenshot and all gameplay
assertions remain mandatory; no reload, substitute viewport or skipped image is
used. The cause of the original hosted failure is not proven. The successor run
must pass the unchanged gameplay gates and the new capture boundary.

A separate offline review check plays all four actual VP8 clips, verifies their
native 320×240 dimensions and finite duration, captures playback, and opens all
116 gallery views. It runs on the extracted package in Linux and Windows Firefox
and Chromium. The later local Firefox 153 review passed: all four clips played at 320×240,
all 116 gallery images loaded, and all 131 linked local assets were present.
The [review receipt](evidence/ba9f3bbb/owner-review-firefox.json) records no network
requests or page errors, and its full-page capture succeeded on the first attempt.
The first local review attempt closed Firefox before page creation; that
unrelated host failure is preserved and is not a codec or review-page result.
Extracted Windows review playback remains a required final hosted gate.

## Exact resources and measured preparation work

The clean `ba9f3bbb` target receipt reports an application image of **571,408
bytes**, linked application usage **571,041 bytes**, and static DRAM **25,528
bytes**. The existing image gate remains 573,440 bytes, leaving 2,032 bytes; the
static-DRAM gate remains 32,768. The 1,310,720-byte application partition is flash
capacity, not runtime RAM. The [linked resource report](evidence/ba9f3bbb/firmware-resources.json)
contains the ELF hash, sections, ABI probe and exact limits.

| Target resource | Bytes | Accounting |
| --- | ---: | --- |
| Game owner | 103,360 | Includes World and its 101,376-byte terrain arena |
| World owner | 101,904 | Included in Game; do not add twice |
| Scene object | 112 | 24 bytes more than the uncached scene |
| Display strips | 10,240 | Two 5,120-byte internal DMA requests |
| Projection worker stack | 4,096 | Requested bytes; task control overhead separate |
| Current payload / journal | 176 / 192 | Explicit old-reader exports retained |
| Save/load local arrays | 560 | Before nested codecs and compiler spills |
| Static serial parser | 200 | Already counted in linked DRAM |
| UART receive request | 512 | Separate framework runtime allocation |
| Known persistent heap requests | 118,320 | Framework/driver/NVS/allocator/other stacks excluded |
| Extra scene-transition peak | 112 | New scene briefly coexists with the old one |

The exact Hidden Ways predecessor was rebuilt with the same pinned toolchain:
558,256-byte image, 25,512 static DRAM, 103,344-byte Game and 88-byte scene.
The new campaign therefore adds 13,152 image bytes and 16 static-DRAM bytes.
The target remains classic ESP32 at 240 MHz, stock 40 MHz LCD SPI, 4 MB flash and
no PSRAM. Pinned toolchain/library identities remain in `platformio.ini`, the
build receipt and the complete source archive.

The retained rendering improvement reuses the existing indexed image only when
the calm camera and visible state are unchanged. A 2,112-frame comparison with
the frozen uncached `73679ab` renderer has **zero pose, world-state or RGB565
mismatches**. All moving, turning, reverse and animated populations still
project; repeated unchanged calm views omit preparation. Joined-worker
completion precedes publishing the reuse key. No new frame buffer or task is
added. The report and both full traces are retained in
[evidence/ba9f3bbb](evidence/ba9f3bbb/README.md).

The same profile harness measured 44 predecessor and 52 candidate/uncached
scene-state-pose fixtures. All matching hashes and movement displacements agree.
The 52-scene median of per-scene host moving-projection medians was 280.813 µs
uncached and 291.694 µs in the candidate; this adverse host difference is retained.
Stationary preparation changes from a projection to a bounded key check, while
rows/UI/strip CPU remain separate. These shared-host measurements do not establish
a moving-scene speedup, ESP32 FPS or LCD timing. See [PERFORMANCE.md](PERFORMANCE.md).

## Owner-visible evidence and known limits

Open `001REVIEW.html` in either delivery archive for four actual slow-travel
clips, the complete ordinary-control native gallery and identical-pose water
comparisons. All media receipts bind clean `ba9f3bbb` source and exact output
hashes. The clips use real fixed-step Game input at gentle pace with hints off/on;
their time axis is simulation time. Fixed-pose gallery studies are separately
labelled and do not claim ordinary gameplay.

Crown's hints-off sequence has 41 identical adjacent moving images among 308
moving samples; Willow has 31 among 472. Camera coordinates still advance.
This exposes low-resolution temporal stepping honestly. Physical presentation
intervals, touchscreen feel, runtime heap margins, stack high-water marks and
power-loss save behavior remain unmeasured.

Preserved failures include the first lateral spillway obstruction, wrong reused
ending artwork, v4 CLI length guard, v3 boot admission, blocked profile fixture,
compiler process losses, local browser process closures, Ubuntu 26 dependency
installation failure and Windows Chromium capture failure. Fixes and successful
later runs have distinct evidence. No process-kill log is treated as proof of
memory exhaustion.

## Reproduce and evaluate

The browser archive includes the cumulative C++/WASM game, `000PLAY.bat`,
`001REVIEW.html`, all controls, four-era journal transfer, ordinary-input v3
evaluation journal, media and qualification evidence. The firmware archive
contains compatible boot/application components, ELF, complete source archive,
binary-safe reconstruction patch from `6c3a013`, build/resource receipts and
checksums. `manifest.json`, `SHA256SUMS`, `verify.py`, independent ZIP inspection,
Git-source verification and recursive review-link validation bind the deliverable.

For an immediate new-expedition evaluation, follow
[EVALUATE-RAINWARD.md](EVALUATE-RAINWARD.md). Back up your own save, then deliberately
restore the bundled genuinely completed predecessor journal. No evaluation save
is imported automatically. All three earlier journeys and postgame remain accessible.

Reproduction commands include `python tools/build.py host`, the same with
`--sanitize`, the three frozen-reader scripts, `verify_projection_reuse.py`,
`tests/serial_dispatch_test.py`, `tests/journal_transfer_cli_test.py`, and the pinned
`pio run -e cyd`. Emscripten 3.1.74 builds the offline browser; `test_browser.py
--browser firefox --campaign` exercises all journeys. The three capture tools
separately regenerate gameplay, fixed-pose comparisons and gentle traversal.
Package/CI receipts identify the final source instead of relying on this static
summary. The [physical acceptance matrix](PHYSICAL-TESTS.md) is explicitly unrun.
