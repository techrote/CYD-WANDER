#!/usr/bin/env python3
"""Protocol/CLI tests with simulated serial responses; no ports are opened."""
from contextlib import redirect_stderr, redirect_stdout
import io
from pathlib import Path
import struct
import sys
import tempfile
import types
import unittest
from unittest.mock import patch
import zlib

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "tools"))
import transfer_journal as transfer


def journal(version=4, seed=12345):
    size = {1: 80, 2: 128, 3: 160, 4: 176}[version]
    payload = bytearray(size)
    struct.pack_into("<4sHHI", payload, 0, b"CYDW", version, size, seed)
    struct.pack_into("<h", payload, 24, 24*256)
    payload[29] = 1
    payload[39:43] = bytes((80, 2, 1, 3))
    struct.pack_into("<I", payload, size-4, zlib.crc32(payload[:-4]))
    record = bytearray(struct.pack("<4sHHI", b"WDRJ", version, size+16, 0xffffffff) + payload + bytes(4))
    struct.pack_into("<I", record, len(record)-4, zlib.crc32(record[:-4]))
    return bytes(record)


class Stream:
    def __init__(self, chunks=()):
        self.chunks = list(chunks)
        self.writes = []
    def read_until(self, expected, size):
        assert expected == b"\n" and size == 1024
        return self.chunks.pop(0) if self.chunks else b""
    def write(self, data):
        self.writes.append(data)
        return len(data)
    def flush(self):
        pass


class PendingImportDevice(Stream):
    """Line-oriented transport simulation with an import awaiting only its LF.

    Native parser and production-dispatch tests independently exercise the C++
    authority; this model makes the CLI's exact outgoing handshake observable.
    """
    def __init__(self, current, pending):
        super().__init__()
        self.current = current
        self.pending = bytearray(b"IMPORT " + pending.hex().encode())
        self.imports = 0
    def write(self, data):
        self.writes.append(data)
        for byte in data:
            if byte != 10:
                self.pending.append(byte)
                continue
            command = bytes(self.pending)
            self.pending.clear()
            if command.startswith(b"IMPORT "):
                try:
                    incoming = bytes.fromhex(command[7:].decode("ascii"))
                    transfer.validate_journal(incoming)
                except (ValueError, transfer.TransferError):
                    self.chunks.append(b"ERROR journal failed validation\n")
                else:
                    self.current = incoming
                    self.imports += 1
                    self.chunks.append(b"OK IMPORT\n")
            elif command == b"EXPORT":
                self.chunks.append(b"JOURNAL " + self.current.hex().encode() + b"\n")
            else:
                self.chunks.append(b"ERROR invalid command\n")
        return len(data)


class TransferTests(unittest.TestCase):
    def test_backup_aborts_completed_import_without_applying_it(self):
        current = journal(2, 12345)
        for version in (1, 2, 3, 4):
            with self.subTest(pending_version=version):
                pending = journal(version, 67890)
                device = PendingImportDevice(current, pending)
                self.assertEqual(transfer.export_bytes(device, 1), current)
                self.assertEqual(device.imports, 0)
                self.assertEqual(device.current, current)

    def test_all_formats_and_every_crc_bit(self):
        for version in (1, 2, 3, 4):
            data = journal(version)
            info = transfer.validate_journal(data)
            self.assertEqual((info.version, info.size, info.sequence), (version, len(data), 0xffffffff))
            for index in range(len(data)):
                changed = bytearray(data); changed[index] ^= 1
                with self.assertRaises(transfer.TransferError):
                    transfer.validate_journal(changed)

    def test_every_truncation_and_wrong_length(self):
        data = journal()
        for length in range(len(data)):
            with self.assertRaises(transfer.TransferError):
                transfer.validate_journal(data[:length])
        with self.assertRaises(transfer.TransferError):
            transfer.validate_journal(data+b"x")

    def test_inner_crc_and_version_checked_after_outer_repair(self):
        for field in (12+4, 12+8, 12+6):
            bad = bytearray(journal()); bad[field] ^= 1
            struct.pack_into("<I", bad, len(bad)-4, zlib.crc32(bad[:-4]))
            with self.assertRaises(transfer.TransferError):
                transfer.validate_journal(bad)

    def test_export_recovers_old_error_and_fragmented_line(self):
        data = journal(); encoded = b"JOURNAL "+data.hex().encode()+b"\r\n"
        stream = Stream([b"ERROR interrupted old line\n", b'{"type":"status"}\n', encoded[:30], encoded[30:200], encoded[200:]])
        self.assertEqual(transfer.export_bytes(stream, 1), data)
        self.assertEqual(stream.writes, [b"!\nEXPORT\n"])

    def test_oversized_telemetry_cannot_supply_protocol_suffix(self):
        data = journal()
        stream = Stream([b"x"*1024, b"JOURNAL bad\n", b"JOURNAL "+data.hex().encode()+b"\n"])
        self.assertEqual(transfer.export_bytes(stream, 1), data)

    def test_import_synchronizes_then_waits_for_persist_ack(self):
        data = journal(1)
        stream = Stream([b"JOURNAL "+journal().hex().encode()+b"\n", b"status\n", b"OK IMPORT\n"])
        transfer.import_bytes(stream, data, 1)
        self.assertEqual(stream.writes, [b"!\nEXPORT\n", b"IMPORT "+data.hex().encode()+b"\n"])

    def test_rejected_import_and_ambiguous_ack(self):
        for response in (b"ERROR storage write failed\n", b"OK IMPORTED\n"):
            stream = Stream([b"JOURNAL "+journal().hex().encode()+b"\n", response])
            with self.assertRaises(transfer.TransferError):
                transfer.import_bytes(stream, journal(), 1)

    def test_timeout_does_not_wait_indefinitely(self):
        with patch.object(transfer.time, "monotonic", side_effect=[0.0, 0.0, 2.0]):
            with self.assertRaisesRegex(transfer.TransferError, "Timed out"):
                transfer.read_response(Stream(), b"JOURNAL ", 1)

    def test_partial_write_is_reported(self):
        stream = Stream()
        stream.write = lambda _: 2
        with self.assertRaisesRegex(transfer.TransferError, "Incomplete"):
            transfer.export_bytes(stream, 1)

    def test_backup_refuses_overwrite_then_explicitly_replaces(self):
        with tempfile.TemporaryDirectory() as folder:
            path = Path(folder)/"atlas.wander"
            transfer.write_backup(path, journal(1), False)
            self.assertEqual(path.read_bytes(), journal(1))
            with self.assertRaises(transfer.TransferError):
                transfer.write_backup(path, journal(), False)
            self.assertEqual(path.read_bytes(), journal(1))
            transfer.write_backup(path, journal(), True)
            self.assertEqual(path.read_bytes(), journal())
            self.assertEqual(list(Path(folder).iterdir()), [path])

    def test_offline_verify_never_opens_serial(self):
        with tempfile.TemporaryDirectory() as folder, patch.object(transfer, "open_port") as opening:
            path = Path(folder)/"atlas.wander"; path.write_bytes(journal())
            with redirect_stdout(io.StringIO()):
                self.assertEqual(transfer.main(["verify", str(path)]), 0)
            opening.assert_not_called()

    def test_invalid_restore_is_rejected_before_serial_open(self):
        with tempfile.TemporaryDirectory() as folder, patch.object(transfer, "open_port") as opening:
            path = Path(folder)/"bad.wander"; path.write_bytes(bytes(144))
            with redirect_stderr(io.StringIO()):
                self.assertEqual(transfer.main(["restore", "--port", "EXPLICIT_TEST_PORT", str(path)]), 1)
            opening.assert_not_called()

    def test_port_is_mandatory(self):
        with redirect_stderr(io.StringIO()), self.assertRaises(SystemExit) as result:
            transfer.main(["backup", "atlas.wander"])
        self.assertEqual(result.exception.code, 2)

    def test_named_port_control_lines_are_set_before_open(self):
        events = []
        class FakeSerial:
            def __init__(self, **kwargs):
                events.append(kwargs)
            def open(self):
                events.append((self.port, self.dtr, self.rts))
        with patch.dict(sys.modules, {"serial": types.SimpleNamespace(Serial=FakeSerial)}):
            transfer.open_port("EXPLICIT_TEST_PORT", 115200, 1)
        self.assertIsNone(events[0]["port"])
        self.assertEqual(events[1], ("EXPLICIT_TEST_PORT", False, False))


if __name__ == "__main__":
    unittest.main()
