# Lantern Atlas Renaissance 001 — qualification

**Experimental / Draft / HOLD.** This is the continuation's evidence record.
The original qualification is retained in `../QUALIFICATION.md`; historical
packages are not new-candidate deliverables. Physical CYD acceptance is unrun.
The complete matrix is in `PHYSICAL-TESTS.md`.

## Source and checkpoints

Intake main was `e376edd06ef5416a61dbdeb195a496d0c8812784`, tree
`64c07900c501678b578cdc1d8e7889460d765ac7`. Its clean-source packaging correction
passed [run 47967650934](https://github.com/techrote/CYD-WANDER/actions/runs/47967650934).
The earlier packaging failure remains in `NEGATIVE-RESULTS.md`.

The first integrated expansion checkpoint was
`b7c3da1b3f568fe5ddb956901e8678b6cb208eb4`, tree
`e911a5c07c58ee883fd12a28a3ed06971ec5bc4c`, in
[Draft PR 1](https://github.com/techrote/CYD-WANDER/pull/1). It joins the actual
mechanics, terrain and embedded/UI specialist checkpoints. Subsequent correction
and delivery commits remain part of that draft; package manifests bind each
archive to its exact source rather than to a moving branch name.

## First integrated execution

| Layer | Executed result at b7c3da1 | Scope |
| --- | --- | --- |
| Campaign | PASS 19,731 | Original branch orders, original ending/postgame, bounds and semantic saves |
| Continuation | PASS 108,904 | Both new branch orders, optional-free/all-keepsake endings, physical input, interrupted sequences and postgame |
| Original Game witness | PASS 37,577 | All original sites and keepsakes, actual route travel, save/resume and input fences |
| Migration | PASS 9,895 | Genuine old fixtures, mixed 96/144 slots, wrap, torn/corrupt/semantic cases, atomic recovery exports |
| Unchanged old decoder | PASS 12 cases | Original fixtures and deliberate v1 exports accepted; current v2 records rejected |
| Narrative | PASS 203 layouts | All 54 bounded journal pages, live events and instrument text |
| Restoration model | PASS 6,449 | All 9 valve combinations in both orders, note prefixes, locked controls and round trips |
| Journal | PASS 9,745 | All 1152 single-bit record corruptions, all truncations, CRC/semantics, wrap and previous-slot recovery |
| UI | PASS 15,840 comparisons | Guarded split spans, both atlases, three-choice instruments, original ending golden and distinct new ending |
| World | PASS 44,580 | 24 original RGB565 goldens, authored routes, joined-thread projection parity, calm invariants and restoration reversal |
| Packaging tools | PASS 16 | Stale/tampered output/source and package checks |
| Hosted firmware | PASS | Pinned build and complete clean-source package; separate from physical acceptance |
| Hosted whole run | FAILED | ASan allocation-trap harness mismatch and browser fixture integer overflow; both retained and corrected separately |

Native and real-browser campaign witnesses use ordinary movement, menu and
context inputs. They do not assign progression flags or teleport the player.
The browser witness accelerates fixed simulation ticks while applying the same
held-key controller. Authoring previews use explicitly labelled world fixtures;
those images are not represented as gameplay witnesses.

## Corrections and ongoing candidate gate

The first ASan run exposed missing nothrow forms in the test's allocation hooks.
Those hooks were corrected and the 480-frame test passed with
`alloc_dealloc_mismatch=1`. The first browser recovery harness failed when Python
attempted to encode `0x100000000` after a legacy wrap fixture; the fixture now
uses uint32 wrapping. The complete real Firefox 153.0 run subsequently passed
135 checks, both expeditions and mid-sequence fresh-WASM reloads, with zero HTTP
requests and zero page errors. These reruns do not relabel the first failed run.

Independent storage review added 2,192 passing ASan/UBSan checks covering both
mixed-version slot orders, wrap/ties/half-range ambiguity, full-size residual
overwrite cuts during upgrade, output aliasing and atomic failure. It found no
runtime codec defect. ASan and UBSan are used with `detect_leaks=0`; there is no
LeakSanitizer claim in this environment or in the corresponding configured job.

Final combined-source browser, sanitizer, serial-transfer, archive extraction
and firmware results will be recorded after the remaining focused corrections.
No local result for a different source or old artifact substitutes for that gate.

## Resource evidence at the first integrated checkpoint

The pinned classic-target build reported 25,288 bytes static RAM and 528,753
bytes application flash against 1,310,720 bytes, versus 25,248 and 513,329 at intake.
The delivered application image is 529,120 bytes; image headers account for the
difference from PlatformIO's reported application usage.

A data-only Xtensa GCC 8.4.0 layout probe establishes target ABI sizes without
claiming target execution: Game 103,216 bytes including World/arena, World 101,904,
Campaign 140, Progress 48, UiModel 116 and the terrain scene object 80. Game grew 64
bytes from intake; the 101,376-byte arena and two 5,120-byte DMA strips are unchanged.
The largest explicit heap request is the Game owner. The known persistent heap
requests total 117,632 bytes including its scene, strips and 4,096-byte worker stack;
region change temporarily requests another 80-byte scene object. Do not count the
arena twice or interpret this floor as total runtime usage.

Framework/display/NVS allocations, task-control blocks, loop/other task stacks,
allocator metadata, live heap fragmentation, largest free blocks and DMA timing
remain physical measurements. Save/load adapter arrays use 416 bytes on their
stack before nested codec frames and compiler spills. The serial transfer addition
is accounted separately in the final resource report.

Host profiling separates projection, terrain rows, UI overlay, a bounded strip
pipeline with a discard sink, terrain generation and moving fixed ticks. The
reference mode is 320×240 stationary calm at fixed seed/pose. Twelve matched
original scenes have equal RGB565 hashes; all four new reaches have entry and
mid-route measurements. Shared-host scheduling noise precludes a firm speedup
claim. Neither these microseconds nor browser timing are physical CYD FPS.

## Reproduce

```sh
python tools/build.py host
ASAN_OPTIONS=detect_leaks=0 python tools/build.py host --sanitize
python tools/verify_legacy_compatibility.py
python -m unittest discover -s tools -p 'test_*.py'
build/native/continuation_test build/game-preview
python tools/gallery.py --input build/game-preview --output build/game-gallery --ordinary-input
python tools/preview_worlds.py
python tools/build.py web
python tools/test_browser.py --campaign
python tools/test_browser.py --browser firefox --campaign
python -m platformio run -e cyd -j 2
python tools/firmware_resources.py
python tools/package_browser.py
python tools/package_firmware.py
```

Use pinned Emscripten 3.1.74, PlatformIO 6.1.18 and Playwright 1.62.0. Full history
is needed for the unchanged old-reader check. The CI workflow also measures the
intake source, inspects extracted archives and launches the extracted browser
package. Clean-source packaging has no dirty-source qualification override.
