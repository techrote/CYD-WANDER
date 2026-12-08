# Hidden Ways — owner evaluation on the classic CYD

**Not run. Experimental / Draft / HOLD.** This matrix is for a deliberate owner
evaluation of the exact candidate package. It does not authorise unattended
device operations or replace the retained [classic board matrix](../renaissance/PHYSICAL-TESTS.md).
No serial port, reset, flash, LCD, touch panel or NVS operation was exercised by
the native/browser checks.

Record the source commit/tree, inner ZIP SHA-256, verification result, board
marking, ILI9341/XPT2046 identity, verified port, cable/supply and evaluation date.
The intended target is ESP32-2432S028R, 4 MB flash, no PSRAM, 240 MHz CPU and
40 MHz LCD SPI. Make a full journal backup before upgrade or recovery tests.

| Area | Practical owner procedure | Record and assess |
| --- | --- | --- |
| Package and board identity | Verify the extracted firmware inventory and four manifest offsets; identify the actual classic board/port before any owner-invoked flash | Exact package/source/binary identity, board marking and port; preserve NVS during an application update |
| LCD and text | Inspect Crystal water, the Meridian fork, Delta channels, Works relay panels and Last Crossing sky/ending | Correct orientation and RGB565 order; full 320×240 coverage; native text and gate marks legible above controls |
| Single-contact branch choice | Walk to Meridian's first fork; hold left, return normally, take right; visit and reverse out of its optional spur | Intended branch selected without a second contact; predictable direction on return; no accidental tap after a drag |
| Connector and gate truth | Take the Works cross-yard path; observe a closed Delta shortcut, route water, walk it, latch it and revisit other settings | Traversal matches displayed closure; opened latched routes remain usable; no collision or camera jump at shared nodes |
| Input fences and menus | Hold steering across pause, map, record, mechanism and atlas travel; release and resume; repeat with handedness/inversion; use BOOT after startup | No stale movement/action; fresh contact works; local map and menus stop movement; BOOT opens/closes pause |
| Comfort and clues | Use gentle speed and calm mode; stop near each mechanism; disable guidance, then inspect route signs and channels | Stable stationary image, smooth legitimate movement, persistent state cues and readable physical route choices |
| Saved route and mechanisms | Save mid-branch, during a wrong relay configuration and after opening a shortcut; reset deliberately and continue | Exact valid route edge/side position, standing still; reversible setting and completion retained; camp remains a safe recovery |
| Three-era upgrade | Use known original and Far Lanterns journals, including nontrivial valve/garden states; begin Hidden Ways from a completed Far save | Old discoveries, endings, settings, positions and mechanisms retain meaning; no mandatory earlier replay |
| Frame timing | Traverse demanding entry/fork/interaction views for at least two minutes per scene, then repeat after several region changes | Median, p95, p99, worst displayed frame time; projection, row/strip CPU, submit, wait/ownership and input-service phases separately |
| Memory and worker/DMA ownership | Record telemetry at boot and after repeated travel, map use, saving and restores; compare joined worker and sequential fallback where exposed | Free/minimum heap, largest internal/DMA blocks, task/worker stack high-water marks; no growth trend, torn strips or borrowed-buffer mutation |
| Touch and service latency | Repeat corner targets, all three instrument choices and narrow hit areas while demanding scenery renders and saves occur | Physical offsets/missed contacts, poll/service gaps, queue drops and any long stall; host pointer tests do not substitute |
| UART backup/restore | With the game paused and a verified explicit port, back up, verify, restore and reboot; try a corrupt journal | Successful persistence acknowledged only after verification; rejected input preserves live state and usable slots; record cable/reset-line behaviour |
| NVS interruption | Keep a verified backup; interrupt power at varied points around controlled saves, then reopen | Most recent complete valid slot recovered across v1/v2/v3; no impossible state accepted; failed storage/cleanup feedback accurate |
| Sustained play | Complete the third journey in both middle orders across sessions; revisit optional spurs, earlier endings and journals | No softlock, reset, accumulated input state or missing progress; report real wall time separately from simulated test duration |

Serial `?` at 115200 reports `status`, `frame_budget` and `memory_budget` JSON
when the owner deliberately connects a verified port. Strip ownership includes
the time the LCD transfer borrows a buffer; explicit wait time alone is not the
transfer duration. The renderer joins its worker before simulation mutation.

Keep static linker RAM, allocated Game/terrain, two DMA strips, worker stack,
framework tasks and allocator overhead separate. A compile-time size or a host
discard-sink benchmark does not establish usable physical headroom or frame rate.
Keep the candidate on HOLD until the owner has reviewed these actual results.
