# Specialist A final instructions and recovery review

Reviewed runtime commit `0408f814d9823e40ca849dd20b6211284867ee43`, tree `b5f2b0c898bf4eeff938feaf09d1159606eafa31`.

**Disposition: no new runtime blocker found; small documentation corrections recommended.** This is a source and existing-evidence review, not a new physical-board qualification. No runtime files were changed and no exhaustive suite was repeated. Exact reviewed-file hashes and witness input comparisons are in `source-identity.json` beside this report.

## Concrete instruction corrections

| Document | Finding | Recommended correction |
| --- | --- | --- |
| START-HERE / README, save compatibility | “80-byte campaigns/payloads ... remain accepted/importable” can be read as a public file-import promise. The core accepts 80-byte legacy payloads, but browser Restore, serial IMPORT and the CLI accept complete 96/144-byte journal files. | Distinguish core payload migration from file imports: original 96-byte `.wander` journals and current 144-byte journals are restorable. |
| START-HERE, Aether table; README continuation paragraph | The Aether row places route unlocks alongside receiver alignment, although Foundry/Verdant unlock only when Aether's beacon is lit. | Say explicitly that lighting Aether's beacon opens Foundry and Verdant. |
| START-HERE / README, keyboard controls | Atlas entry is documented, but selecting reaches, switching pages and starting/travelling by keyboard are omitted. | Add: in the atlas, Left/Right selects a reach, Up/Down switches atlas pages after homecoming, and Enter/Space begins or travels. Browser-page help already describes this. |
| SAVE-FORMAT, recovery export | “labelled original-only recovery” does not match the button. | Use the actual label “Export original only”. |
| README, native check commands | `unittest discover -s tools` does not discover the two new Python test files under `tests`. Hosted CI runs them explicitly. | Optionally list `python tests/journal_transfer_cli_test.py`, `python tests/serial_dispatch_test.py`, and its `--sanitize` variant. |
| START-HERE, launch | “The first Enter ... opens the introduction” assumes a new journey. Existing saves continue instead. | Prefix this instruction with “For a new journey”. |

A smaller portability note: the CLI's default no-overwrite publication uses a same-directory hard link. A destination filesystem without hard-link support will report an OS error. A fresh destination filename with explicit `--overwrite` uses atomic replacement instead; normal NTFS/Linux destinations support the default. This is not a gameplay blocker and was not physically tested here.

## Gameplay and recovery cross-check

The original six-reach prerequisites and original homecoming remain intact. Continuation preview is separate from opt-in. Aether's beacon opens the two branches, both branch beacons open the Observatory, and the second homecoming occurs at Aether camp after all four new beacons. Optional keepsakes never gate either ending; 80% collection with an ending complete is valid.

The implementation provides three distinct normal-input patterns: comparing authored bearings, reversible intake/bypass configuration with an explicit gauge test, and a forgiving three-note prefix. Wrong choices are harmless; intermediate configuration and remembered notes survive saves and travel. Returning to camp or using atlas travel does not clear progression. The original ending and continuation ending remain independently recorded. This remains bounded trail/lane exploration; the instructions accurately avoid unrestricted-roaming or numerical-triangulation claims.

The documented serial command lines match the CLI. Backups are synchronized with `!\nEXPORT\n`, which cancels a pending complete import before its newline instead of accidentally committing it. Restore accepts complete legacy/current journals, requires semantic validation on the shared C++ codec, stages and reads back NVS before live replacement, and reports cleanup failure explicitly. Legacy-only export preserves original discoveries/settings and relocates a new-reach position to the original shore camp. The flash image offsets and explicit-port scripts agree with START-HERE. No board port was opened for this review.

## Existing final witness checked

`build/game-preview/source-identity.json` names the reviewed commit/tree and marks ordinary input true, teleportation false, source dirty false. All **33 browser input hashes** and **32 firmware input hashes** still match the current files. This comparison excludes the concurrently edited reporting/gallery files from any claim of a clean working tree.

The source-bound witness reports **109,139 checks passed**, with both original/continuation branch orders, optional-free completion, all optional keepsakes, interrupted/reloaded mechanisms, reversal/reconfiguration and postgame. Its controller driver uses ordinary key/pointer paths and movement; it does not inject discovery flags or teleport poses. The final native and ASan/UBSan logs also include the bounded stability run: 360,000 fixed 17 ms updates, 102 simulated minutes, 3,000 selected rendered frames, 240 reloads, 120 region visits and preserved state digest `4166951387260755874`. Simulated time is not physical elapsed time or physical CYD frame rate. LeakSanitizer and physical touch/serial/NVS power-loss acceptance remain outside this evidence.
