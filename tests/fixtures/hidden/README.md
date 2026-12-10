# Genuine Hidden Ways v3 journals

The producer is the unchanged qualified commit
`6c3a013c1957daa47b718a858ca4d8a9f75ece2d`, tree
`cc00462366b02fe02903b5cac60c943941e16299`. `manifest.json` records exact byte
counts, hashes and provenance. These fixtures are old-produced journals, not
new-code encodings with a patched version field.

The beginning fixture is the176-byte archived
`docs/hidden-ways/browser-review-383/hidden-current-v3.wander` from that commit.
The complete fixture ran `completeJourney(game,true,false)` and
`hiddenJourney(game,true,false)` from its unchanged ordinary keyboard/pointer
C++ drivers. The production v3 codec exported sequence37. No progression,
position, discovery, route or completion fields were injected.

`capture_driver.cpp` retains the short producer harness. Compile it with the
frozen tree's `include` and `tests` directories in the include path, and all
frozen `src/game`, `src/render`, `src/display` and `src/ui` C++ sources. Run from
the frozen checkout and provide an output `.wander` path. Its static assertions
reject compilation against a later codec. Convert the resulting bytes to hex
and compare the manifest hash; changing the fixture requires new evidence,
not merely updating an expected value.

The completed fixture is bundled as an explicitly labelled evaluation journal
for immediate Rainward access. Import is a normal player choice; the offline
page never automatically overwrites a user's journal.
