# Specialist B: executed landscape checks

These logs accompany the Hidden Ways authoring and actual-game galleries.
They qualify their stated source scope, not a later cumulative release head.

| Retained log | Executed result | Scope |
| --- | --- | --- |
| [world-test.log](world-test.log) | 682,573 checks passed | Every open graph edge at lateral extremes and bounded mechanism configuration; actual terrain clearance; gentle forward/reverse movement; worker/sequential and span parity; calm/revisit/reversal; 32 independent Far Lanterns RGB565 references |
| [legacy-world-test.log](legacy-world-test.log) | 44,620 checks passed | 24 original RGB565 references; four retained Far reaches; legacy restoration, calm, guarded spans and joined-worker pixels |
| [world-sanitize.log](world-sanitize.log) | 682,573 checks passed | The hidden-world suite compiled with ASan/UBSan; `ASAN_OPTIONS=detect_leaks=0` explicitly disables leak detection |
| [Actual input log](../gameplay/input.log) | 213,053 assertions passed | Two fresh three-journey chains, alternative order, optional-free/all-finds completion and real input/capture evidence |

The normal terrain suites used the compiled sources identified in the clean
`c517d207f828ad955c6c24ca8ebc076eb59ab921` terrain receipt. The sanitizer run used
the same game/renderer inputs after the capture-tool-only commit
`7ca6450e84358a15e97ac94415ae942602840cdc`; pending changes were documentation and
generated evidence. The actual gameplay runner's complete compiled source and
output hashes are in its separate [receipt](../gameplay/source-receipt.json).

The sanitizer executable used C++17, `-O1 -g -fno-omit-frame-pointer` and
`-fsanitize=address,undefined`. The normal terrain suites used C++17 and `-O2`.
No original or Far Lanterns reference hash was regenerated from this candidate.

The terrain study contains 83 explicit pose/state fixtures and eight maps.
Its checked-in selection has 35 generated files; the complete receipt records
all 99 outputs of the full command. The actual gameplay gallery retains all
195 recorded outputs, including 186 individual frames, four contact sheets,
manifest, trace, HTML index and two logs. All retained files were checked
against the source receipt's SHA-256 and byte length after copying.

Earlier adverse findings are retained in the [terrain review](../gallery/README.md)
and the [matched first-fork correction](../review/README.md). No board colour,
touch, displayed timing, heap/stack, LCD transfer or NVS endurance measurement
is established by these host checks.
