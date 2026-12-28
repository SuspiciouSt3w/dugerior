#!/usr/bin/env python3
# SPDX-License-Identifier: Apache-2.0
"""Provision a Dugerior SAG1 sector and the matching raw bridge key."""

import getpass
import hashlib
import os
from pathlib import Path
import secrets
import sys
import warnings

ROOT = Path(__file__).resolve().parents[1]
RECORD = ROOT / "record.bin"
KEY = ROOT / "bridge" / "kart.anahtar"
CHECKSUM = ROOT / "record.bin.sha256"


def field(text, minimum, width, label):
    raw = text.encode("utf-8")
    # The vendor driver explicitly clears the final byte of each field.
    if b"\0" in raw or not minimum <= len(raw) < width:
        raise ValueError(f"{label} must be {minimum} to {width - 1} UTF-8 bytes without NUL.")
    return raw.ljust(width, b"\0")


def credentials(hidden_name=False):
    with warnings.catch_warnings():
        warnings.simplefilter("error", getpass.GetPassWarning)
        ask = getpass.getpass if hidden_name else input
        name = field(ask("Network name fragment (strongest containing match): "), 1, 32, "Name")
        password = field(getpass.getpass("WPA2 password: "), 8, 64, "Password")
    return name, password


def new_key():
    key = secrets.token_bytes(32)
    while key in (bytes(32), b"\xff" * 32):
        key = secrets.token_bytes(32)
    return key


def sector(name, password, key):
    return (b"SAG1" + name + password + key).ljust(4096, b"\xff")


def main():
    if len(sys.argv) != 1:
        sys.exit("Usage: python3 tools/make_record.py (no arguments)")
    paths = (RECORD, KEY, CHECKSUM)
    if any(os.path.lexists(path) for path in paths):
        sys.exit("Refusing to replace an existing record, key or checksum.")
    name, password = credentials()
    key = new_key()
    record = sector(name, password, key)
    checksum = (hashlib.sha256(record).hexdigest() + "\n").encode("ascii")
    created = []
    try:
        for path, data in zip(paths, (record, key, checksum)):
            fd = os.open(path, os.O_WRONLY | os.O_CREAT | os.O_EXCL, 0o600)
            created.append(path)
            with os.fdopen(fd, "wb") as out:
                os.fchmod(fd, 0o600)
                out.write(data)
                out.flush()
                os.fsync(fd)
    except BaseException:
        for path in reversed(created):
            path.unlink(missing_ok=True)
        raise
    print("Created record.bin, its checksum and bridge/kart.anahtar. Keep them private.")


if __name__ == "__main__":
    try:
        main()
    except (EOFError, KeyboardInterrupt, getpass.GetPassWarning):
        sys.exit("Cancelled or hidden input unavailable.")
    except UnicodeError:
        sys.exit("Invalid input encoding.")
    except ValueError as error:
        sys.exit(str(error))
    except OSError:
        sys.exit("Cannot create private files. Check permissions and existing files.")
