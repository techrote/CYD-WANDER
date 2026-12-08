# Independent review of candidate 9a2068a

This audit records the actual archives from
[run 48174081997](https://github.com/techrote/CYD-WANDER/actions/runs/48174081997),
source `9a2068a58410f474e3df8bc3e4e457bd9d35254a`, tree
`af8e6a1ed3c5e7e3e15b11d503eef86cc69e20e6`. Specialist B independently
downloaded both GitHub artifacts, verified their complete inventories and
build receipts against an independently fetched Git commit, and played the
actual extracted browser package in Firefox. This audit does not qualify a
later source or physical hardware.

## Downloaded identities

| Package | Inner ZIP | Bytes | SHA-256 |
| --- | --- | ---: | --- |
| [Offline browser](https://github.com/techrote/CYD-WANDER/actions/runs/48174081997/artifacts/16223093818) | `CYD-WANDER-Browser-9a2068a58410.zip` | 178,778 | `c47e3e2bd7ed63f771472a7f00d44c285a3e610b726385c70624d492be28a308` |
| [Classic CYD firmware](https://github.com/techrote/CYD-WANDER/actions/runs/48174081997/artifacts/16224550437) | `CYD-WANDER-9a2068a58410.zip` | 9,712,751 | `c5aa4956819561bafb974ffbf06c17cafe1a3375ddf0cfb31ec9fafddedfa07c` |

The browser contains 21 manifest-listed payload files plus its manifest; the
firmware contains 27 payload files plus its manifest. Every byte/hash entry
and build output matched. Forty browser build inputs and 39 firmware build
inputs matched Git. All 546 embedded firmware source-archive files, including
their executable modes, matched the exact commit. Four flash segments and
the 1,310,720-byte application partition were verified without accessing a
serial port. The detailed download, inventory, Git-comparison and resource
JSONs are retained beside this file.

## Actual play and image review

The independent Firefox 153 run passed **422 checks** from an offline `file://`
URL with **zero page errors and zero runtime network requests**. It completed
a fresh three-journey chain with all 21 Hidden Ways sites, imported a genuine
completed Far Lanterns v2 journal, completed the opposite middle-reach order
without optional finds, and exercised restore failures, postgame access,
input fences and real single-touchscreen taps opening the local route map.
`firefox-report.json` and the three complete witness JSONs retain the results;
`firefox-extracted.log` is the actual command output.

The actual current-source native artifact also passed **213,069 gameplay
assertions**. This review checked all 40 source hashes and 195 output hashes
in its receipt. Its **186 gameplay PNGs (106 Hidden Ways)** are byte-identical
to the maintained source-bound gallery. The native run has its own 9a2068a
receipt; the earlier gallery's receipt has not been relabelled. Independent
visual inspection covered four reach entries, all mechanism-card families,
matched before/intermediate/after states, opened causeway, cross-yard route,
single-contact fork and authoritative local map. Findings and file names are
in `native-gallery-review.json`.

## Hosted result and adverse boundaries

Native, firmware and Linux browser jobs passed. Built and extracted Chromium
and Firefox completed their full campaigns. The separate Windows browser
campaign also passed. The Windows launcher observation step failed: its
PowerShell `Get-CimInstance Win32_Process` query exceeded a ten-second timeout.
The batch invocation had already returned; the process observation did not
complete, so **this head has no passing Windows launcher smoke**. The full
genuine job log and step results are retained. A bounded observer correction
requires a new exact source/run/package identity.

An independent local Chromium install was unavailable: the Playwright download
service returned HTTP 403 twice, after which repetitive retries were
interrupted. This audit therefore claims independent local Firefox, together
with the genuine hosted Chromium results, and retains the download failure.

## Resource scope

Actual PlatformIO application usage is **557,901 bytes**; `firmware.bin` is
**558,272 bytes**. Static DRAM is **25,512 bytes**; target `Game` is **103,344
bytes**; the terrain arena is **101,376 bytes** and the two DMA strips total
**10,240 bytes**. Known explicit persistent heap requests total **118,280
bytes**, not total runtime memory. Firmware BIN/ELF bytes are unchanged from
the earlier initial candidate because the game source is unchanged, while
these new archives contain their own 9a2068a source receipts and documents.

Real board LCD/touch, displayed timing, free/minimum/largest-block heap,
stack high-water values, UART transfer and NVS power-loss recovery remain
unmeasured. No physical operation was performed. Disposition remains
**Experimental / Draft / HOLD**.
