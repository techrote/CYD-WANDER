# Living Landscapes 004 — waterlines and lasting paths

**Experimental / Draft / HOLD. Physical acceptance is NOT RUN.** This is a
refinement of the complete sixteen-reach, four-journey Rainward Commons game.
The qualified 003 build remains separately available from PR #3. Keep its
packages and your full journal backup.

## Start playing

Extract the complete browser ZIP, then run **000PLAY.bat** on Windows or open
**index.html** in Firefox or Chromium. The page says **LANDSCAPES 004**.
The shared C++/WASM game runs offline. **001REVIEW.html** opens actual native
gameplay, same-pose water comparisons and gentle-travel recordings.

To begin Rainward immediately, first back up your own journal. Deliberately
restore the bundled `evaluation-journals/three-journeys-complete-v3.wander`.
Continue, open the Hidden Ways atlas, choose **RAINWARD IV**, then **BEGIN
RAINWARD COMMONS**. This is the genuine predecessor completion fixture; the
game never imports it automatically. A fresh game still follows all four
journeys normally.

## Read the water

| Visible cue | Meaning |
| --- | --- |
| Crown waterline high, middle or low | HOLD retains the reservoir; MILL and GARDENS draw different outlets |
| Exposed wet-bank shelves | Lower supply level, not a missing terrain tile |
| Blue inlet at Willow's approach | Upstream supply is present, even if the downstream choice is wrong |
| Dry, shallow or raised receiver | Source held; useful through-flow; or supply pooling because routing does not match |
| Cyan crossing posts | A route currently operated by the live network |
| Taller green capped posts | A permanent repair; the route remains safe after diversion |
| Subtle channel shimmer | Optional ambient water feedback; Calm motion freezes it |

MILL + RETURN powers the wheel; GARDENS + TERRACES waters the planted banks.
Read their nearby records, walk to the catch and wall, and repair them in either
order. Both repairs are historic achievements; changing current supply never
undoes them or an ending. Return along the high road and interact at Rainward
Lookout to finish. Optional discoveries remain optional.

These are real discrete terrain/material and route states. The renderer is a
heightfield, the wheel is a solid stepped silhouette, and no fluid solver,
suspended bridge or volumetric cave is claimed.

## Controls and comfort

| Action | Keyboard | Touch |
| --- | --- | --- |
| Walk / reverse walk | W/S or Up/Down | Centre tap toggles cruise; lower reverse control changes direction |
| Steer / select a branch | A/D or Left/Right | Hold the corresponding side |
| Interact / apply setting | Space / Enter | Lower context control / instrument choice |
| Atlas / journal / local map | M / J / L | Atlas control or pause menu |
| Pause / back | Escape | Menu / Back |

Release held input after a menu transition. Focus loss pauses the browser.
Gentle/normal/brisk pace, sensitivity, hints and Calm motion remain accessible.
Calm freezes ambient animation while keeping actual camera movement continuous.

## Firmware and recovery

Use only the bootloader, partition table, boot application and firmware from
the same identified package. It targets classic ESP32-2432S028R, 4 MB flash,
no PSRAM, 240 MHz CPU and 40 MHz LCD SPI. It is not an S3 image.

| Component | Offset |
| --- | ---: |
| bootloader.bin | 0x1000 |
| partitions.bin | 0x8000 |
| boot_app0.bin | 0xe000 |
| firmware.bin | 0x10000 |

The application slot is 1,310,720 bytes; the stricter image gate remains
573,440 bytes. Native WANDERER's different 3,145,728-byte layout is not
interchangeable. App-only updates require a verified compatible setup.

The current journal remains **192-byte v4** and imports genuine **96-byte v1,
144-byte v2 and 176-byte v3** records. A full backup preserves all four journeys.
The explicit old-reader exports intentionally omit later journeys; keep a full
backup alongside them. The qualified 003 Rainward reader uses the same v4
contract, so this refinement requires no migration.

No board was flashed, reset, erased or accepted. Identify the present board and
port and obtain separate owner authorization before any write. Historical COM
labels do not identify a device. Preserve known-good boards and all earlier
release assets.

## A short owner check

After an authorized installation, confirm the serial startup banner says
LIVING LANDSCAPES 004, then test walk, steer, reverse, STOP and menu release.
In Rainward, change HOLD/MILL/GARDENS and the downstream route, look at the
waterlines, then confirm green repaired crossings stay open when dry. Toggle
Calm motion and check the view stays quiet. Export a complete journal and
verify that a normal restart resumes the same progress standing still.

Actual touch calibration, free/largest internal and DMA heap, stack headroom
and LCD presentation intervals remain physical measurements. Host rendering
timings are not an ESP32 FPS prediction.
