# Hidden Ways: three-era save contract

The authoritative implementation is `src/game/save_codec.cpp`,
`src/game/storage.cpp` and `src/game/hidden.cpp`. The public backup file is a
complete journal record, never a bare campaign payload. Every integer below is
little-endian; no C++ structure or pointer is written to storage.

| Era | Campaign version / bytes | Journal version / bytes | Public restore |
| --- | --- | --- | --- |
| Original six reaches | 1 / 80 | 1 / 96 | Accepted and migrated |
| Original and Far Lanterns | 2 / 128 | 2 / 144 | Accepted and migrated |
| All three journeys | 3 / 160 | 3 / 176 | Accepted |

An old binary does not understand a full v3 record. The deliberately labelled
original-only and Far-Lanterns-only exports are separate compatible records.
Keep the full backup to retain Hidden Ways progress.

## Campaign payload

The original and Far Lanterns fields retain their existing meanings and
positions. Region IDs 0–5 remain original, 6–9 remain Far Lanterns, and 10–13
are Hidden Ways. Continuation counts and masks cover exactly IDs 6–9.

| Offset | Bytes | Meaning |
| --- | ---: | --- |
| 0 | 4 | ASCII `CYDW` |
| 4 | 2 | Version: 1, 2 or 3 |
| 6 | 2 | Exact payload length: 80, 128 or 160 |
| 8 | 4 | Journey seed |
| 12 | 4 | Elapsed milliseconds |
| 16 | 4 | Distance in Q8 units |
| 20 | 4 | Accepted interaction count |
| 24 | 2 | World x coordinate in Q8 units |
| 26 | 2 | Signed lane coordinate in Q8 units |
| 28 | 1 | Current region ID |
| 29–31 | 3 | Original visited, beacon and keepsake masks |
| 32–37 | 6 | Three survey bits for each original region |
| 38 | 1 | Bit 0: original ending; bit 1: help seen |
| 39–41 | 3 | Brightness, sensitivity and speed |
| 42 | 1 | Reduced motion, handedness, hints, compass, contrast and steering inversion, in bits 0–5 |
| 43 | 1 | Far Lanterns started/completed, in bits 0–1 |
| 44–46 | 3 | Four-bit Far Lanterns visited, beacon and keepsake masks |
| 47–50 | 4 | Three survey bits for each Far Lanterns region |
| 51 | 1 | Existing Aether/Observatory alignment bits |
| 52–53 | 2 | Existing intake and bypass positions, each 0–2 |
| 54 | 1 | Existing retained garden-call prefix, 0–3 |
| 55–127 | 73 | Reserved zero in v3; no old reserved bit is repurposed |
| 128 | 1 | Bit 0: Hidden Ways started; bit 1: completed; bits 2–5: visited regions 10–13 |
| 129 | 1 | Hidden restoration mask, bits 0–3 |
| 130 | 1 | Current route edge |
| 131 | 2 | Signed lateral offset from the current edge, in Q8 units |
| 133 | 8 | Four little-endian 16-bit Hidden site-discovery masks |
| 141 | 8 | Four little-endian 16-bit traversed-edge masks |
| 149 | 1 | Meridian receiver setting |
| 150 | 1 | Delta sluice setting |
| 151–152 | 2 | Near and far Works relay settings |
| 153 | 1 | Last Crossing setting |
| 154–155 | 2 | Reserved zero |
| 156 | 4 | CRC32 of bytes 0–155 |

For v1, bytes 43–75 are reserved zero and its CRC is at 76. For v2, bytes
55–123 are reserved zero and its CRC is at 124. In v3, the former v2 CRC
location 124–127 is reserved zero; the extension begins at 128. Encoding v3
from an admitted old record therefore preserves the old data fields while
writing the new header, zero extension and new checksum.

CRC32 uses the reflected polynomial `0xedb88320`, initial value `0xffffffff`
and final complement. Header version and exact length must agree before any
field is decoded. Repaired checksums do not bypass semantic validation.

### Position and state validation

Original and Far Lanterns positions retain the existing x20–x98 range and
bounded ±3-cell lane. In Hidden Ways, x is actual world x; the old lane field
holds actual world y minus 64 cells. The route edge and signed lateral offset
identify the canonical graph position. `validateHiddenState` checks agreement
with `routeSample`, authoritative open edges and the authored edge bounds.

The graph has at most eight nodes and ten edges. Hidden lateral motion is
bounded to ±384 Q8 units (1.5 cells). The immutable graph owns edge counts and
valid masks; a save cannot invent an edge or a site. Hidden surveys, beacons
and keepsakes do not reuse the older campaign fields.

Validation also checks all earlier campaign prerequisites, endings, visited
regions, mechanism consequences and minimum interaction history. Hidden Ways
requires the retained Far Lanterns ending. Its branch prerequisites, restored
crossings, optional discoveries and final ending are checked by the same pure
Hidden state validator used by gameplay. Old v1/v2 inputs initialise all Hidden
fields to their default zero state. The original garden prefix and reversible
valve meanings remain unchanged.

`Campaign::deserialize` builds a candidate and options separately. It assigns
the live campaign only after every CRC, reserved-field and semantic check
passes. A rejected payload leaves both progress and settings unchanged.

## Journal envelope and two-slot recovery

| Offset | Bytes | Meaning |
| --- | ---: | --- |
| 0 | 4 | ASCII `WDRJ` |
| 4 | 2 | Journal version, matching its payload era |
| 6 | 2 | Exact complete record length |
| 8 | 4 | Unsigned journal sequence |
| 12 | 80 / 128 / 160 | Complete campaign payload |
| Record length − 4 | 4 | CRC32 of every preceding record byte |

`storage::decodeRecord` admits only the three complete sizes. It validates
both CRCs and campaign semantics, then produces a canonical 160-byte current
payload. Output bytes and sequence remain untouched on failure, including
overlapping input/output buffers.

Each slot is validated independently, including mixed-era pairs. A sequence
is newer when its unsigned distance from the other is nonzero and less than
`0x80000000`. Equal sequences and exactly half-range ambiguity prefer slot A.
This makes ordinary wrap from `0xffffffff` to zero valid and deterministic.
A truncated, corrupt or semantically impossible new slot leaves the other
valid slot recoverable. Migration does not require destroying the earlier
record before the current format has been written successfully.

Public browser and serial restore accept complete admitted journals only.
The serial parser is bounded to a 176-byte record and consumes malformed
input through its terminating newline. Its existing timeout/discard recovery
and explicitly selected-port CLI remain in place. No serial discovery or
hardware operation is needed for format validation.

## Deliberate recovery exports

`serializeLegacy` and `encodeLegacyRecord` produce the original 80/96-byte
format. They retain original progress and settings; a position beyond the
original six is mapped to Crystal Floodlands camp, x24 and neutral lane.

`serializeFarLanterns` and `encodeFarRecord` produce the v2 128/144-byte
format. They retain both earlier journeys, their endings, discoveries,
mechanisms and settings. A Hidden position is mapped to Aether Terraces camp,
x24 and neutral lane. Hidden state is omitted. Shared elapsed time, distance
and accepted-interaction counters remain cumulative in these recovery copies.

`tools/verify_legacy_compatibility.py` compiles the frozen original reader.
`tools/verify_far_compatibility.py` independently compiles the exact qualified
Far Lanterns reader at `3254d833604b06a920aeffe15b0194da48108d91`, tree
`9b2dd7202f1c742aa6ca06b892bbbeddea493ba1`, directly from Git objects. The v2
witness accepts deliberate Far recovery output byte-for-byte and rejects a
full v3 payload and journal. Neither witness uses the new decoder as its oracle.

## Browser restore transaction

The browser first validates an import and prepares a canonical record with
the installation's next sequence; it does not change the live game. The app
snapshots the inactive slot, writes the prepared record and reads it back
exactly. Only then may `wander_commit_import` initialise the live campaign.
The commit also checks that the prepared sequence and slot are still current.

On persistence refusal, no-op write or failed verification, the app cancels
the prepared import. It first checks whether the destination is already
unchanged; otherwise it restores and verifies the exact previous value. A
verified rollback reports `RESTORE NOT SAVED`. If storage prevents confirming
rollback, it reports `RESTORE CLEANUP FAILED` and explains that a staged import
may be read after reopening; the live campaign remains unchanged. Errors in
post-commit interface refresh are outside the transaction's rollback catch.

This browser transaction is a software check. Physical NVS power-loss,
actual UART transfer and owner-board behaviour remain separate acceptance
tasks. Browser `file://` storage refusal still permits playing and exporting
a complete backup file.

## Reproducible checks

Run `python tools/build.py host`, then the two immutable-reader scripts.
`tests/v3_storage_test.cpp` reads the five genuine v2 fixtures captured by
ordinary input from the qualified offline browser. It checks byte-exact
re-export, every old-format bit corruption and truncation, repaired semantic
faults, all nine mixed-version slot pairs, wrap/tie/half-range rules, torn
upgrades, aliasing and explicit recovery exports. The inherited migration,
storage, parser and real adapter tests remain cumulative. Run the sanitizer
lane and actual browser restore-fault tests for a release candidate; a codec
unit pass alone is not final product qualification.
