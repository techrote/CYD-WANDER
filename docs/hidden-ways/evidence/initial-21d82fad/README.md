# Initial published successor: independent review

This evidence belongs to initial Draft PR #2 head
`21d82fad15ded6caa92c9ad498e60d88306ec286`, tree
`de8658eefdd876457dfc4b94ab1400f4c7dfd9fb`. Specialist B fetched the actual remote
commit and confirmed that its tree equals the integrated local `6454a21c` tree.
It does not qualify a later head or establish physical board acceptance.

## Actual hosted outcome

[Push run 48172484877](https://github.com/techrote/CYD-WANDER/actions/runs/48172484877)
completed with a browser failure. The independently retrieved
[job records](workflow-jobs.json) and [artifact records](workflow-artifacts.json)
retain each step and artifact identity.

| Lane | Actual result | Boundary |
| --- | --- | --- |
| Native | Success | Gameplay/renderer, sanitizer, packaging tools and matched performance steps succeeded at this head |
| Firmware | Success | Pinned compilation, target resource report, complete flash package and hosted extraction passed |
| Chromium | Success | Full browser campaign and recovery step succeeded |
| Firefox | Failure | Final actual touchscreen map step timed out; no Firefox pass is claimed |
| Browser ZIP and extracted browser | Skipped | These steps followed the failing Firefox step; no browser package was produced by this run |

The [complete downloaded browser job log](browser-job-147853786369.log) retains
the successful Chromium report and Firefox traceback. Firefox timed out in
`tools/browser_hidden.py` line 371 while waiting for local-map screen 11 after
two closely spaced actual touchscreen taps. The controller activates Pause on
pointer release and requires a subsequent ordinary frame to observe release
before accepting another contact. The witness is being corrected to await
ordinary animation frames and recompute canvas bounds; that correction is not
present in this initial-head evidence. The release fence is retained.

## Independently downloaded firmware package

[Actual firmware artifact 16222872528](https://github.com/techrote/CYD-WANDER/actions/runs/48172484877/artifacts/16222872528)
was downloaded independently through GitHub, extracted, and checked with
`tools/inspect_archive.py` and `tools/verify_package_source.py`. The second
command compared all receipt inputs and source-archive paths, bytes and
executable modes against the independently fetched Git commit.

| Item | Verified value |
| --- | --- |
| Outer artifact bytes | 9,554,632 |
| Outer artifact SHA-256 | `9027814a2aa05eca998668eb3ae31378d5e1de83f25fe555b8b1a5483b328deb` |
| Inner ZIP | `CYD-WANDER-21d82fad15de.zip` |
| Inner ZIP bytes | 9,616,521 |
| Inner ZIP SHA-256 | `b84c77a3076eeee0f257fec31456459746ca250123e3e606c69192ed9f801357` |
| Exact inventory | 27 manifest-listed files; no omitted or unexpected entries |
| Compiled receipt inputs | 39 matched independent Git blobs |
| Embedded source archive | 520 files and modes matched independent Git |
| Flash segments | `0x1000` bootloader, `0x8000` partitions, `0xe000` boot application, `0x10000` firmware |
| Application partition | 1,310,720 bytes |
| Firmware binary | 558,272 bytes; `ca842f543b7f7a36b37cd4bf170e65f631a77e46a7e31852546ab4fadcbb49a0` |
| Firmware ELF | 14,021,672 bytes; `f043d75b792f4e89b971b125626a1438a7e9d49c7483f315b8c42eaebaa6680c` |

The full [inventory check](firmware-inspection.json), [Git comparison](firmware-git-source.json),
[manifest](firmware-manifest.json), [build receipt](firmware-build-receipt.json)
and [target resource report](firmware-resource-report.json) are preserved.
The [review receipt](review-receipt.json) binds these retained files to their
byte lengths and hashes. The source-bound ZIP itself remains the initial
artifact; it is not renamed or advertised as a later candidate.

## Target resource scope

The actual target-compiled layout and linked ELF report gives `Game` 103,344
bytes, terrain arena 101,376 bytes, two DMA strips totalling 10,240 bytes,
static DRAM 25,512 bytes and explicit persistent heap requests of 118,280 bytes.
The worker stack request remains 4,096 bytes and the additional bounded scene
object at region transition is 88 bytes. Save/load local arrays are 512 bytes
each before nested frames and compiler spills.

These are linked or target-compiled measurements. Framework allocations,
real free/minimum/largest-block heap, task stack high-water values, LCD DMA
timing, physical touch and displayed frame rate were not measured. No serial
port, board flash, reset or NVS operation was performed.
