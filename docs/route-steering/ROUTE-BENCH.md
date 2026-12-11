# WANDER route-course bench packet

**Target-built and bench-ready. Physical acceptance NOT RUN.**
Selected source ad601511223c46fa0cb01755592f209598b9deed, clean tree
af9be655ae8f45ce6cf95630e4089688070c6b2b. PlatformIO 6.1.19 environment
cyd-route-steering, espressif32 7.1.3, pinned Arduino and GCC 8.4.0
from the product manifest. Application 572,864 bytes, SHA-256
e637443c5f90f42b8cda4fd5f74602f2775cb5f9f8f62379333f520510559a68.
ESP32 image checksum and appended validation hash passed.

The authenticated original Living 004 application is in the rollback folder.
All boot support binaries and the two-slot partition table are byte-identical
to Living 004. If a devboard's real boot selection and table agree, only the
application need change; no whole-chip erase, partition-table change or NVS
erase. Existing saved locations are supported, but experimental facing and
walking latch are intentionally not serialized. Retain the authorized bench
journal if there is progress worth keeping. Verify the device after flashing;
check the ROUTE STEERING RESEARCH startup banner. Do not infer current boot
layout from a name or historical COM assignment.

## Test sequence

1. At the opening trail, stay stopped. Drag horizontally and release. It
   should hold course; a quick out-and-back within a batch should not create
   a phantom persistent turn. A small center tap jitter should stay a tap.
2. Tap the middle to latch walking. With your finger off the board, you
   should progress along AND across the route until the boundary. Toggle
   the existing Reverse button while moving; movement changes sign without
   a restart. Tap center to stop. Pause and resume with a held finger to
   verify no stale gesture crosses the menu.
3. At a Rainward fork compare left and right choices and a closed gate;
   gated travel must stay closed. This is corridor-bounded, not a 90-degree
   turn or free sideways movement. Compare actual rendered frame deltas
   across sparse serial windows separately from simulation and input metrics.
4. Save and restart on designated test hardware. Location, route and
   campaign state should restore, but walking and facing should not latch
   across boot. Roll back if required and verify the original app and journal.

Two software controls: unmodified 001 fails the batched turnaround assertion;
the selected source passes the strengthened witness, all 25 host tests and
24 previews. No ESP32 FPS or physical touchscreen result is asserted.
