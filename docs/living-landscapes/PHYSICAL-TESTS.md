# Rainward Commons — owner physical acceptance

**Experimental / Draft / HOLD. No physical device was accessed, flashed, reset,
erased or accepted by this mission.** This guide is for a later, separately
authorized owner session on an identified classic ESP32-2432S028R. Historical COM
labels are not present device identity. Preserve the known-good comparison
boards and predecessor packages. Firmware compilation, native tests, browser
input and simulated serial dispatch do not establish real touchscreen usability.

## Prepare an attributable comparison

Identify board, actual port, panel variant, available flash and intended image.
Retain the current firmware package and export the existing journal before any
separately authorized update. Verify package inventory/checksums. Record candidate
commit/tree, app hash, bootloader/partition identities and the exact flash offsets
used. Stock 240 MHz CPU and 40 MHz LCD SPI are the intended configuration; no PSRAM
or overclock is needed. Do not use a full package over an unknown partition layout
without the owner's deliberate plan.

The browser evaluation journal is an optional genuine completed-v3 starting
point. Export your own save first. Importing it on a board is a separate device
write and requires explicit owner authorization. Its value is a reproducible
new-expedition starting state, not a replacement for testing real owner progress.

## Ordinary single-contact matrix

| Check | Expected observation | Evidence to retain |
| --- | --- | --- |
| Touch calibration/orientation | Centre tap toggles walking; left/right holds steer in the intended direction; every native button matches its visible target | Device identity, raw/mapped coordinates if available, short camera video |
| Start/release/focus | Title, story, help and menus accept one contact; holding through a screen change cannot trigger its new control | Touch-down/held/release sequence and screen transitions |
| Slow travel | Gentle/normal/brisk settings work; stopping holds camera; no artificial bob; curved branches remain controllable | Same scene/pose/settings video and elapsed travel distance |
| Fork/reverse | Choose each branch with one side hold; reverse from the optional spurs; remain within the route corridor | Input sequence, scene and route identifiers |
| HUD handoff | Atlas, local map, settings, journal and return-to-camp stop movement and resume cleanly after release | Before/after pose and menu state |
| Shared water | Upstream MILL plus RETURN powers mill routes; GARDENS plus TERRACES opens garden; wrong receiving route fills basin | Both reaches' visible state, controls and local map |
| Reversal | HOLD exposes spillway; changing either valve remains possible; repaired paths stay open without supply | Partial/full repair state and each water setting |
| Two valid orders | Complete mill-first and garden-first; observations and far-site repair are required | Journal exports after each repair |
| Ending/return | Physically walk Crown high road to lookout; independently record fourth ending; revisit all four journeys | Ending image, current full journal and atlas access |

Include at least one no-hints traversal. Environmental channels, basin, wheel,
retaining structures and planted banks should remain readable at 320×240. Confirm
that the changed Crown barrier leaves the adjacent all-weather bank clear even
at maximum lateral offset.

## Persistence, resources and display

Before relying on automatic migration, test an ordinary update over a real
predecessor v3 NVS journal without erasing its slots. The initial implementation
checkpoint omitted the 176-byte boot-slot length even though browser and serial
import accepted it; the corrected adapter has a native production-path witness.
Physical acceptance still needs a separately authorized update, startup and
readback of the owner's actual earlier position, settings and three endings.
Also test a mixed v3/v4 pair and fallback to the intact v3 slot when the current
slot is invalid, using an explicit recovery procedure rather than casual power
interruption.

Save at headgate HOLD/MILL/GARDENS, all downstream choices, each partial repair,
each repaired crossing, the high road and completed postgame. A normal controlled
power cycle should restore the exact route pose, current water settings,
discoveries and previous endings, standing still. Planned interrupted writes and
power-loss experiments need an owner-authorized recovery procedure; do not erase
NVS to make a migration appear to pass. Keep full 192-byte v4 and deliberately
exported 176-byte v3 journals distinct.

Record minimum/largest contiguous internal and DMA heap, fragmentation trend,
worker and loop stack high-water marks, renderer phases, SPI transfer intervals,
input-service latency and completed-presentation intervals. Compare the same
camera, scene, quality and material state. A stationary or blocked player does
not establish a faster renderer. Hosted x86 timing and simulation-rate video do
not estimate physical ESP32/LCD FPS.

The existing complete physical programme remains in
[Hidden Ways physical tests](../hidden-ways/PHYSICAL-TESTS.md) and
[prior owner tests](../renaissance/PHYSICAL-TESTS.md). Append new evidence with
candidate hashes rather than editing old failures or calling old acceptance new.

## Rollback

Retain the complete known predecessor package. A v3 binary rejects a full v4
journal by design. Use the explicit **Export Hidden Ways only** recovery copy
for that reader; it preserves all three earlier journeys and moves a traveller
from Rainward to Meridian camp. The full v4 backup retains the omitted fourth
journey for a later return. Earlier v1/v2 exports keep their existing semantics.
Any board flash, reset, bootloader entry or restoration is a separate explicitly
authorized physical action. No such operation is implied by opening this archive.
