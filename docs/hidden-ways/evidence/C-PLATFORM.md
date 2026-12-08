# Platform, browser and measured-scene checkpoints

These are executed checkpoint results. Final exact-source CI and independently
downloaded packages have their own identities and must be checked separately.
No physical device was accessed.

## Browser game and persistence

The local Firefox 153 run completed **422 checks** against Emscripten 3.1.74
output, using a fresh ordinary-input playthrough of all three journeys, all 21
Hidden discoveries, and a separate genuine completed-Far v2 import followed by
the opposite middle-reach order with optional finds omitted. It exercised
incorrect configurations, branch reconnects, opened crossings, saved branch
poses, fresh-page resume, all endings and earlier postgame travel.

The same run exercised the actual DOM file input and three failed-storage
behaviours: one refused write, persistent refusal, and a write that silently did
nothing. Each rejected restore preserved both journal slots and the live game.
There were zero recorded page errors and zero runtime HTTP requests.

The complete reports, input traces, compiled-input receipt and file hashes are
in [c-platform/receipt.json](c-platform/receipt.json). The 40 compiled inputs
were compared with actual local commit
`6454a21c7d3ac48402dc22a643c801fd3fc31eed`; its tree exactly matches published
`21d82fad15ded6caa92c9ad498e60d88306ec286`. The publication uses a distinct Git
commit identity while preserving the exact source tree.

The first hosted Firefox run then exposed a rapid-second-touch harness race.
Opening Pause on pointer-up correctly fences the next contact until the normal
adapter observes release. An immediate synthetic second tap could arrive before
that frame. The corrected witness waits for ordinary animation frames and reads
the current canvas bounds before tapping Local routes. It does not inject a
release or alter the controller. The focused local rerun passed **134 checks**,
including the complete optional-free opposite-order v2-upgrade journey and the
actual touchscreen map taps. The initial hosted failure remains adverse
evidence; the later exact-source CI must establish the corrected hosted result.

The local Chromium wrapper lacked its real executable, and the attempted
browser download was denied HTTP 403. This is a local qualification boundary,
not a game pass or failure. The initial exact-source hosted Chromium campaign
passed. Local captures may be CSS-scaled; Specialist B's retained gallery and
independent browser review provide the actual 320×240 images.

## Reference scenes and memory architecture

The identical profiling harness measured 64 samples per scene against the
qualified `3254d833604b06a920aeffe15b0194da48108d91` predecessor and the cumulative
candidate. All **28 matched old scenes** have identical terrain and terrain/UI
RGB565 hashes, pose coordinates and arena use. The candidate additionally
measures 16 Hidden mechanism/pose scenes. Reports retain median, p95, p99,
maximum, generation cost, projection, terrain rows, overlay and serial strip
CPU time. LCD transfer is not included in a host CPU measurement.

The candidate profile explicitly retains `source_dirty: true`: the common
profiling harness was being edited during that checkpoint measurement. It is
not relabelled as a final clean CI result. The measured renderer fixtures are
also not counted as ordinary-input playthroughs.

The 101,376-byte terrain arena and two 5,120-byte RGB565 strips remain unchanged.
The actual target linker/ABI report belongs to the firmware build receipt; host
`sizeof` values are not substituted for target layout. No host or WASM timing is
extrapolated into CYD frames per second. Physical LCD, heap, stack, DMA, worker,
touch, UART and NVS endurance remain owner evaluation gates.

## Corrections and retained adverse evidence

- A recovered cumulative tree initially omitted the already-written browser
  rollback correction. Persistent storage refusal was correctly detected as an
  unconfirmed cleanup. The existing correction was integrated; the later
  422-check run verified unchanged storage before attempting rollback and
  passed all three failure-injection cases. The failed log is retained.
- An initial harness assumed the Atlas key worked from Pause. It was changed
  to use the existing visible Pause/Atlas control; controller behaviour was
  preserved. That failed log is retained.
- A development upgrade harness initially seeded storage in a recurring page
  init script, which erased resumed progress on every reload. It now imports
  the genuine v2 file once through the public DOM file input. The successful
  witnesses assert exact state after real reloads.
- The default LeakSanitizer failure and successful separately labelled
  address/undefined-sanitizer runs are preserved in
  [A-RUNTIME.md](A-RUNTIME.md).

Disposition remains **Experimental / Draft / HOLD**. No merge, Ready transition,
release, serial-port operation, flash or physical acceptance occurred.
