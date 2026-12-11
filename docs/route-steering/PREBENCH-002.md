# Living retained-route steering: input refinement 002

This supersedes the input path of c33742353de5bef57c7be4ca99d6aa293fbcc081;
the original checkpoint and all corridor limitations remain documented.

A same-contact 50 → 270 → 50 pixel drag delivered completely before a
simulation tick must have zero net yaw. The 001 adapter clipped each
intermediate segment. The new witness, linked against the unmodified
001 game, failed at the unchanged-heading assertion; linked against
this revision, it passed. The contact now measures displacement from
its last consumed anchor. Completed contacts have bounded accumulation;
the yaw input cap applies at simulation consumption. A menu or input
fence clears pending contact displacement. Interact without a nearby
target now describes drag and centre STOP in the opt-in profile.

The same native witness now switches to reverse while already moving, then
stops with ordinary small centre jitter, retaining the current facing.
Forward Q8 gain (312,216), reverse (-130,-90), fork edges 1 and 2, closed
gate retained, exact serialized journal round-trip. This is a controlled
native replay, not ESP32 touch acceptance, and does not implement free
90-degree walking.

## Bench staging

Use exact profile cyd-route-steering, not the default cyd. The unchanged
Living 004 [rollback artifact](https://github.com/techrote/CYD-WANDER/actions/runs/48679193811/artifacts/16471640926)
was authenticated against its outer SHA-256
f46906780449f2a059c69bff943c9fc6fab1158a11ce0b9fa05ee33f95e4828b and
inner application SHA-256
e6fa507bd4adc2ab8cacbdd93184499f174f9111c5b1f6221c925a1da5f7a49c.
No board access. Keep COM13 and COM9 unchanged, and finish the existing
Living save/restart check before replacing that test image. Compare layout
and verify application/boot selection before considering app-only staging.
On an approved test unit, repeat the return drag, live reverse, jittered
STOP, menu capture/release, an actual Rainward fork/gate and save/restart;
record presented cadence and input telemetry. The corrected target image
is not claimed by this source checkpoint.
