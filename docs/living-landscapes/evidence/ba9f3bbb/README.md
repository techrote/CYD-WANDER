# Exact runtime evidence — ba9f3bbb

These files retain successful measurements from runtime commit
`ba9f3bbb978238a0b465b70a70b9d5e82625066f`, tree
`4a808310d53069bc293b9a5837d78861ca8f71eb`, and separately labelled predecessor
comparisons. A later delivery commit carries the records; it does not change
the recorded source identities. No physical board was tested.

| Evidence | Meaning |
| --- | --- |
| `hosted-native.log` | Raw successful native job 149455669510 in [run 48631304798](https://github.com/techrote/CYD-WANDER/actions/runs/48631304798), including normal and ASan/UBSan suites, all three frozen readers, extracted actual ESP32 boot/serial path, route/renderer/UI/soak/allocation checks and target-neutral profiling |
| `firefox-offline.json` | 697 local Firefox 153 checks on the actual offline C++/WASM build; fresh four journeys, genuine older save upgrades, input ownership, storage and touch contexts; no page errors or HTTP dependencies |
| `firefox-shell-input.json` | Actual DOM held-key alias and pointer/capture ownership witness; no progress mutation |
| `firefox-fresh-four-journeys.json`, `firefox-fresh-rainward.json` | Complete ordinary browser control traces and scenario checks |
| `firefox-genuine-v3-upgrade.json` | Garden-first optional-free new ending from the immutable v3 fixture, partial reloads and return to earlier journeys |
| `firmware-resources.json` | Clean candidate linked ELF/image sections and actual Xtensa ABI layout, explicit requests and unchanged budgets |
| `predecessor-firmware-resources.json` | Actual exact-6c3 predecessor link and ABI report using the same pinned target toolchain |
| `projection-reuse.json`, two projection CSVs/logs | 2,112 matched uncached/candidate poses and state/RGB565 hashes, zero differences, exact worker work populations |
| Three profile JSONs and `profile-comparison.json` | Same harness: 44 old fixtures and 52 uncached/new fixtures, exact pixels and movement; complete host timings including the higher moving-projection sample |
| `development-gameplay-parity.json` | Earlier isolated reuse experiment's byte-identical 121 Game capture/trace files. Its own experimental source identity is preserved; it is not relabelled as the clean final capture |
| `boot-adapter-sanitized.log` | Local corrected production-source extraction with genuine v1/v2/v3 slot reads and mixed/corrupt current recovery; fake I/O, no device |
| `owner-review-firefox.json`, `owner-review-capture.json` | Later delivery-tool Firefox153 check:4actual clips played at320×240,116galleryimages,2HTMLpages/131localassets,full-pagecapturefirstattempt,noHTTP/pageerrors |
| `delivery-gates-tests.log` | Later package-verifier and asset-link adverse checks; this is delivery-tool qualification, not a runtime or physical result |

The clean native image/clip receipts live beside their complete deliverables in
`../../gameplay`, `../../world-gallery` and `../../motion`. The first is ordinary
Game input, the second explicitly uses fixed renderer fixtures without the HUD,
and the third follows held ordinary input at gentle pace and fixed simulation
time. Each receipt records its exact source inputs and output hashes.

Browser captures made on this host use the actual compiled input fingerprint
`7a4569d4d188be960670caff15c98b0499d011ed8cf9dbdef2a55f85c65e5190`.
The successful Linux/Windows hosted lanes and the failed first Windows Chromium
capture must be read separately. The latter is preserved under `../../adverse`;
full final source/run qualification is recorded by the delivery CI receipts.
