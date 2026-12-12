"""Authenticate and extract the COM14 backup locally; never flashes."""
import hashlib
from pathlib import Path
import sys
import zlib
from cryptography.hazmat.primitives.ciphers.aead import AESGCM

if len(sys.argv) != 4:
    raise SystemExit("Usage: recover-com14.py encrypted-backup key.hex fresh-output.bin")
encrypted, keyfile, output = map(Path, sys.argv[1:])
cipher = encrypted.read_bytes()
if hashlib.sha256(cipher).hexdigest() != "e047f1a80bd928b85ff7fa4eb20924409cd84c35bafe64cf7195d3fb76bf22b1":
    raise SystemExit("Wrong encrypted backup or corrupt download")
key = bytes.fromhex(keyfile.read_text().strip())
header = b"CYD-FLASH-AESGCM-ZLIB-v1"
if not cipher.startswith(header) or len(key) != 32:
    raise SystemExit("Unexpected backup format or key length")
n = len(header)
raw = zlib.decompress(AESGCM(key).decrypt(cipher[n:n+12], cipher[n+12:], header))
if len(raw) != 4194304 or hashlib.sha256(raw).hexdigest() != "09ab53ef00ea387373469928528bdc666e36bced8217c006d6c2088bae71ab34":
    raise SystemExit("Recovered data did not match the physical capture")
with output.open("xb") as f:
    f.write(raw)
print("Verified 4 MiB raw flash recovered; no device action performed.")
