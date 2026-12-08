# Lantern Atlas Renaissance 001 — source intake

Experimental / Draft / HOLD. Owner-directed continuation work began on
8 December 2026. No merge, Ready promotion, public release or physical flashing
is authorized by this mission.

## Frozen authority

| Input | Exact identity |
| --- | --- |
| Live main at intake | `e376edd06ef5416a61dbdeb195a496d0c8812784` |
| Main tree | `64c07900c501678b578cdc1d8e7889460d765ac7` |
| Previous documented qualification | `370795c9663ef2c17deb92683d5bc110b9e05b63` |
| Shared content extraction scaffold | `9ad39684728e86162a2821ac54e8595646017432` |
| Scaffold tree | `32348222cb96fce42ba70e8810ff1f623dc55dea` |
| Read-only WANDERER reference | `c6e517f8e944f3591f6745862ce76149a28e50f5` |
| Read-only VISI0NS terrain/display reference | `8a5cab55e814993361ba0aa3724746eacaa110a4` |

The selected donors were resolved through their exact GitHub commit objects.
No concurrent WANDERER experimental source is an input. The original VISI0NS
heightfield/display lineage and attribution remain authoritative; the archived
shore experiment is not substituted.

## Live delivery correction

The mainline Emscripten-cache correction **did pass**:
[run 47967650934](https://github.com/techrote/CYD-WANDER/actions/runs/47967650934)
at `e376edd06ef5416a61dbdeb195a496d0c8812784` completed successfully. Its native,
firmware and browser jobs all passed, including both offline browser executions
and clean-source browser packaging. It produced separate firmware, native
preview, browser game, browser ZIP and browser-check artifacts.

The earlier [run 47966951016](https://github.com/techrote/CYD-WANDER/actions/runs/47966951016)
remains a failed delivery run: browser execution passed but packaging rejected
the untracked Emscripten cache. The cache correction preserves clean-source
checks. These baseline artifacts are not the new expansion's deliverables.

## Shared implementation contract

Exactly three actual specialists own mechanics, authored terrain, and embedded
UI/delivery. The supervising parent owns integration, legacy storage migration,
independent review, source identities and qualification disposition.

Original region IDs 0–5, their saves, unlocks, completion status, first ending and
postgame retain their meaning. The opt-in Far Lanterns journey adds region IDs
6–9 after the original homecoming. It has its own branch order and completion
arc. Optional keepsakes never gate either ending.

The v2 campaign payload is 128 bytes; its journal record is 144 bytes. The
original 80-byte/v1 payload and 96-byte/v1 journal remain importable. Decoding
normalizes legacy records atomically before returning to a platform adapter.
Explicit original-only recovery exports retain a v1 path for older binaries;
new-format records are not claimed to be readable by those binaries.

The baseline native suite was executed before expansion and again after a
runtime recovery. It passed all original suites and 24 renderer previews. Four
legacy fixture pairs were then captured using actual Game movement and input,
including both original branch orders, all keepsakes, optional-free completion,
a partial side lane and a completed postgame location. Their decoded SHA-256
identities are recorded in `tests/fixtures/legacy/manifest.json`.

The 101,376-byte indexed terrain arena, two 5,120-byte RGB565 strips, stock
240 MHz CPU, 40 MHz LCD SPI path and no-PSRAM design remain fixed. Native and
browser results do not establish physical CYD frame timing or touch behavior.
