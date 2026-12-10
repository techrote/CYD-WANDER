# Preserved first-candidate defects

These are development failures, not successful qualification evidence.

- `spillway-lateral-first.log`: the Crown's closed spillway barrier intruded into
  the maximum-lateral lane of the adjacent all-weather bank. Centreline ordinary
  play passed, but actual-terrain sampling found height 72 where the open-lane
  contract is ≤64. The physical barrier was moved beyond the shared shoulder;
  all 72 region/water/repair configurations subsequently passed.
- `first-gameplay-composition.png`, `wrong-ending-art.png` and the original
  source receipt retain the first native Rainward composition. The new ending
  incorrectly reused Hidden Ways' title/art despite the correct fourth-journey
  controller event. It received its own heading, quiet wheel/plant motif and
  fourth-journey caption. Willow's initial vegetation and machinery also shared
  too much green; later new-only palettes/materials distinguish stone and timber.
- `v4-cli-first.log`: the owner transfer CLI accepted 192-byte files but its serial
  response hex-length guard still rejected 384 characters. Exercising the current
  v4 protocol found the omission; the guard and all four-era CLI cases were fixed.
- `closed-profile-route-first.log`: the first new renderer benchmark fixture
  selected the Crown spillway after restoring a live source. The mandatory
  moving-tick guard rejected its stationary result. The fixture now uses the
  always-open crest return. No performance claim is drawn from the rejected run.
- `v3-nvs-boot-first.log`: source `6b862f4e790f1ca12dfdc3aaa8100f0dacdeaf81`
  accepted v3 at the codec and serial boundaries, but the ESP32 boot adapter's
  slot-length filter omitted 176 bytes after the current journal grew to 192.
  Extracted production `readSlot` and boot-selection bodies failed on the genuine
  beginning-v3 NVS slot after passing genuine v1/v2 records. That initial firmware
  is superseded and is not an owner evaluation candidate. The correction admits
  the preserved v3 length without changing NVS writes or erasing old slots. The
  expanded witness tests both slots for genuine v1/v2/v3, a newer v4 slot, torn
  current writes and corrupt-current fallback. Clock, UART and NVS are fake I/O;
  this is a production-source native witness, not physical persistence evidence.
- `local-firefox-process-first.log` and `local-firefox-process-second.log` retain
  two failed local full-browser attempts at the first checkpoint. A browser child
  was killed with signal 9; one failure occurred during the inherited Delta
  journey, another near the first original scene. The logs do not prove a memory
  exhaustion cause. Separate hosted browser results and any later local success
  must retain their own exact source and environment identities.
- `target-baseline-compiler-killed.log`: the exact predecessor build's first
  two-job attempt lost Xtensa `cc1plus` while compiling unchanged LovyanGFX font
  code. Its cause is unproven. A one-job retry linked successfully, but
  `target-baseline-external-receipt.log` exposed that the old receipt writer
  requires outputs beneath the checkout's logical path. Using the normal `.pio`
  path backed by an isolated storage symlink completed the unchanged predecessor
  build and receipt. No target source, flags, clocks or libraries were altered.
- `hosted-ubuntu26-browser-dependencies.log`: hosted run 48628134451 checked the
  corrected NVS source at `73679ab`, but its floating `ubuntu-latest` browser
  runner resolved to Ubuntu 26.04. Playwright 1.62's requested distribution
  packages were unavailable, so browser installation failed before the ordinary
  input tests. No shell or game assertion failed in that job. Linux lanes now
  explicitly select Ubuntu 24.04 and Python 3.12. The subsequent run must pass
  the unchanged browser assertions; this environment failure is not a waiver.
- `local-sanitizer-compiler-killed.log`: the first preparation-reuse sanitizer
  rebuild lost host `cc1plus` while compiling the renderer alongside other
  native work. No sanitizer test executable ran in that failed rebuild. After
  removing reproducible stale test executables and retrying without overlapping
  compilation, the complete native ASan/UBSan suite passed. The log alone does
  not prove the reason for the kill.
- `local-firefox-process-third.log`: the next local Firefox attempt closed after
  the opening screenshot and before the first ordinary pointer action. The new
  shell-input witness was not reached. This failed local attempt remains
  separate from later hosted Linux/Windows qualification.

The original logs remain intact. Subsequent source-bound qualification is
recorded separately. Hardware behaviour was not involved in these findings.
- `windows-chromium-capture-first.log`: Windows Chromium in exact-source run
  48631304798 failed at the initial full-page screenshot, with
  `Page.captureScreenshot: Unable to capture screenshot`, before route
  assertions. Linux Chromium and Windows Firefox passed that source. The shell
  readiness flag precedes the first scheduled canvas paint; the capture driver
  now awaits painted output and animation boundaries, then retries only that
  precise protocol error at most three times with all attempts retained. The
  full-page image and ordinary gameplay gates remain mandatory. The original
  compositor failure's cause is not proven and a later successful run is required.
- `local-review-firefox-page-creation.log`: the first separate review-video check
  lost Firefox while creating its first page. It never loaded the HTML or video,
  so it provides no codec or review-page result. Earlier full four-journey Firefox
  completion remains a distinct successful record. Concurrent linker losses
  prompted coordination and recovery of reproducible build storage; the failure
  log alone does not establish memory exhaustion.
