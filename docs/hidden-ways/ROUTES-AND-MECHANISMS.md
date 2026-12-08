# Hidden Ways traversal and mechanism contract

This contract describes the implemented third expedition in regions 10–13.
The original ten reaches retain their continuous x/lane movement and their old
save coordinates. The graph path is opt-in for the four new reaches only.
`routes.cpp`, `hidden.cpp` and the campaign/controller adapters own traversal and
progress; terrain and UI consume their read-only results.

## Bounded space and movement

`RouteGraph` is immutable. Its capacity is eight nodes and ten edges; the four
authored graphs use seven nodes each, eight edges in Meridian/Delta and nine in
Works/Crossing. Every edge has explicit endpoints, a name, a gate identity and
a bounded bend. Each centreline is a smoothstep interpolation with a bounded
quartic bend, evaluated with fixed-point arithmetic. Endpoints agree exactly,
and the analytic derivative is zero at each shared endpoint. Heading uses a
bounded integer approximation of the derivative's angle. There is no claim of
geometric optical aiming or triangulation.

One cell is 256 Q8 units. Every edge increases in world x; reverse input traverses
it in decreasing x. Authored endpoints lie between cells 16 and 112, centreline
y remains between 16 and 112, and an edge spans at least eight cells in x. Local
lateral freedom is limited to ±384 Q8 units (1.5 cells). A new-region save keeps:

| Field | Meaning |
| --- | --- |
| `xQ8` | Actual world x, within the current edge's endpoints |
| `laneQ8` | Actual world y minus `64*256`; it is not the old trail offset |
| `routeEdge` | Current immutable edge ID |
| `routeLateralQ8` | Offset from that edge's centreline |
| `hiddenRoutes[region-10]` | Traversed-edge history for that reach |

The decoder recomputes world y from edge, x and local lateral offset and requires
an exact match. It rejects nonexistent edges, closed-edge positions, excessive
lateral offsets and a current edge missing from traversal history. Old-region
positions require zero route edge and zero local lateral extension.

The movement adapter advances at the existing fixed 60 Hz simulation rate.
Gentle, normal and brisk hidden-region strides are respectively 10, 16 and 23 Q8
units per fixed update. Presentation retains fractional world-cell positions;
it does not round the camera to terrain cells. The graph motion primitive caps
an individual delta at ±64 Q8 units. There are no per-tick allocations.

At a junction, outgoing candidates are sorted by their physical world-y position
four cells past the node. Held left/right input selects that physical side;
neutral input follows the nearest open through route. The local lateral offset
is carried through the common endpoint. Reverse movement uses the same
connectivity, with the side labels reversed to match the actual controls.
Existing steering inversion remains an explicit accessibility setting.

At an endpoint or a deliberately selected closed connection, motion stops at
the boundary. Reverse remains available. A closed path never becomes a valid
position merely because its corridor exists in the heightfield. Terrain places
the matching closed gate from the same `hiddenOpenEdges` mask used by movement,
save validation and the local map. Terrain collision remains an additional
clearance check. These are solid paths and causeways in a single-height terrain,
not suspended bridges or traversable caves.

## Graph layout and checkpoint behavior

Edge IDs are stable within a reach:

| Edge | Connection and purpose |
| --- | --- |
| 0 | Camp at x24 to the principal fork at x36 |
| 1 | Fork to upper survey/relay/register route |
| 2 | Fork to lower service/basin/yard route |
| 3 | Upper route back to the common junction |
| 4 | Lower route back to the common junction |
| 5 | Common junction to the reach's final approach at x104 |
| 6 | Optional dead-end archaeology/keepsake spur; ordinary reverse returns |
| 7 | Centre shortcut; mechanism-gated in the first three reaches |
| 8 | Works/Crossing only: upper-to-lower connector, avoiding a compulsory retrace |

The final crossing gates edge 5 instead of edge 7. Its ordinary centre road is
already open, but it cannot carry the player over the final gate before the
water/signal agreement is recorded.

Atlas travel and Return to Camp reset only position: edge 0, x24, zero lateral
offset and world y64. They retain discoveries, mechanism settings, latched
restorations, traversal history and all endings. Loading a valid save resumes
its exact edge/x/lateral position. Returning to a previously visited junction
requires ordinary forward or reverse controls; travel is optional convenience.

Nearby interactions require the same authoritative edge, at most two cells of
x separation and at most one cell of local lateral separation. A landmark on a
neighboring branch cannot be operated through the intervening landscape. The
HUD's remaining distance uses a bounded shortest-path calculation over open
edges, with axial route length as its cost. It is a route-distance guide, not
an arc-length or physical survey measurement; equal x on separate branches no
longer incorrectly displays zero travel distance.

## Campaign dependencies and reversible systems

An already completed Far Lanterns campaign may explicitly begin Hidden Ways
from the third atlas page. The first two completion flags and their postgame
travel remain intact. The new campaign dependency graph is:

```mermaid
flowchart TD
  F["Far Lanterns complete"] --> M["Read either Meridian bearing; connect receiver"]
  M --> D["Route Delta water; latch safe road"]
  M --> W["Configure both Works relays; test line"]
  D --> C["Read freight register; choose BOTH"]
  W --> C
  C --> E["Walk the opened crossing; finish at far side"]
```

| System | Admitted settings | Required observation and completion | Reversal and failure |
| --- | --- | --- | --- |
| Meridian receiver | CROSS, THROUGH, RETURN | Either required bearing record enables controls; THROUGH records the link and opens both middle reaches | Wrong settings give explicit feedback. The shortcut and unlocked reaches remain after a later setting change |
| Delta water and winch | BASIN, CHANNEL, RELEASE; CHECK, LATCH, READ | CHANNEL drains edge 7. Inspect the overflow gauge and LATCH while dry to restore the crossing | Other water states leave the longer bank routes open. Once latched, the safe road remains open through later water changes |
| Works relay network | Near: MID/HOME/LOOP; far: SKY/HOME/LOOP; board: TEST/RESET/READ | Both relays must actually have been configured; near MID plus far HOME makes TEST succeed | Incorrect links remain visible in the two-window status. RESET clears numeric settings safely, preserves records and a latched service road |
| Wayhouse agreement | WATER, SIGNAL, BOTH | Both middle restorations plus the freight register admit BOTH and open edge 5 | Wrong selections do not strand the player. The opened road is latched; the ending is awarded only at the far-side record |

The first relay's default numeric value equals MID but does not count as an
inspection. Separate recorded-site bits control both feedback and visible link
lights, so the initial network is dark until actually configured. Visual-state
bits 5 and 6 expose those independent inspections to the renderer.

Optional spur records and keepsakes never gate a mechanism or the ending. The
two Meridian bearing records are alternatives; only one is required. The
shift diagram is a useful extra clue, while the two Works instruments also
state their own local relationship. All clues remain readable on revisit and
in the journal. Every instrument action is authorized by current physical
proximity, not by a renderer or fixture. Invalid/disabled choices return without
changing state. No arbitrary scripts, inventory consumption, timing puzzles or
irreversible wrong configurations are involved.

## Controls and presentation boundary

The original walk/stop, steering, reverse, context, pause and atlas controls
remain. One touch toggles walking, then a single held contact on a side chooses
and steers a branch. Dragging does not toggle cruise. Junction signs show the
physical alternatives in a dedicated two-line panel even with hints disabled.
The local map uses the actual graph, open mask and visited mask; viewing another
reach does not invent a player marker there.

Keyboard L (appended key ID 12, leaving old IDs unchanged) opens the local map
from a hidden reach's exploration/pause or the hidden atlas. L or Escape closes
it. A map opened within an atlas preserves the atlas's own return destination.
Menus stop motion and retain the existing key/contact release fences; a held
movement input cannot leak through the map/atlas/pause exits.

## Executed evidence and known limits

`hidden_game_test.cpp` walks two fresh original → Far → Hidden chains with
ordinary keys and pointer hits. It covers both middle orders, optional-free and
all-discoveries completion, actual forks/spurs/connectors/opened shortcuts,
incorrect settings, interrupted save/resume, all three endings, legacy postgame
return, calm/hints-off travel, single-contact movement and nested-map fences.
Its trace records actual graph-driving inputs; it is not a complete input log
of the earlier campaign or every UI tap. Captures have edge, lateral, open-mask,
found/visited, visual-state and all ending identities in their CSV receipt.

`hidden_state_test.cpp` is separately labelled as a state fixture. It reaches
authored sites through the campaign adapter to exhaust all bounded mechanism
configurations, round trips and repaired-checksum semantic rejections. It is
not counted as an ordinary-input playthrough. `stability_test.cpp` now begins
with an actual complete three-journey run and repeatedly visits all fourteen
reaches, preserving the old route checks and adding canonical graph checks.

The original attempted Works lower return dropped 16 cells over 12 axial cells.
A one-Q8 sweep found a heading delta of 40/65536 turn, exceeding the chosen 32
bound. The authored upper/lower nodes were moved to x54/x72, lengthening the
return to 16 cells and the cross-yard path to 18. The same exhaustive sweep now
measures a maximum 29/65536 turn per Q8 step, with exactly zero endpoint tangent.
The ordinary 17 ms input witness measures at most 123 Q8 Manhattan displacement
and 652 heading units; a 17 ms call can contain two fixed updates. These are
software motion bounds, not displayed CYD frame rates.

`AUTHORING.md` and the source/output receipts identify the separate terrain and
real-HUD galleries. Native and sanitizer results, including failures, are kept
under `evidence/`; final candidate/CI status is in `QUALIFICATION.md`. Target
frame time, touch quality, actual heap/stacks, DMA/LCD timing and physical NVS
recovery remain unmeasured owner-board gates. Host speed does not predict them.
