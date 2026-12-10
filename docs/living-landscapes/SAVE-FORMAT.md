# Living Landscapes: four-era journal contract

The current campaign is **176 bytes, version 4**. The public journal is **192
bytes, version 4**. The extension is justified by two shared water settings, two
persistent repairs, two regions' discoveries and route histories, a distinct
ending and valid saved branch positions. Existing v3 reserved bytes remain
reserved; earlier fields retain their meanings.

| Era | Payload | Public journal | Current reader | Deliberate old-reader export |
| --- | ---: | ---: | --- | --- |
| Original Lantern Atlas | 80 bytes / v1 | 96 bytes / v1 | Accepts and migrates | Export original only |
| Far Lanterns | 128 bytes / v2 | 144 bytes / v2 | Accepts and migrates | Export Far Lanterns only |
| Hidden Ways | 160 bytes / v3 | 176 bytes / v3 | Accepts and migrates | Export Hidden Ways only |
| Rainward Commons | 176 bytes / v4 | 192 bytes / v4 | Current | Back up journal |

All integers are little-endian. Saves encode fields explicitly; no C++ object,
pointer, padding or compiler layout enters storage. The authoritative sources
are `src/game/save_codec.cpp`, `src/game/storage.cpp`, `src/game/hidden.cpp` and
`src/game/living.cpp`.

## Exact extension

The [v3 field map](../hidden-ways/SAVE-FORMAT.md) documents offsets 0–153. Those
fields retain their original positions. The current route edge at 130 and signed
lateral offset at 131 describe either Hidden Ways or Rainward according to the
region ID. In v4, bytes 154–159 are all zero, including the former v3 CRC position.

| Offset | Bytes | v4 meaning |
| --- | ---: | --- |
| 160 | 1 | Bit 0: Rainward started; bit 1: completed; bits 2–3: visited Crown/Willow; bits 4–7 reserved zero |
| 161 | 1 | Reservoir headgate: 0 HOLD, 1 MILL, 2 GARDENS |
| 162 | 1 | Valley distribution: 0 BASIN, 1 RETURN, 2 TERRACES |
| 163 | 1 | Persistent repairs: bit 0 counterweight catch, bit 1 root wall |
| 164 | 2 | Crown discovery mask, six valid bits |
| 166 | 2 | Willow discovery mask, eight valid bits |
| 168 | 2 | Crown traversed-edge mask, ten valid bits |
| 170 | 2 | Willow traversed-edge mask, ten valid bits |
| 172 | 4 | CRC32 of payload bytes 0–171 |

Region IDs 0–13 and every old discovery/restore field are preserved. Rainward IDs
are 14–15, the remaining two bits of the existing 16-bit region mask. Its records
use separate 16-bit site masks; old survey/beacon/relic fields are forbidden for
these regions. Further region expansion would need an explicitly versioned wider
mask design rather than reusing an old bit.

A journal has `WDRJ`, matching version and exact size, a 32-bit sequence, the
payload at offset 12, then an outer CRC32 in its last 4 bytes. Both CRCs use the
existing reflected `0xedb88320` polynomial, initial/final complement. Public
browser and serial interfaces accept only complete 96/144/176/192-byte journals;
bare payloads remain internal codec values.

## Semantic validation

The decoder builds an isolated candidate, checks exact header/length, both era
contracts, reserved zeros and campaign invariants, then commits atomically.
Rejection leaves the current journey and options untouched. `validateLivingState`
checks:

- Rainward requires the genuine Hidden Ways ending. Completion requires both
  physical repairs and the visited lookout record.
- Headgate/distribution values are 0–2; repairs 0–3. All site, route and region masks
  are bounded by authored definitions.
- A discovery requires its reach visit and route history. A repair requires the
  actual prerequisite observations and configured instruments. Optional records
  are never part of a mandatory prerequisite.
- Current position lies on an open, authored edge with lateral offset within
  ±1.5 cells. World x/y agrees exactly with the route sampler. Invalid saved
  positions are rejected; they are not silently placed elsewhere.
- Reversible controls may differ from the configuration that produced a repair
  or old crossing visit. History records that the route was used; it does not
  falsely require the current water supply still to match that earlier visit.
- Cumulative interaction history cannot be smaller than the required retained
  discoveries and campaign starts.

Two alternating journal slots retain their existing wrap, tie and half-range
sequence rules. Every truncation of a new 192-byte record falls back to an intact
v3 slot. The new test also rejects every single-bit alteration of each current
journal produced from two genuine v3 fixtures. No old slot is erased merely to
perform migration.

## Genuine predecessor fixtures and recovery exports

`tests/fixtures/hidden/manifest.json` identifies two 176-byte v3 records: an
archived beginning record from the qualified repository and a completed journal
produced by the frozen v3 C++ Game's normal key/pointer playthrough. Both carry
SHA-256 and exact producer commit/tree. The completed journal is also the
explicit evaluation starting point in the offline package.

For a v3 input with no Rainward progress, migrating and explicitly exporting v3
returns the exact original payload and full record when its original sequence
is used. For a v4 player in Crown/Willow, **Export Hidden Ways only** preserves
all three earlier journeys and settings, omits Rainward, and maps the position
to Meridian camp with zero route lateral offset. It does not alter the live game.
The v1/v2 exports keep their existing Crystal/Aether safe-camp rules and earlier
semantics. Keep a full 192-byte backup before using any compatibility export.

`tools/verify_hidden_compatibility.py` extracts and compiles the unchanged reader
at `6c3a013c1957daa47b718a858ca4d8a9f75ece2d`, tree
`cc00462366b02fe02903b5cac60c943941e16299`. It accepts genuine v3 fixtures and the
deliberate v3 recovery byte-for-byte, and rejects full v4 payloads/journals.
Separate original and Far Lanterns frozen-reader tests remain in qualification.
The new decoder is never its own old-reader compatibility oracle.

## Platform transaction boundary

Browser restore still validates/prepares a canonical inactive-slot record,
writes it, reads it back exactly and only then replaces the live C++ Game.
Failure rollback and quota/error paths remain exercised. A local browser save
belongs to that browser/profile/path; exported journals are the portable unit.

The ESP32 adapter retains the same bounded parser and NVS transaction path.
Its current parser is 200 bytes; the largest command payload is 384 hex characters
plus framing. `tools/transfer_journal.py` validates all four exact lengths and
both CRCs before sending to a separately identified owner-authorized port. The
production C++ authority additionally validates semantics. Local parser,
production-dispatch and CLI tests never open a serial port.

Physical NVS power-loss recovery, actual serial transport and device touch
acceptance remain unrun in this mission.
