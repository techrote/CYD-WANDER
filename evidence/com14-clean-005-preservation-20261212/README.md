# COM14 · WANDER Clean View 005 preservation

Preserved before repurposing this CYD for VISI0NS, 12 December 2026 UTC. The dump covers all 4,194,304 bytes at offset 0, including bootloader, partition table, app images and device save state. The esptool stub independently reported a matching whole-device MD5, then a local encrypt/decrypt round trip produced identical bytes. The app at 0x10000 matched the full 578,000 bytes of [Clean View 005](https://github.com/techrote/CYD-WANDER/commit/d21c1c870b6a2ba356763ccaeb853ffd074c96af). No flash writes or app reset were performed during capture.

- Raw flash SHA-256: `09ab53ef00ea387373469928528bdc666e36bced8217c006d6c2088bae71ab34`
- Clean View 005 app SHA-256: `320ac22aa80d4275559b2db947814fb7dee81991b421370b4c14aaf51b314dc5`
- Encrypted backup SHA-256: `e047f1a80bd928b85ff7fa4eb20924409cd84c35bafe64cf7195d3fb76bf22b1`, 1284318 bytes, Git blob `c2e1b66089e48ca77bf34a3c82bdfd476cc09626`

The only full image in this public repo is authenticated AES-256-GCM ciphertext. The recovery key is delivered separately to the device owner. Keep it out of Git. [Recover script](recover-com14.py) decrypts and validates to a local file only; it never flashes a device. Keep this whole-device backup tied to this CYD; for routine rollback prefer an exact verified app-only restore where bootloader and layout remain unchanged.

`python recover-com14.py com14-original-full.bin.aesgcm com14-backup-recovery-key.hex recovered-com14.bin`
