# Campaign and journal versions

The portable codec in `src/game/campaign.cpp` and the journal envelope in
`src/game/storage.cpp` are the authorities. Fields are explicitly little-endian;
C++ object layout is never serialized. Rendering and ambient effects cannot
write progression. The only four continuation region IDs are6–9; original 0–5
and their low six progress bits retain their meaning.

## Campaign payload

| Byte offset | Version 1,80 bytes | Version 2,128 bytes |
| --- | --- | --- |
| 0–3 | CYDW | CYDW |
| 4–5 | version 1 | version 2 |
| 6–7 | length 80 | length 128 |
| 8–11 | seed | preserved |
| 12–15 | elapsed milliseconds | preserved, saturating |
| 16–19 | distance in Q8 | preserved, saturating |
| 20–23 | interaction count | preserved, saturating |
| 24–25 | route X, unsigned Q8 | preserved |
| 26–27 | signed side lane Q8 | preserved |
| 28 | region 0–5 | region 0–9 |
| 29/30/31 | visited/beacon/keepsake masks, original six bits | same original six bits |
| 32–37 | three survey bits for each original reach | same original survey bits |
| 38 | original completed/help-seen bits | same original flags |
| 39–41 | brightness, sensitivity, pace | preserved |
| 42 | calm, handedness, hints, compass, contrast, inversion | preserved |
| 43 | reserved zero | continuation started/completed bits |
| 44/45/46 | reserved zero | four-bit continuation visited/beacon/keepsake masks |
| 47–50 | reserved zero | three survey bits for each continuation reach |
| 51 | reserved zero | Aether and Observatory alignment bits |
| 52/53 | reserved zero | intake/bypass values 0–2 |
| 54 | reserved zero | remembered resonance prefix 0–3 |
| 55–75 | reserved zero | reserved zero |
| 76–79 | CRC32 of bytes 0–75 | reserved zero |
| 80–123 | absent | reserved zero |
| 124–127 | absent | CRC32 of bytes 0–123 |

Version 2 reserves 69 bytes for explicit future versioned work; it does not turn
those bytes into a variable journal. All reserved bits/bytes must be zero.
Journal pages are bounded immutable authored text plus validated discovery bits.

Validation checks version, exact length and CRC before decoding. A candidate
must obey route/lane bounds, settings ranges, region prerequisites, visited-site
relationships, beacon/site relationships, both separate ending conditions,
instrument-state consistency and a minimum count of real required interactions.
A repaired checksum cannot make impossible semantics valid. Candidate state is
assigned only after every check succeeds.

## Journal envelope and slot recovery

| Offset | Meaning |
| --- | --- |
| 0–3 | WDRJ |
| 4–5 | envelope version 1 or 2 |
| 6–7 | complete length 96 or 144 |
| 8–11 | uint32 sequence |
| 12 onward | exact corresponding 80- or 128-byte campaign |
|last 4 | CRC32 of all preceding envelope bytes |

The size/version pair must agree exactly. A valid old envelope is decoded through
the old campaign format and normalized into a 128-byte canonical output. Callers
must provide space for that expanded output. Both slots are independently
validated before comparing sequences; a semantically invalid newest slot loses
to a valid older one even if both CRCs were repaired.

Sequence comparison uses unsigned modular distance: B is newer than A only when
`0 < B - A < 0x80000000`. Equality and exactly half a cycle are ambiguous and
select slot A deterministically. Output payload, sequence and slot remain
unchanged if neither record is valid. Decode stages its canonical payload before
writing output, including when buffers overlap.

The platform writes the inactive slot and verifies readback before selecting it.
A 96→144 upgrade retains the valid active record while writing the new format.
Corruption/truncation tests cover both versions, mixed orderings, every current
record bit, every shorter length and full-size buffers retaining old trailing
bytes after an incomplete overwrite.

## Migration and recovery export

Import never repurposes old flags or clears old discoveries. Genuine original
fixtures were captured through actual Game input at fresh, partial side-lane,
completed-all-keepsake and completed-required-only states; their provenance and
decoded SHA-256 hashes are under `tests/fixtures/legacy/`.

Older binaries reject full version 2 files. `serializeLegacy` deliberately omits
continuation state while preserving the original campaign and settings. If the
current region is new, the export uses original shore camp, region 0, X 6144,
lane0. Its browser button is labelled **Export original only**. It is not a full backup. Keep the
current 144-byte journal to retain the continuation. The unchanged original
`e376edd` decoder is actually compiled and run against these exports by
`tools/verify_legacy_compatibility.py`.
