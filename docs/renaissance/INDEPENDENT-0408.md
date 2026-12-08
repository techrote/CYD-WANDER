# Independent review of frozen gameplay candidate 0408

**Disposition: experimental / Draft / HOLD.** Specialist B independently replayed the combined game, tested the production save-transfer dispatcher, downloaded and inspected both hosted packages, and launched the extracted browser package. The checks below pass for this exact candidate. They do not qualify a later package or replace physical CYD evaluation.

Source commit: `0408f814d9823e40ca849dd20b6211284867ee43`  
Source tree: `b5f2b0c898bf4eeff938feaf09d1159606eafa31`  
Independent execution checkout: clean detached worktree. Main/base remains `e376edd06ef5416a61dbdeb195a496d0c8812784`.

## Gameplay and production transfer review

The complete native ordinary-input witness passed **108,904 checks** against the clean combined source. It traverses the original and expanded branch orders, optional-free completion, all keepsakes, all new instruments, expanded homecoming, reversible flow, interrupted sequences and save/reload at several nontrivial positions. Movement and contextual controls own progression. This run did not request captures; the larger capture-enabled count includes additional file and manifest checks. See [native provenance](independent-0408/native-provenance.json) and the [actual playthrough log](independent-0408/ordinary-playthrough.log).

The production serial dispatcher harness passed **2,720 checks with ASan/UBSan**, using the actual ESP32 functions and UART loop extracted from this source. It verifies deadline ordering before and between bytes, the 64-byte drain bound, discard/recovery, NVS failure handling, held-touch release fencing, and mixed-format sequence wrap. Clock, UART and NVS are fake boundaries; the parser, game, storage and dispatch logic are production C++. LeakSanitizer was disabled. See the [actual sanitizer log](independent-0408/serial-sanitizer.log).

Earlier independent review reproduced two defects: an overdue newline could commit before the old timeout check, and a backup handshake could complete a pending import. Both are corrected in this candidate and their original failing witnesses remain in [SERIAL-REVIEW.md](SERIAL-REVIEW.md). Cleanup failure after an NVS write is reported honestly as an import that may load on restart; the harness does not claim rollback if storage removal also fails. Physical UART and power-cut behavior remain unrun.

Final source inspection found no additional gameplay blocker. Foundry hints now agree with the physical reservoir, dry cooling run and FULL/DIVERT combination. New Journey preserves the configured player settings. Earlier world review and the accepted/rejected Verdant restoration images are retained in the [authored gallery](../continuation/gallery/README.md).

## Downloaded packages and exact inventory

Both packages were downloaded independently from Actions run `48143755175`; they were not copied from the packaging specialist's local outputs.

| Package | Artifact | Inner ZIP | Bytes | SHA-256 |
|---|---|---|---:|---|
| CYD firmware | [16205638221](https://github.com/techrote/CYD-WANDER/actions/runs/48143755175/artifacts/16205638221) | `CYD-WANDER-0408f814d982.zip` | 6,140,369 | `4e8394ead9011f7c7134fafe8fecdbe48f1bf95f466cf516fc004a34dea46312` |
| Offline browser | [16208147165](https://github.com/techrote/CYD-WANDER/actions/runs/48143755175/artifacts/16208147165) | `CYD-WANDER-Browser-0408f814d982.zip` | 129,124 | `5c36ca592a79b781ba890237df9164fe5bc32a42310d658457477110ef4f6307` |

The exact candidate's archive inspector accepted **23 manifest-verified firmware files plus the manifest**, and **17 manifest-verified browser files plus the manifest**. It confirmed exact inventories, clean source commit/tree and build-receipt output hashes. The browser includes embedded WASM in `wander.js`, the offline launcher, notices, verification and journal-transfer tools. See [firmware inspection](independent-0408/firmware-inspection.json) and [browser inspection](independent-0408/browser-inspection.json).

An additional independent check compared every regular member of the firmware's `source.tar.gz` with `git ls-tree -rz` of the exact commit, using each file's Git blob hash. **All 168 files match; no file is missing, extra or changed.** See [full source-tree verification](independent-0408/source-tree-verification.json).

The flash scripts require an explicit port and retain the expected offsets: bootloader `0x1000`, partitions `0x8000`, boot application `0xe000`, application `0x10000`. They were inspected, not executed. The Windows launchers contain actual CRLF bytes and quote their paths; no Windows execution is claimed.

## Independently extracted offline browser

Local **Firefox 153.0 passed all 21 extracted-package interaction checks**, loading the independently downloaded browser ZIP through a `file:` URL. There were **zero HTTP requests and zero page errors**. The checks include keyboard and scaled touchscreen motion, title/help/pause transitions, blur cancellation, narrow layout, backup/restore, rejected-import atomicity, previous-slot recovery, unavailable storage, fullscreen and persistence across a fresh WASM instance. The narrow screenshot was visually inspected: the controls fit the viewport and the paused game is legible. See [the complete browser report](independent-0408/firefox-extracted.json).

This extracted run is explicitly **not a complete browser campaign witness**. The complete campaign above was independently replayed natively. Parent/specialist C separately own the hosted Chromium and Firefox complete campaign evidence. Local Chromium was not independently run here.

Browser build-input fingerprint: `3d7afe18d55f0cc063f1f07164da135b29441cef30f4df107319b5a431c3f007`. The browser report records exact hashes for `index.html`, `app.js`, `wander.js` and the test driver.

## Resource and matched-scene review

The downloaded target resource report records **25,480 bytes linked static DRAM**, a **534,496-byte firmware image**, and a **1,310,720-byte application partition**. The target-compiled object layout retains the **101,376-byte terrain arena**, **10,240-byte DMA-strip pair** and requested **4,096-byte projection-worker stack**. `Game`, including its arena, is 103,216 bytes. Known persistent heap requests total 118,144 bytes; this excludes framework/driver allocations, scheduler structures, other stacks, allocator overhead and physical fragmentation. These are linked-file and target-ABI measurements, not runtime board telemetry. See [the extracted resource summary](independent-0408/resource-summary.json).

Independent assertions against specialist C's final host profiles confirm that all **12 matched original scenes** retain their exact seed, pose, scene hash, terrain RGB565 hash and terrain-plus-UI RGB565 hash. The **28 candidate scenes** cover those originals plus four new reaches at two poses in dormant/restored states. Every scene uses 101,376 arena bytes, and every moving-tick case advances 1,024 Q8 units across the measured batch. The strip test uses a CPU sink with no LCD transfer. Host timing is noisy; no physical FPS or speedup is inferred. See [profile verification and input hashes](independent-0408/profile-verification.json).

## Remaining qualification and preserved negative evidence

The 0408 hosted native workflow reached a **gallery-tool CLI integration failure**: an older merged `tools/gallery.py` omitted the `--ordinary-input` interface. The game/runtime checks preceding that step do not turn the whole workflow green. Specialist C supplied a tooling correction for the final follow-up commit. This report preserves the failure and does not claim that 0408 passed every hosted gate.

An inherited mobile-page copy defect was also observed: hiding the headline's line breaks joins `waiting` and `to`. It does not obscure or disable game controls; it was reported as a nonblocking presentation issue. No runtime edits were made during this final review.

Later docs/tool changes require newly identified packages and fresh archive verification. Board identification, colour/orientation, touch calibration and latency, sustained frame time, DMA ownership, touch poll gaps, free/minimum/largest heap and power-loss recovery remain owner-run physical tests. Windows launcher execution, actual UART transfer and LeakSanitizer remain unrun here. No merge, Ready promotion, release or physical acceptance is implied.
