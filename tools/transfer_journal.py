#!/usr/bin/env python3
"""Owner-invoked .wander backup/restore over one explicitly named serial port.

  python tools/transfer_journal.py verify lantern-atlas.wander
  python tools/transfer_journal.py backup --port COM5 lantern-atlas.wander
  python tools/transfer_journal.py restore --port /dev/ttyUSB0 lantern-atlas.wander

Transfers require pyserial. Offline verification uses only the standard library.
The tool never discovers ports, flashes firmware, or opens an unspecified port.
"""
from __future__ import annotations

import argparse
from dataclasses import dataclass
import os
from pathlib import Path
import re
import struct
import sys
import tempfile
import time
import zlib


class TransferError(RuntimeError):
    pass


@dataclass(frozen=True)
class Journal:
    version: int
    sequence: int
    size: int


def validate_journal(data: bytes) -> Journal:
    """Check exact framing and both CRCs; C++ remains semantic authority."""
    if len(data) not in (96, 144, 176, 192):
        raise TransferError("Journal must contain exactly 96, 144, 176 or 192 bytes")
    version = {96: 1, 144: 2, 176: 3, 192: 4}[len(data)]
    payload_size = len(data) - 16
    if data[:4] != b"WDRJ" or struct.unpack_from("<HH", data, 4) != (version, len(data)):
        raise TransferError("Journal envelope version or length is invalid")
    if struct.unpack_from("<I", data, len(data)-4)[0] != zlib.crc32(data[:-4]):
        raise TransferError("Journal envelope CRC does not match")
    payload = data[12:-4]
    if payload[:4] != b"CYDW" or struct.unpack_from("<HH", payload, 4) != (version, payload_size):
        raise TransferError("Campaign payload version or length is invalid")
    if struct.unpack_from("<I", payload, len(payload)-4)[0] != zlib.crc32(payload[:-4]):
        raise TransferError("Campaign payload CRC does not match")
    return Journal(version, struct.unpack_from("<I", data, 8)[0], len(data))


def read_journal(path: Path) -> tuple[bytes, Journal]:
    if path.stat().st_size not in (96, 144, 176, 192):
        raise TransferError("Journal must contain exactly 96, 144, 176 or 192 bytes")
    data = path.read_bytes()
    return data, validate_journal(data)


def read_response(stream, prefix: bytes, timeout: float, *, recovering: bool = False) -> bytes:
    deadline = time.monotonic() + timeout
    discard = False
    pending = bytearray()
    last_error = ""
    while time.monotonic() < deadline:
        raw = stream.read_until(b"\n", size=1024)
        if not raw:
            continue
        if discard:
            if raw.endswith(b"\n"):
                discard = False
            continue
        if len(pending) + len(raw) > 1024:
            pending.clear()
            discard = not raw.endswith(b"\n")
            continue
        pending.extend(raw)
        if not raw.endswith(b"\n"):
            continue
        line = bytes(pending).rstrip(b"\r\n")
        pending.clear()
        if line.startswith(b"ERROR "):
            last_error = line[6:].decode("ascii", "replace")
            if not recovering:
                raise TransferError("Device rejected transfer: " + last_error)
        elif line.startswith(prefix):
            return line[len(prefix):]
        # Startup logs and normal bounded status telemetry are not protocol.
    detail = f"; last device error: {last_error}" if last_error else ""
    raise TransferError(f"Timed out waiting for {prefix.decode('ascii').strip()}{detail}")


def export_bytes(stream, timeout: float) -> bytes:
    # Invalidate a pending command before its newline: a bare LF could commit
    # an interrupted IMPORT whose complete hex payload had already arrived.
    # '!' is not a game command when idle, and makes any active line invalid.
    # The read-only EXPORT reply then confirms synchronization for an IMPORT;
    # errors from the cancelled old line are ignored while waiting for it.
    command = b"!\nEXPORT\n"
    if stream.write(command) != len(command):
        raise TransferError("Incomplete serial command write")
    stream.flush()
    encoded = read_response(stream, b"JOURNAL ", timeout, recovering=True)
    if len(encoded) not in (192, 288, 352, 384) or not re.fullmatch(rb"[0-9A-Fa-f]+", encoded):
        raise TransferError("Device returned malformed journal hex")
    result = bytes.fromhex(encoded.decode("ascii"))
    validate_journal(result)
    return result


def import_bytes(stream, data: bytes, timeout: float) -> None:
    validate_journal(data)
    export_bytes(stream, timeout)
    command = b"IMPORT " + data.hex().encode("ascii") + b"\n"
    if stream.write(command) != len(command):
        raise TransferError("Incomplete serial command write")
    stream.flush()
    suffix = read_response(stream, b"OK IMPORT", timeout)
    if suffix:
        raise TransferError("Device returned an ambiguous import acknowledgement")


def open_port(port: str, baud: int, timeout: float):
    if not port:
        raise TransferError("An explicit --port is required")
    try:
        import serial
    except ImportError as error:
        raise TransferError("Serial transfer requires pyserial: python -m pip install pyserial==3.5") from error
    # Configure control lines before opening to avoid intentionally pulsing the
    # ESP32 reset/boot pins. Only the user-specified port is ever accessed.
    stream = serial.Serial(port=None, baudrate=baud, timeout=min(0.1, timeout), write_timeout=timeout)
    stream.dtr = False
    stream.rts = False
    stream.port = port
    stream.open()
    return stream


def write_backup(path: Path, data: bytes, overwrite: bool) -> None:
    validate_journal(data)
    if path.exists() and not overwrite:
        raise TransferError(f"Backup already exists: {path}; choose another name or use --overwrite")
    temporary = None
    try:
        with tempfile.NamedTemporaryFile(prefix=".wander-", suffix=".tmp", dir=path.parent, delete=False) as file:
            temporary = Path(file.name)
            file.write(data)
            file.flush()
            os.fsync(file.fileno())
        if overwrite:
            os.replace(temporary, path)
        else:
            # A same-directory hard link publishes the complete file without
            # replacing a destination created after the existence check.
            os.link(temporary, path)
    finally:
        if temporary is not None:
            temporary.unlink(missing_ok=True)


def main(argv: list[str] | None = None) -> int:
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    commands = parser.add_subparsers(dest="command", required=True)
    verify = commands.add_parser("verify", help="Check local journal framing and both CRCs without serial access")
    verify.add_argument("file", type=Path)
    for name in ("backup", "restore"):
        command = commands.add_parser(name, help="Back up the device journal" if name == "backup" else "Restore this journal to the specified device")
        command.add_argument("--port", required=True, help="Exact verified device port, for example COM5 or /dev/ttyUSB0")
        command.add_argument("--baud", type=int, default=115200)
        command.add_argument("--timeout", type=float, default=10.0)
        command.add_argument("file", type=Path)
        if name == "backup":
            command.add_argument("--overwrite", action="store_true", help="Explicitly replace an existing backup file")
    args = parser.parse_args(argv)
    try:
        if args.command == "verify":
            _, info = read_journal(args.file)
            print(f"Verified journal framing and both CRCs: v{info.version}, {info.size} bytes, sequence {info.sequence}")
            print("Full campaign semantics are validated by the shared C++ parser during restore.")
            return 0
        if not 0.1 <= args.timeout <= 120 or args.baud <= 0:
            raise TransferError("Use a positive baud rate and a timeout from 0.1 to 120 seconds")
        incoming = None
        if args.command == "restore":
            incoming, _ = read_journal(args.file)  # Reject before opening a port.
        elif args.file.exists() and not args.overwrite:
            raise TransferError(f"Backup already exists: {args.file}; choose another name or use --overwrite")
        with open_port(args.port, args.baud, args.timeout) as stream:
            if args.command == "backup":
                data = export_bytes(stream, args.timeout)
                write_backup(args.file, data, args.overwrite)
                print(f"Backed up {len(data)} verified journal bytes from {args.port} to {args.file}")
            else:
                import_bytes(stream, incoming, args.timeout)
                print(f"Device {args.port} accepted and persisted the restored journal")
        return 0
    except (OSError, ValueError, TransferError) as error:
        print(f"Journal transfer failed: {error}", file=sys.stderr)
        return 1


if __name__ == "__main__":
    raise SystemExit(main())
