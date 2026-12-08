# Lantern Atlas Renaissance 001 — qualification

**Experimental / Draft / HOLD.** The original six-reach expedition and the
four-reach Far Lanterns continuation are implemented and have complete
ordinary-input witnesses. This report records the frozen runtime candidate
`0408f814d9823e40ca849dd20b6211284867ee43`, tree
`b5f2b0c898bf4eeff938feaf09d1159606eafa31`. Physical CYD acceptance is **unrun**.
The original qualification remains in [../QUALIFICATION.md](../QUALIFICATION.md);
negative results remain in [NEGATIVE-RESULTS.md](NEGATIVE-RESULTS.md).

The subsequent delivery changes restore the gallery command-line adapter, add
documentation/evidence and correct whitespace in the surrounding browser heading.
Game, terrain and firmware inputs remain unchanged. The HTML-only correction
gets its own browser receipt and offline checks; earlier browser input fingerprints
below identify their specific builds rather than the corrected page.
Each delivered ZIP has its own exact source commit/tree, clean-source receipt and
inventory. [Draft PR 1](https://github.com/techrote/CYD-WANDER/pull/1) records the
final delivery commit, complete hosted gate and downloadable artifact identities;
the final evidence bundle also records those identities. A historical passing
package is not a substitute for the final-head package.

## Source and independent work

Intake main was `e376edd06ef5416a61dbdeb195a496d0c8812784`, tree
`64c07900c501678b578cdc1d8e7889460d765ac7`. Its clean-source packaging correction
passed [run 47967650934](https://github.com/techrote/CYD-WANDER/actions/runs/47967650934).
The preceding cache failure in run 47966951016 remains a failed delivery.
[INTAKE.md](INTAKE.md) records the read-only donor identities and baseline replay.
Neither CYD-WANDERER nor CYD-VISI0NS was modified.

Exactly three actual specialists implemented and tested the mechanics,
terrain/content, and embedded/UI/delivery tracks. Their recoverable commits were
joined at `b7c3da1b3f568fe5ddb956901e8678b6cb208eb4`; corrections and independent
review were integrated at `0408f814d9823e40ca849dd20b6211284867ee43`.
[The independent candidate review](INDEPENDENT-0408.md) includes separate archive
downloads, every archived Git source blob and an extracted offline launch.
The parent separately reviewed save migration, state/input invariants, actual
frames, integration and delivery. The terrain specialist independently reviewed
production serial-dispatch code and found two ordering defects;
[SERIAL-REVIEW.md](SERIAL-REVIEW.md) preserves failing-before and passing-after
production-function tests. This is independent work within the four-agent team,
not external owner or physical-board qualification.

## Playable scope and witnesses

The original IDs 0–5, both branch orders, 18 surveys, six optional keepsakes, six
beacons, shore homecoming, ending and free postgame remain intact. Completed saves
can opt into Far Lanterns without replaying the original objectives. The new IDs
6–9 have four terrain recipes, authored bounded routes, 12 sites, four optional
keepsakes, four beacons, 22 additional journal pages and a separate homecoming.
All 54 journal pages and their live instrument/event layouts are bounded.

The continuation has three stateful interaction patterns: comparing authored
bearing records, independently routing and explicitly testing two reversible
valves, and remembering a correct three-note prefix. Wrong answers do not impose
time pressure or erase a correct prefix. Foundry and Verdant may be visited in
either order; optional items never block either ending. Terrain restoration
comes from validated persistent state, separately from ambient time. The first
ending remains complete when the second expedition is unfinished.

Native and browser witnesses reach sites through ordinary held movement, steering,
menu selection and contextual input. They do not assign player positions or
progress flags. Both include nontrivial save/reload and complete both journeys.
The deterministic browser witness accelerates simulation ticks while applying
ordinary controls; its duration is not a human play-time measurement. A separate
real-time WASM travel recording uses ordinary held keys. Explicit renderer fixtures
and authored route maps are labelled as such and are not gameplay witnesses.

The final native witness produces 78 actual 320×240 RGB565-derived captures
and passes 109,139 checks when capture/manifest checks are included.
[The selected gallery](gallery/README.md) includes entries, mechanism states and
the new ending, with exact poses, state and source identity. The full native
gallery, browser captures, traces and input witnesses accompany the evidence.
[The authored gallery](../continuation/gallery/README.md) additionally retains
approach studies and a rejected Verdant composition.

## Native, save and input results

The following executed on the frozen runtime with normal native builds and
ASan/UBSan unless a row states another scope. Logs are under
[evidence/](evidence/). Counts are assertion executions, not counts of distinct
player scenarios.

| Layer | Executed result | Scope |
| --- | --- | --- |
| Campaign | PASS 19,728 | Original unlocks/branch orders, optional-free/all-keepsake completion, semantic bounds, original ending/postgame |
| Continuation | PASS 108,904 | Both new branch orders, all mechanisms, normal travel, wrong/reversible choices, interrupted/restored prefixes and revisits |
| Original Game witness | PASS 37,965 | All original sites/keepsakes, save/resume, bounds, menu/release fences, new-journey comfort settings retained |
| Migration | PASS 9,895 | Genuine v1 fixtures, mixed 96/144-byte slots, atomic current/legacy export and invalid imports |
| Unchanged old decoder | PASS 12 cases | Exact intake decoder accepts original fixtures and deliberate v1 recovery exports; rejects full new records |
| Independent storage | PASS 2,192 | Mixed-version slot orders, wrap/ties/half-range, upgrade overwrite cuts, output aliasing and atomic failure |
| Journal | PASS 9,745 | All 1,152 single-bit record corruptions, all truncation lengths, repaired-CRC semantic invalidity and previous-slot recovery |
| Serial parser | PASS 148,267 | Fixed-capacity framing, old/current records, malformed/overflow input, reset and bounded state |
| Production serial dispatch | PASS 2,720 | Actual firmware functions with simulated clock/UART/NVS: late newline, 64-byte drain, pending-import backup, persistence/cleanup failures, active-slot isolation and wrap |
| Serial CLI | PASS 15 tests | Command construction, safe sync handshake, CRC/framing, port/reset flags and overwrite rules; simulated transport |
| Narrative | PASS 203 layouts | All 54 journal pages plus live event/instrument text |
| Restoration model | PASS 6,220 checks / 211 layouts | All nine valve combinations in both orders, remembered prefixes, locked restoration and round trips |
| UI | PASS 15,840 comparisons | Guarded full-row/split-span parity, clipping, both atlases/instruments, original ending golden and distinct new ending |
| World | PASS 44,620 | 24 exact original RGB565 goldens, content/route bounds, real joined-thread projection parity, calm invariants and restoration reversal/revisit |
| Allocation checks | PASS 480 full frames across ten reaches | No intercepted C++ new/new[] in tick/projection/overlay/render/parser paths; failed scene allocation leaves load/new journey atomic |
| Packaging tools | PASS 16 tests | Dirty/stale-source refusal, tampered output/receipts, inventory and integrity |

The allocation interception does not observe every framework `malloc` or physical
heap behavior. ASan and UBSan run with `ASAN_OPTIONS=detect_leaks=0`;
alloc/dealloc mismatch checking remains enabled. **LeakSanitizer coverage is not
claimed.**

The endurance scenario first completes both journeys through ordinary input and
then executes 360,000 additional 17 ms updates: **102 simulated minutes**,
367,200 simulation ticks, 3,000 full rendered frames, 240 save/reload cycles,
360 menu/settings visits, 120 region visits and 360 boundary reversals. Normal
and sanitized runs produced the same RGB565 digest `4166951387260755874`.
This accelerated host test is not 102 minutes of wall-clock or device endurance.

## Real browser and clean-package results

At runtime candidate `0408f814`, [hosted run 48143755175](https://github.com/techrote/CYD-WANDER/actions/runs/48143755175)
executed:

| Browser | Complete source-built campaign suite | Extracted offline ZIP launch | Network/page errors |
| --- | --- | --- | --- |
| Chromium 151.0.7922.34 | PASS 139/139 | PASS 21/21 | Zero HTTP requests / zero page errors |
| Firefox 153.0 | PASS 139/139 | PASS 21/21 | Zero HTTP requests / zero page errors |

The campaign suites include original and expanded completion, fresh-WASM reloads,
legacy import/recovery, journal export, held-key release isolation, drag rejection,
focus loss, atlas/context controls and narrow layout coordinates. A separate fresh
390×844 context uses the actual browser touchscreen API to start, walk, stop and
pause; this is not physical resistive-panel validation. Local Firefox also passed
139/139.

The runtime browser input fingerprint is
`3d7afe18d55f0cc063f1f07164da135b29441cef30f4df107319b5a431c3f007`.
The firmware input fingerprint is
`0b7118cf216b19bb4c61c46821d7c0410dfadbe740785b1262a70d7bb34c1240`.
Receipts enumerate all input/output hashes. Inner game ZIPs are separately
identified from GitHub's outer artifact ZIPs. Independent inspection downloads,
extracts and checks exact inventories and receipt hashes; the browser is launched
from the extracted `file://` package with no server or network assets.

The same run's firmware job passed pinned compilation, linked resource gates,
complete clean-source packaging and extracted inventory inspection. **Its native
job failed** after successful gameplay/legacy/serial tests because integration had
replaced `tools/gallery.py` with an older interface lacking `--ordinary-input`.
That failed run did not execute later sanitizer/profile steps. The complete
adapter was restored and actually converted all 78 final-runtime frames; the
subsequent full final-head CI gate is reported separately in PR 1 and the delivery
evidence. Local full native/sanitizer/profile results above are independently
executed evidence, not a relabelling of that failed hosted run.

The corrected checkpoint `8860cdf49c13e643ee78ae36a4929e80e5851412`, tree
`0da5fdd7c81d1c1c0388988a7af5a0c650142c75`, passed the complete hosted gate in
[run 48147206503](https://github.com/techrote/CYD-WANDER/actions/runs/48147206503):
native gameplay, gallery, ASan/UBSan, serial dispatch, packaging tests, all
matched profiles, both complete browser suites and extracted launches, and
firmware compile/resource/package inspection. Its 78 native PNGs are byte-exact
with the frozen-runtime captures. Independent archive review matched all 213
source files to that commit and passed another extracted Firefox 21-check run.
The final narrow-heading correction does not reuse these ZIPs as its deliverables;
the final source receives newly identified builds, receipts and archive checks.

## Resources, remaining obligations and disposition

[PERFORMANCE.md](PERFORMANCE.md) gives exact linked/ABI memory, matched-image timing
methodology and all four new-reach measurements. At the frozen runtime, the pinned
target reports 25,480 bytes static DRAM, 534,125 bytes application usage and a
534,496-byte application image against a 1,310,720-byte partition. The
101,376-byte arena, two 5,120-byte DMA strips, 240 MHz CPU and 40 MHz LCD SPI path
are preserved. No PSRAM or full device RGB565 framebuffer was added.

Completed obligations include integrated content, both campaign witnesses,
legacy migration and explicit older-reader recovery, state corruption/transaction
checks, input/render invariants, clean firmware/browser builds, measured host
reference profiles, actual-frame galleries and owner instructions. Corrected
failures and unsupported local execution attempts remain in
[NEGATIVE-RESULTS.md](NEGATIVE-RESULTS.md).

**Unrun:** LCD color/orientation, physical touch calibration/accuracy and latency,
sustained CYD frame time, real worker/strip/DMA timing, runtime minimum heap/largest
free blocks/fragmentation, physical stack watermarks, USB/reset-line behavior and
NVS power-loss recovery. [PHYSICAL-TESTS.md](PHYSICAL-TESTS.md) is the owner matrix.
Windows launcher execution and physical UART transfer also remain unrun.
The inherited narrow-page headline spacing defect is retained in the independent
review and corrected in final delivery. No board or serial port was opened or
flashed. No owner acceptance, merge, Ready
promotion or public release is inferred.

## Reproduce

```sh
python tools/build.py host
ASAN_OPTIONS=detect_leaks=0 python tools/build.py host --sanitize
python tools/verify_legacy_compatibility.py
python tests/serial_dispatch_test.py
ASAN_OPTIONS=detect_leaks=0 python tests/serial_dispatch_test.py --sanitize
python tests/journal_transfer_cli_test.py
python -m unittest discover -s tools -p 'test_*.py'
build/native/continuation_test build/game-preview
python tools/gallery.py --input build/game-preview --output build/game-gallery --ordinary-input
python tools/preview_worlds.py
python tools/profile_runtime.py --output build/profiles/candidate.json --samples 64
python tools/build.py web
python tools/test_browser.py --campaign
python tools/test_browser.py --browser firefox --campaign
python -m platformio run -e cyd -j 2
python tools/firmware_resources.py
python tools/package_browser.py
python tools/package_firmware.py
```

Use Emscripten 3.1.74, PlatformIO 6.1.18 and Playwright 1.62.0. Full Git history is
needed for the unchanged old-reader check. CI also profiles intake source,
inspects extracted archives and launches both browsers from the extracted package.
Clean-source packaging has no dirty-source qualification override. The optional
serial-transfer tool uses pyserial 3.5; the running browser game has no external
runtime dependency.
