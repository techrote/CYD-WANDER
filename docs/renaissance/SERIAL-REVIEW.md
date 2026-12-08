# Independent serial transfer review

Specialist B reviewed the portable parser/CLI and Specialist C's ESP32 owner
loop independently of their implementation. Two defects were reproduced through
the production dispatch code and corrected before final qualification.

## Reproduced failures and corrections

| Case | Rejected behavior | Correction and repeated result |
| --- | --- | --- |
| Import deadline checked after UART drain | At source `1b76e83`, a complete pending IMPORT followed by a newline after 5,001 ms committed before the timeout check. The `live()==old` assertion failed. | `expireTransfer()` now runs before draining UART and before each byte enters the parser. A late newline only clears the discard fence. Native and ASan/UBSan pass. |
| Backup synchronization ended a pending import | The old Python helper sent a bare newline before EXPORT. A pending complete journal without its newline therefore committed during a nominal backup. The no-write/live-preservation assertion failed against the corrected deadline implementation. | The helper sends `!` before the recovery newline. That byte invalidates any pending transfer while being ignored by the idle manual-command path. Only then is EXPORT sent. Native and ASan/UBSan pass. |

The corrected production ESP32 source has SHA-256
`c6eac64fdcb56e5852e2565b34f27bbd3bc95d4803944780ed777ffced13a324`.
The corrected CLI source has SHA-256
`2531b96b41993e0028768431fd71267f51dfc0b7084f3f43ba4dd85f4b5d2ea2`
and was published by Specialist A as blob
`42e7964daf4292539aa272059811bf82f55ac0d7`.

## Executed review harness

```sh
python tests/serial_dispatch_test.py
ASAN_OPTIONS=detect_leaks=0 python tests/serial_dispatch_test.py --sanitize
```

Both runs passed **2,720 checks**. The harness extracts the actual production
`readSlot`, `importJournal`, `expireTransfer`, `transferByte` functions and the
bounded UART dispatch block from `src/platform/esp32/main.cpp`. It obtains the
recovery bytes by invoking the actual Python CLI with a write-capture boundary.
It does not restate either timeout or synchronization algorithm.

Those production bodies compile against the actual C++ Parser, Game, Campaign,
World and journal codecs. Clock, UART, NVS operations and a requested failed
scene initialization are simulated. The checks exercise:

- A complete import just inside and just outside the deadline; expiry between
  two byte reads in a single drain; and uint32 clock wrap.
- A late fragment containing manual game-command characters, discard through
  the physical newline, subsequent EXPORT and valid IMPORT recovery.
- Exactly 64 bytes consumed per dispatch, with remaining queued bytes retained;
  unavailable receive-buffer setup never writes a journal.
- The real CLI backup handshake against a complete pending import, with no
  persistence or live-state change.
- Simulated failure before NVS write, a torn staging write, readback corruption
  and failed scene initialization. The live journey, active record and sequence
  remain intact; successful cleanup leaves the previous record recoverable.
- A held physical-touch sequence spanning successful restore. The old held
  contact and its release cannot activate Continue; a fresh tap can.
- Current and legacy active slots followed by a new import across journal
  sequence `0xffffffff → 0`, retaining the old slot and selecting the new one.

The rejected-source logs are retained beside the two passing logs under
`docs/renaissance/serial-review/`. Source hashes distinguish the two failures.
The first test-writing compile attempt had a mixed-type `auto` declaration in
the fixture; it was corrected before execution. It was not a product defect or
a passing test result.

## Storage and physical limits

If a staging write is ambiguous **and removing that staging key also fails**,
the production code explicitly reports that the stored import may load on
restart. The harness verifies that warning, preservation of the current live
Game and preservation of the old active slot. It does not claim that software
can guarantee a rollback on a storage device that refuses the cleanup operation.
Actual NVS commit behavior and power-loss timing remain physical qualification.

The source review also confirms that serial imports occur in the owner loop
before projection/display submission. The strip service hook only queues touch
samples; it cannot import or mutate the Game while a worker or DMA sink borrows
it. The UART requests a 512-byte receive buffer and the owner drains at most 64
bytes per iteration. These are code contracts, not measured UART service gaps.

No serial port was opened, no board was flashed and no physical UART, touchscreen
or NVS test is claimed. Leak detection was disabled; this is ASan/UBSan evidence,
not LeakSanitizer coverage. The final integrated candidate must rerun the harness
and retain its own clean-source identity.
