# Hidden Ways — final exact-source delivery audit

**Experimental / Draft / HOLD.** This evidence accompanies
[Draft PR #2](https://github.com/techrote/CYD-WANDER/pull/2). It does not change the
qualified candidate branch or authorise a merge, Ready transition, release or
physical device operation.

## Qualified software candidate

- Source commit: **`6c3a013c1957daa47b718a858ca4d8a9f75ece2d`**.
- Source tree: **`cc00462366b02fe02903b5cac60c943941e16299`**.
- Original local implementation commit with exactly that tree:
  `c02cb0c6b86f8f2a9057937dab10bce5b09a086d`.
- [Exact-head push run 48175316137](https://github.com/techrote/CYD-WANDER/actions/runs/48175316137):
  **success**, all four jobs passed. The separate PR run 48175327255 also passed.
- Qualified predecessor remains `3254d833604b06a920aeffe15b0194da48108d91`, tree
  `9b2dd7202f1c742aa6ca06b892bbbeddea493ba1`, on the untouched predecessor branch.

The actual workflow record, individual jobs and artifact inventory are retained
under [candidate-6c3a013](candidate-6c3a013). GitHub API publication creates a
distinct commit identity while preserving the exact original local source
tree. The source history bundles retain the actual earlier specialist commits.

## Independently downloaded packages

| Edition | Actual Actions artifact | Inner ZIP | Bytes | SHA-256 |
| --- | --- | --- | ---: | --- |
| Offline browser | [16223729492](https://github.com/techrote/CYD-WANDER/actions/runs/48175316137/artifacts/16223729492) | `CYD-WANDER-Browser-6c3a013c1957.zip` | 178,777 | `32288c3176b050d08ef4b26d6f7f3665c4fbe902aa858062528e74f6e7d61e4b` |
| Classic CYD firmware | [16223339954](https://github.com/techrote/CYD-WANDER/actions/runs/48175316137/artifacts/16223339954) | `CYD-WANDER-6c3a013c1957.zip` | 9,725,757 | `961ff6a451b313bd20f29d8a696f93a80f9e54cf47efbc2c17d777021106c0f9` |

Specialist B independently downloaded the actual new artifacts and verified
every manifest entry. The browser has 21 payload files plus its manifest; the
firmware has 27 plus its manifest. All 40 browser inputs, all 39 firmware inputs
and all 548 archived source files and executable modes match independently
fetched Git source. Four flash image offsets, complete image inventory,
application partition and BIN/ELF identities are verified without device access.
The detailed [package audit](candidate-6c3a013/independent-packages/README.md)
retains receipts, manifests, source comparison and the independently executed
Firefox campaign.

Extract the Actions download, then the named inner ZIP. Open the browser
edition's `index.html`, or use `000PLAY.bat` on Windows. The firmware remains a
candidate for separately authorised owner evaluation.

## Executed gameplay, browser and launcher evidence

The exact-source Linux browser artifact contains four full 422-check runs:
built Chromium, built Firefox, extracted Chromium and extracted Firefox.
Each completes all three journeys, uses a genuine public v2 restore for the
opposite middle order without optional finds, and reports zero page errors and
zero runtime HTTP requests. The 35,786,098-byte downloaded evidence artifact was
independently hashed and all 212 files inventoried. Its four reports are in
[hosted-browser](candidate-6c3a013/hosted-browser).

The actual Windows launcher smoke passed separately from its full 422-check
Chromium campaign. `000PLAY.bat` returned zero; process observation recorded
`msedge.exe` with the exact extracted `index.html` path. The filtered CIM query
took 14.406 seconds. The prior ten-second query failure remains preserved in the
9a audit and candidate source. The final 8,334,458-byte Windows evidence archive
was independently hashed and all 55 files inventoried; see
[hosted-windows](candidate-6c3a013/hosted-windows).

Specialist B also played the actual independently downloaded final browser ZIP
in Firefox 153: **422 checks passed**, including the fresh three-journey chain,
all 21 Hidden discoveries, opposite optional-free order, genuine v2 migration,
incorrect settings, saved interruption, all endings, postgame, storage refusal
and actual single-contact map controls. An independent local Chromium install
was denied HTTP 403; the actual hosted Chromium results are recorded separately.

## Native, visual and resource review

Specialist A independently downloaded and inventoried all 416 files in the
final native artifact. The logs pass all 18 native executables, all 18
address/undefined-sanitizer executables, 21 Python tool tests, 15 transfer CLI
cases and 3,240 production serial-dispatch checks in each normal/sanitized lane.
LeakSanitizer remains excluded by the documented environment limitation and
`detect_leaks=0`; leak detection is not claimed.

The native input witness passes 212,509 assertions; the captured version passes
213,069. Its 186 actual frames include 106 Hidden frames, with 10,711 recorded
first-chain graph steps. All 40 source hashes and 195 capture output hashes
verify. The original 24 and independent Far Lanterns 32 RGB565 references remain
exact. All 28 matched qualified-predecessor profiling scenes have identical
scene/state, terrain/UI pixels, pose deltas and arena use.

The 14-reach soak covers 504,000 update calls, 514,080 fixed ticks, 4,200 frames,
336 journal reopens and 168 visits. That represents **142.8 simulated minutes**;
the final native loop took **2,970 ms of host wall time**. Neither is physical
endurance. Host median/p95/p99/tail phases and observed overhead are retained in
the [native review](candidate-6c3a013/independent-native/A-6C-NATIVE-REVIEW.md).
The result supports no general speedup claim and no inferred CYD frame rate.

The actual final target build uses 557,901 bytes of application flash;
`firmware.bin` is 558,272 bytes. Static DRAM is 25,512 bytes and target `Game` is
103,344 bytes. The 101,376-byte terrain arena and two 5,120-byte strips are
unchanged. Explicit persistent requests total 118,280 bytes, not total runtime
memory. The binary fits the 1,310,720-byte partition and retains 15,168 bytes
under the stricter project image budget. Framework allocations, task overhead,
other stacks and real heap/LCD/touch/DMA/UART/NVS behaviour remain unmeasured.

## Recovery and remaining acceptance

The [earlier 9a audit](candidate-9a2068a) retains the actual successful Linux and
independent browser results beside its failed Windows observation. No artifact
or result was renamed as a later candidate. The source branch also retains the
first hosted Firefox touch-test failure, storage rollback omission, obsolete
fixtures and default sanitizer failure.

The recovered-history bundle and final-update bundle under the sibling
`final-history` and `final-update` directories preserve the original parent,
three specialists, integrated source, published commits and later independent
evidence commits. Both were verified with `git bundle verify`. Apply the final
update after the recovered-history bundle; its manifest lists all prerequisites.

No further software source edit is pending in this delivery. **Physical owner
acceptance remains outstanding**: LCD colour/orientation, actual resistive
touch and release timing, displayed frame latency, heap/stack/DMA/worker metrics,
UART transfer and NVS power-loss recovery. The packaged owner matrix gives the
practical procedures. No serial port, reset, flash or NVS operation occurred.
