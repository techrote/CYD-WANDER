# Final independent package review: Hidden Ways 6c3a013

**The actual downloadable browser and firmware packages passed this independent
review.** All four jobs in [exact-source run 48175316137](https://github.com/techrote/CYD-WANDER/actions/runs/48175316137)
passed, including the Windows launcher and its separate browser campaign.
Disposition remains **Experimental / Draft / HOLD**. No physical hardware
operation or acceptance is implied.

The reviewed source is `6c3a013c1957daa47b718a858ca4d8a9f75ece2d`, tree
`cc00462366b02fe02903b5cac60c943941e16299`. Specialist B independently fetched
that remote commit, confirmed its tree equals retained local `c02cb0c`, then
downloaded the actual GitHub artifacts. Nothing was rebuilt or relabelled for
this package review. The 21d82fad and 9a2068a packages and their adverse results
remain separately identified historical candidates.

## Downloadable editions

| Edition | Actual Actions artifact | Inner ZIP | Bytes | SHA-256 |
| --- | --- | --- | ---: | --- |
| Offline browser | [16223729492](https://github.com/techrote/CYD-WANDER/actions/runs/48175316137/artifacts/16223729492) | `CYD-WANDER-Browser-6c3a013c1957.zip` | 178,777 | `32288c3176b050d08ef4b26d6f7f3665c4fbe902aa858062528e74f6e7d61e4b` |
| Classic CYD firmware | [16223339954](https://github.com/techrote/CYD-WANDER/actions/runs/48175316137/artifacts/16223339954) | `CYD-WANDER-6c3a013c1957.zip` | 9,725,757 | `961ff6a451b313bd20f29d8a696f93a80f9e54cf47efbc2c17d777021106c0f9` |

For browser play, extract the inner ZIP and open `000PLAY.bat` on Windows, or
open `index.html` directly. The package contains its own scripts and embedded
WASM with no runtime network dependency. Its three journey pages, `L` local
map, journal, full v3 backup and explicit older-era exports are present.

`tools/inspect_archive.py` verified exact inventories: 21 browser payload
files plus its manifest, and 27 firmware payload files plus its manifest.
`tools/verify_package_source.py` independently matched all **40 browser build
inputs**, **39 firmware build inputs**, and all **548 embedded firmware source
files and executable modes** against Git. Build-output identities, complete
flash segments at `0x1000`, `0x8000`, `0xe000` and `0x10000`, and the 1,310,720-byte
application partition passed. The package's own `verify.py` is also retained.

## Actual browser and launcher checks

The independent Firefox 153 run opened this downloaded package through
`file://` and passed **422 checks**, with **zero page errors and zero runtime
network requests**. It completed a fresh three-journey game with all 21 Hidden
Ways sites, then imported a genuine predecessor-produced completed-Far v2
journal and completed the opposite middle-reach order without optional finds.
Wrong mechanism choices, interrupted/resumed branches, storage refusals,
all endings, legacy journal access, postgame travel, physical-release fences
and real single-touchscreen taps opening the local map were exercised.

The full independent report, three witness JSONs and command log are retained
here. `firefox-output-hashes.json` records every independent output file.
Its reported runtime hashes were compared directly with the downloaded ZIP.

Hosted Linux Chromium and Firefox each passed both the built edition and
the extracted offline package. The **separate Windows Chromium 151 route
passed 422 checks**, again with no errors/network requests. The downloaded
[Windows evidence artifact](https://github.com/techrote/CYD-WANDER/actions/runs/48175316137/artifacts/16224511912)
was independently hash-verified and its reports inspected. The actual
`000PLAY.bat` returned exit 0; Windows then reported an `msedge.exe` process
whose command explicitly names the extracted 6c3a013 `index.html`. The
filtered process query took **14.406 seconds** and did not time out. Its
mandatory command match was preserved.

The earlier 9a2068a Windows query timed out at ten seconds, despite a successful
batch return and separate browser campaign. The corrected bounded observer
has now passed in this new run. The original failed log is retained in source.
The earlier Firefox rapid-touch witness race is also retained; its correction
waits ordinary animation frames between released contacts without weakening
the game's release fence.

A separate local Chromium installation could not be downloaded because its
service returned HTTP 403. This review therefore distinguishes independent
local Firefox from the actual hosted Chromium lanes. It does not invent a
local Chromium pass.

## Native-size visual and source review

The [current native artifact](https://github.com/techrote/CYD-WANDER/actions/runs/48175316137/artifacts/16225495195)
contains a clean 6c3a013 capture receipt and an actual **213,069-assertion** input
witness. This review independently checked all **40 capture-source hashes**
and **195 output hashes**. Its **186 gameplay PNGs**, including **106 Hidden
Ways frames**, are byte-identical to the maintained gallery; no old receipt
was renamed. The actual 6c entry sheet and ending were viewed again, and the
unchanged matched mechanism and route frames retain the earlier visual review.

The four reaches have distinct composition: split mineral landmarks, a
stepped delta, an industrial relay yard and a quiet crater plateau. Cards
fit their actual rows. The Delta visibly removes the centre blocker after
channel routing; the Works shows intermediate and restored signal windows.
The causeway and cross-yard connector are solid terrain. The local map uses
double visited lines, dashed closed routes with X marks and a player diamond.
Meridian and Last Crossing console poses chiefly show local status; their
changed crossings are clearest at the opened-route viewpoints. No new
clipping or composition regression was found.

## Resource and physical boundary

The linked target reports **557,901 bytes of application usage** and a
**558,272-byte firmware binary**. Static DRAM is **25,512 bytes**; target
`Game` is **103,344 bytes**, 128 above the qualified predecessor. The terrain
arena remains **101,376 bytes**, and the two 5,120-byte DMA strips total
**10,240 bytes**. Explicit persistent heap requests total **118,280 bytes**;
this is not total runtime memory. The bounded additional scene object at a
region transition is 88 bytes. Firmware BIN and ELF identities are included
in the retained manifest and resource report.

Real LCD colour/orientation, touch behaviour, displayed frame time, runtime
heap/fragmentation, stack high-water values, LCD/worker timing, UART transfer
and NVS power-loss recovery remain owner evaluation gates. No serial port,
reset, flash, NVS write or unattended board operation occurred. The packaged
physical test guide gives the owner the practical evaluation matrix.
