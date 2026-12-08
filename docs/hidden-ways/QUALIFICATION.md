# Hidden Ways — qualification and delivery status

**Experimental / Draft / HOLD.** This is the cumulative successor to the retained
Lantern Atlas/Far Lanterns implementation. No merge, Ready transition, public
release or physical acceptance is authorised. This record separates executed
development checkpoints from the final source, package and hardware gates.

## Preserved baseline and new scope

The qualified predecessor is commit
`3254d833604b06a920aeffe15b0194da48108d91`, tree
`9b2dd7202f1c742aa6ca06b892bbbeddea493ba1`, retained through
[Draft PR 1](https://github.com/techrote/CYD-WANDER/pull/1) and successful
[run 48148594875](https://github.com/techrote/CYD-WANDER/actions/runs/48148594875).
Its actual browser and firmware packages remain two-journey deliverables. They
are not renamed or admitted as Hidden Ways packages. The earlier
[qualification](../renaissance/QUALIFICATION.md), [performance](../renaissance/PERFORMANCE.md)
and [adverse results](../renaissance/NEGATIVE-RESULTS.md) remain historical evidence.

Hidden Ways appends regions 10–13: Broken Meridian, Copperglass Delta, Ashen
Signal Works and The Last Crossing. It adds continuous physical route choices,
optional spurs, reconnections, opened shortcuts, 21 sites and a third ending.
Delta and Works are independent middle branches. Eight optional record/keepsake
finds are excluded from ending prerequisites. Earlier IDs, journeys, instrument
meanings, endings and journal entries remain available.

The [authoring contract](AUTHORING.md) maps content, terrain and graph ownership.
The [save contract](SAVE-FORMAT.md) documents v1/v2 decoding, the 160-byte v3
payload / 176-byte journal, exact validation, mixed-slot recovery and deliberate
original-only/Far-Lanterns-only exports. Public restore accepts complete
96-, 144- or 176-byte journals; old binaries do not read full v3 records.

## Retained checkpoint evidence

Counts below are assertion executions, not counts of distinct player scenarios.
They belong to the identified snapshot; they are not an assertion that a later
cumulative head passed all checks.

| Checkpoint | Executed result | Retained evidence and scope |
| --- | --- | --- |
| Cumulative runtime `d52e9ef1428bc7f2776b2d6b3b34ba58d42803ae`, tree `3a2626782703774a80803a61b38ddf924d0b3fc6` | **All 18 native executables**, **all 18 ASan/UBSan executables** with leak detection disabled, and **21 Python tests passed** | [Runtime handoff](evidence/A-RUNTIME.md), [source/log receipt](evidence/a-runtime-receipt.json), [native log](evidence/a-final-host.log), [sanitizer log](evidence/a-final-asan-ubsan-no-lsan.log) and [tools log](evidence/a-final-tools.log) |
| Same cumulative runtime | **212,509 ordinary-input assertions**, **831,793 route checks**, **8,025 mechanism matrix checks** | Both three-journey orders; all authored graph positions and gates; 111 full save round trips, 25 repaired-CRC semantic rejections and 1,280 raw payload mutations. State fixtures remain distinct from playthroughs. |
| Same cumulative runtime | **23,186 v3 storage checks**, **18,240 UI row/span comparisons**, **346 layouts/77 journal pages** | Five genuine predecessor v2 states, all version pairs, torn upgrades and explicit Far export; native text, local maps and held-input fences |
| Same cumulative runtime | **3,360 full frames across 14 reaches without intercepted C++ allocations**; **142.8 simulated minutes** of retained-state soak | 504,000 update calls, 514,080 fixed ticks, 4,200 rendered frames, 336 reloads and 168 region visits. Native soak loop was 5,940 ms host wall time; this is not physical endurance or CYD FPS. |
| Clean `7ca6450e84358a15e97ac94415ae942602840cdc`, tree `023f96984bec720e87ffa1bfee52c890ca41b16b` | Native ordinary input: **213,053 assertions passed** | [Log and gallery](gameplay/README.md): two fresh three-journey chains, opposite middle orders, optional-free/all-discoveries, wrong configurations, saved interruption, route reconnection, hints off, calm mode and all three endings |
| Same gameplay snapshot | **186 native frames**, including 106 Hidden frames; **10,711 recorded graph-driver steps** | [Source/output receipt](gameplay/source-receipt.json), [state manifest](gameplay/manifest.csv) and [input trace](gameplay/graph-driver-key-input.csv); actual Game HUD and ordinary controls |
| Terrain inputs at clean `c517d207f828ad955c6c24ca8ebc076eb59ab921` | **682,573 hidden-world checks passed** | [Log](evidence/world-test.log): open edges/lateral extremes/configurations, real terrain clearance, gentle forward/reverse movement, worker/span/calm/revisit/reversal and 32 independent Far Lanterns RGB565 references |
| Same terrain/game inputs | **44,620 retained world checks passed** | [Log](evidence/legacy-world-test.log): 24 original RGB565 goldens plus original/Far renderer contracts |
| Same terrain/game inputs after capture-tool-only commit `7ca6450` | **682,573 ASan/UBSan checks passed** | [Log](evidence/world-sanitize.log), explicitly with `ASAN_OPTIONS=detect_leaks=0`; LeakSanitizer coverage is not claimed |
| Clean `c517d20` terrain authoring snapshot | **83 terrain fixtures and eight maps generated** | [Receipt and review](gallery/README.md); explicit renderer fixtures are separate from the input playthrough |
| Source-built browser `383b7c69fe14c115cfce973fbf4e2a3efdffc503` | **Firefox 153.0: 11 independent upgrade/entry/route checks passed** | [Actual browser review](browser-review-383/README.md): genuine completed v2 import, third-atlas entry, physical fork, local map, blur, narrow layout and v3 download; zero page errors/network. This is an interim source build, not final extracted-package qualification. |

The gallery preserves matched before/intermediate/after mechanism views and the
[rejected Meridian first-fork composition](review/README.md). A nearby ridge
made a valid lane look blocked. The corrected shoulder taper was checked at the
same ordinary-input pose and rerun through both terrain suites. Another review
prevented numeric relay defaults from lighting an uninspected Works line, and
instrument bodies were shortened to the real three-line panel limit.

The later cumulative runtime includes the nested local-map return-context fix
and its reruns. The earlier gallery remains bound to its actual capture source.
The [default sanitizer failure](evidence/a-cumulative-sanitize.log) records this
host's LeakSanitizer/ptrace limitation beside the separate passing address/UB
lane. The [initial cumulative native log](evidence/a-cumulative-host.log) and
[recovered hotpath failure](evidence/routes-host-recovered.log) retain old
ten-region fixtures that were corrected to cover all fourteen, with existing
assertions preserved. These outcomes do not replace final hosted admission.

## Final candidate gates

| Gate | Current admission boundary |
| --- | --- |
| Integrated native, sanitizer and Python suites | **Checkpoint passed at `d52e9ef`; final-source hosted admission pending.** The default LeakSanitizer environment failure and separate passing ASan/UBSan lane are retained. |
| Actual Chromium and Firefox campaigns | **Pending final cumulative head.** Exercise all three journeys, ordinary pointer/keyboard controls, focus/resize/narrow layout, maps, save versions and refused persistence. A successful Emscripten compilation does not pass this gate. |
| Projection/resources/performance | **Pending final source report.** Retain reference parity, fixed-capacity/allocation checks, matched workloads and phase/tail timing. Host or WASM speed does not establish CYD FPS. |
| Pinned target linking and package verification | **Pending final cumulative head.** Require partition fit, all four images/offsets, binary/ELF identity and source/build receipts. |
| Exact-head hosted CI | **Pending.** Record the actual workflow and each job result for the final full commit/tree, including adverse results. |
| Actual downloaded browser and firmware ZIPs | **Pending.** Independently download/extract the new artifacts, check complete inventories/bytes/SHA-256/source receipts and play the extracted browser ZIP in both engines. |
| Windows launcher and browser | **Pending where the runner permits.** A launcher smoke and a real browser route are distinct results. |
| Owner board | **Not run.** No port access, reset, flash, UART transfer, NVS write or physical endurance is claimed. Use the [owner matrix](PHYSICAL-TESTS.md). |

### Download identities

No new final artifact identity is asserted in this checkpoint document. Fill
this ledger only from actual successful final-source downloads:

| Edition | Exact source commit/tree | Workflow/artifact link | Inner ZIP, bytes and SHA-256 | Independent extraction/play |
| --- | --- | --- | --- | --- |
| Hidden Ways offline browser | Pending | Pending | Pending | Pending |
| Hidden Ways classic CYD firmware | Pending | Pending | Pending | Pending |

The retained predecessor downloads remain available from its run above. A
recovery source bundle is a recoverable implementation checkpoint; it is not a
browser or flash package.

## Architecture and physical limits

The new reaches retain the **101,376-byte terrain arena**, two **5,120-byte
RGB565 DMA strips**, 60 Hz fixed simulation, stock 240 MHz CPU and 40 MHz LCD
SPI. They add bounded route/mechanism state and immutable content. There is no
device full-frame RGB565 buffer, PSRAM requirement, Wi-Fi or SD dependency.

Final linker static RAM, application bytes, target `sizeof(Game)`, explicit
heap requests, stack requests and unknown framework/physical overhead must be
reported separately. Intermediate target ABI observations are not a final
linked-memory receipt. Real heap, LCD transfer, worker scheduling, touch latency,
power loss and sustained displayed frame time remain unmeasured on the owner's
board.

The workspace suffered a full-disk condition and an execution outage during
integration. Local Git source survived recovery; generated `/tmp` builds did
not. Source was preserved in a separate recovery checkpoint, and affected
captures/builds were regenerated. Pre-outage and post-recovery executions remain
separate evidence. Neither a lost log nor an unfinished browser run becomes a
pass through reconstruction.
