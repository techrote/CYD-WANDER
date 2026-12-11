# Clean View 005 · independent moving-input witness

11 December 2026 · 22:57 UTC slot · **Host software only.** Physical COM14 unchanged, no build replacement, no merge.

Tested [exact flashed source d21c1c870b6a2ba356763ccaeb853ffd074c96af](https://github.com/techrote/CYD-WANDER/commit/d21c1c870b6a2ba356763ccaeb853ffd074c96af), tree `94b261afea0cd734e80775b0326106e9b3f3c3a5`, with `WANDER_FREE_WALK=1`, GCC 14.2.0, the real portable `Game` entry points and renderer. Exact 005 app identity stays `320ac22aa80d4275559b2db947814fb7dee81991b421370b4c14aaf51b314dc5`. The ordinary Living 004 reference and legacy route models are not modified.

| Witness | Result |
|---|---|
| BOOT with a moving touch held, then failed acquisition reported as release | Pose and heading freeze until a valid up. A subsequent steering contact works. |
| Seven sampled clean frames while moving | All 76,800 values per frame match the independently rendered terrain; no ordinary HUD pixels. |
| Release after clean-mode throttle | Settles at one stable pose; no hidden walk latch. |
| Real approach to first Crystal survey | Starts five units before it, enters its window in 17 simulation calls, no auto-discovery on drag release, then stationary tap registers exactly one survey. |
| Survey toast and save/restart | Temporary overlay appears and expires; restored route coordinates, discovery and journal bytes match exactly. |
| Hard west route border | 180 blocked ticks observed; no x coordinate below the authored bound. |

Existing `free_walk_test.cpp` passed too: full yaw 70,028 turn units, true reverse-facing travel −696 Q8, off-old-lane +3,072 Q8, three surveys and beacon. No new claim about physical sensor latency or present cadence.

**Negative evidence:** the fixture initially failed to begin travel because its synthetic pointer omitted the neutral poll required after the Continue transition. Supplying a genuine up sample fixed the harness, not firmware. The ASan/UBSan run passed with leak detection disabled; LeakSanitizer under the execution sandbox aborted at shutdown with its ptrace limitation. No claim of a leak check.

From the pinned source checkout, copy [witness.cpp](witness.cpp) to `/tmp/wander-witness.cpp`; then:

```sh
mapfile -t src < <(find src/{game,render,display,ui} -name '*.cpp' | sort)
g++ -std=c++17 -O2 -DWANDER_FREE_WALK=1 -Iinclude /tmp/wander-witness.cpp "${src[@]}" -o /tmp/wander-clean-replay
/tmp/wander-clean-replay
```

**Next:** extend to a representative diagonal wall-slide away from the straight west boundary, and use three hand gestures on physical COM14 when available: release a held drag across BOOT, reach the first survey without stopping on an exact point, and reverse away from a wall. Keep telemetry sparse so UART does not interfere. No owner action is required by this software-only wake.
