# Classic CYD physical evaluation — unrun

**Status: NOT RUN.** No board, serial port, LCD, touch panel or power-loss test
has been claimed. Keep the candidate Experimental / Draft / HOLD until the owner
has evaluated the exact package and board. Host tests do not satisfy this matrix.

Record package SHA-256, source commit/tree, board marking, panel controller,
verified serial port, supply/cable and date. Target: classic ESP32-2432S028R,
ILI9341, XPT2046, 4 MB, no PSRAM, 240 MHz CPU, 40 MHz LCD SPI.

| Check | Procedure | Evidence and acceptance question |
| --- | --- | --- |
| Identity/upload | Inspect marking and actual port; verify hashes before owner-invoked flashing at the four manifest offsets | Correct classic board/port, no guessed COM identity or whole-chip erase |
| LCD | Inspect title, Crystal water, Foundry channels and Observatory sky | Correct orientation, RGB565 order, full 320×240 coverage and legible text |
| Touch | Tap corners, atlas nodes, instrument choices and settings; repeat left-handed | Visible target matches action; record resistive-panel offsets/missed taps |
| Held input | Hold steering across pause, story, travel and instrument entry; then release | No stale input leaks; fresh input works; BOOT pause works |
| Comfort | Stand still in calm mode, then walk gently/briskly in all new reaches | Stationary stability, continuous motion, persistent clues, no bob/flicker |
| Sustained timing | Travel original scenes and entry/instrument views in every new reach for two minutes per demanding scene; sample status | Frame-time distribution and stalls, with projection, row generation, submission, explicit wait, ownership and service phases separated |
| Heap/stacks | Record free/minimum heap, largest internal/DMA blocks and worker/loop high-water marks at boot and after repeated travel/save | No leak or fragmentation trend; actual framework/task headroom recorded |
| DMA | Change scenes, open menus, save/restore and request status while rendering | No torn strips, worker lifetime violation, transfer failure or mutation while borrowed |
| Input service | Observe touch-poll/service gaps and dropped-input count during heavy scenes, saves and serial transfer | No queue drops or unexplained long gap; usable physical latency |
| Legacy upgrade | Boot with an original NVS journal, inspect position/settings/progress, save and reset | Meaning retained and prior valid slot recoverable during upgrade |
| Power loss | Make a backup; interrupt power at varied points around saves, reboot and continue | Recover the last complete valid journal; reject impossible progress |
| Save transfer | Use explicit port to back up, change progress, restore and reset; try a corrupt file/storage failure | Invalid or failed persistence preserves the live journey and previous slot |
| Long session | Complete both journeys and repeatedly revisit reaches/menus/instruments | No softlock, reset, runaway heap/counter or permanently held input |

Serial `?` at 115200 emits `status`, `frame_budget` and `memory_budget` JSON.
Host profiles use a non-LCD discard sink and cannot substitute for these device
measurements. `transfer_ownership_us` includes the period a strip is borrowed;
explicit wait time alone is not the whole transfer duration. The projection
worker is synchronously joined and has a sequential fallback. Compilation does
not establish either path's physical scheduling characteristics.

Linker static RAM excludes the allocated Game/terrain, separate DMA strips,
4096-byte worker stack, framework tasks and allocator metadata. Record actual
telemetry before claiming runtime headroom or sustained physical frame rate.
