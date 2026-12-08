"""Contract checks for rejecting incomplete or wrongly addressed firmware."""

import hashlib
import json
from pathlib import Path
import struct
import tempfile
import unittest

from package_firmware import partition_app_size
from package_verify import verify


class PartitionTableTests(unittest.TestCase):
    @staticmethod
    def partition(kind, offset, size):
        return struct.pack("<HBBII16sI", 0x50AA, kind, 0, offset, size, b"app", 0)

    def test_reads_realistic_nvs_then_app_layout(self):
        table = self.partition(1, 0x9000, 0x5000) + self.partition(0, 0x10000, 0x140000)
        self.assertEqual(partition_app_size(table + bytes(64)), 0x140000)

    def test_data_partition_cannot_impersonate_application(self):
        with self.assertRaisesRegex(RuntimeError, "no application"):
            partition_app_size(self.partition(1, 0x10000, 0x140000))

    def test_wrong_application_offset_is_rejected(self):
        with self.assertRaisesRegex(RuntimeError, "no application"):
            partition_app_size(self.partition(0, 0x20000, 0x140000))

    def test_truncated_table_is_rejected(self):
        entry = self.partition(0, 0x10000, 0x140000)
        for length in range(32):
            with self.subTest(length=length), self.assertRaises(RuntimeError):
                partition_app_size(entry[:length])

    def test_corrupt_partition_magic_is_rejected(self):
        entry = self.partition(0, 0x10000, 0x140000)
        with self.assertRaises(RuntimeError):
            partition_app_size(b"\x00\x00" + entry[2:])


class PackageIntegrityTests(unittest.TestCase):
    def setUp(self):
        self.temporary = tempfile.TemporaryDirectory()
        self.directory = Path(self.temporary.name)
        self.data = b"\xe9test firmware image\x00\xff"
        (self.directory / "firmware.bin").write_bytes(self.data)
        self.manifest = {
            "schema": 1,
            "source_commit": "qualification fixture",
            "files": {"firmware.bin": {"bytes": len(self.data),
                                       "sha256": hashlib.sha256(self.data).hexdigest()}},
        }
        self.write_manifest()

    def tearDown(self):
        self.temporary.cleanup()

    def write_manifest(self):
        (self.directory / "manifest.json").write_text(json.dumps(self.manifest), encoding="utf-8")

    def test_intact_package_passes(self):
        self.assertEqual(verify(self.directory), 1)

    def test_single_byte_corruption_is_rejected(self):
        (self.directory / "firmware.bin").write_bytes(self.data[:-1] + b"\x00")
        with self.assertRaisesRegex(ValueError, "mismatch"):
            verify(self.directory)

    def test_truncated_file_is_rejected(self):
        (self.directory / "firmware.bin").write_bytes(self.data[:-1])
        with self.assertRaisesRegex(ValueError, "mismatch"):
            verify(self.directory)

    def test_missing_file_is_rejected(self):
        (self.directory / "firmware.bin").unlink()
        with self.assertRaisesRegex(ValueError, "Missing"):
            verify(self.directory)

    def test_manifest_cannot_read_outside_package(self):
        record = self.manifest["files"].pop("firmware.bin")
        self.manifest["files"]["../firmware.bin"] = record
        self.write_manifest()
        with self.assertRaisesRegex(ValueError, "invalid file name"):
            verify(self.directory)

    def test_empty_manifest_is_rejected(self):
        self.manifest["files"] = {}
        self.write_manifest()
        with self.assertRaisesRegex(ValueError, "no files"):
            verify(self.directory)


if __name__ == "__main__":
    unittest.main()
