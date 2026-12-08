# Hidden Ways 002 — exact intake and working contract

**Experimental / Draft / HOLD.** This successor is based on the independently
retained Lantern Atlas 001 implementation, not the main-branch README.

## Frozen predecessor

On 8 December 2026, the live open Draft [PR 1](https://github.com/techrote/CYD-WANDER/pull/1)
still pointed at `3254d833604b06a920aeffe15b0194da48108d91`, tree
`9b2dd7202f1c742aa6ca06b892bbbeddea493ba1`. Its exact push
[run 48148594875](https://github.com/techrote/CYD-WANDER/actions/runs/48148594875)
was completed successfully. No newer checkpoint required reconciliation.
The predecessor branch is unchanged. A separate detached checkout retains its
source; the successor branch is `renaissance/hidden-ways-002`.

Both actual Actions artifacts were separately downloaded and extracted. Their
inventories, compiled output receipts, source inputs and exact Git tree were
verified. All 213 files in the firmware source archive match the predecessor's
Git blobs, including file modes. The original artifact identities remain:

| Artifact | Inner archive | Bytes | SHA-256 |
| --- | --- | ---: | --- |
| [Browser](https://github.com/techrote/CYD-WANDER/actions/runs/48148594875/artifacts/16209716238) | `CYD-WANDER-Browser-3254d833604b.zip` | 129299 | `9e4ffafa883c606a4ad04b6714ee341cb962ece74f63d4438e3875b814af1027` |
| [Firmware](https://github.com/techrote/CYD-WANDER/actions/runs/48148594875/artifacts/16209661278) | `CYD-WANDER-3254d833604b.zip` | 6331781 | `e1bb51ab68d380bd5a05419f9c218a3d40366684586e96072598a1f256a6edc1` |

These remain predecessor packages, never relabelled as Hidden Ways.

## Executed baseline

The full native suite passed before runtime modification, retaining all 24
original RGB565 goldens. ASan/UBSan passed again in the detached exact predecessor
checkout with `ASAN_OPTIONS=detect_leaks=0`. LeakSanitizer is explicitly excluded.
The 16 inherited Python tooling tests passed. A clean exact-source 64-sample
profile records all 28 predecessor scenes, with no physical FPS inference.

The actual downloaded browser edition ran from `file://` in Firefox 153.0:
139 complete campaign, recovery, input and touch-context checks passed, with
zero page errors or runtime HTTP requests. A second ordinary-input run produced
five genuine v2 snapshots: completed original, Far Lanterns beginning, remembered
ROOT prefix, an incorrect full/open Foundry valve setup, and completed Far
Lanterns. Those snapshots and their read-only capture driver are retained in
`tests/fixtures/far`. No fixture assigns progress or teleports the camera.

Source-bound logs and profiles are in `evidence/`. Physical board, LCD, touch,
UART, heap/stack and power-loss acceptance remain unrun.

## Shared implementation contract

Exactly three actual specialists work in isolated recoverable Git worktrees:
routes/mechanisms, authored worlds/campaign, and platform/storage/UI. The parent
integrates the cumulative source, independent browser witnesses and publication.
There are no extra scheduled workers or Codex jobs.

Four new reaches use IDs 10–13: Broken Meridian, Copperglass Delta, Ashen Signal
Works and Last Crossing. IDs 0–9 retain their prior meanings. The middle two
reaches can be completed in either order. The third expedition begins only by
explicit choice after the Far Lanterns ending and has its own conclusion.

New navigation uses bounded immutable graphs: at most eight nodes and ten
edges, physical continuous junctions, reversible travel, side spurs and
mechanism-gated shortcuts. Old routes remain on their original code path. The
graphs describe solid heightfield paths and causeways, not voids or suspended
bridges. Interactions bind to authoritative edge/position state.

The v3 contract is a 160-byte payload and 176-byte full journal. Old payloads
and journals remain independently decoded. Original-only and Far Lanterns-only
exports are explicit operations; an old binary never receives a new full record
under an old format label. The full codec and state validation are separately
qualified after integration.

## Execution constraints and retained boundaries

The shared execution disk had roughly 386 MB free at intake. Existing pinned
Emscripten, Firefox and Xtensa compiler installations are reused; a large local
firmware dependency download would compete with other missions. Hosted pinned
firmware compilation and complete archive review remain required. No unowned
files or other mission work were removed to create space.

No donor repository is modified. Original attribution and unresolved blanket
licensing status remain unchanged. The candidate is not merged, promoted to
Ready, released publicly or accepted on physical hardware by this mission.
