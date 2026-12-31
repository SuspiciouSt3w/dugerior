#!/usr/bin/env python3
# SPDX-License-Identifier: Apache-2.0
"""Keep one esptool connection from identification through readback."""

import argparse
import hashlib
import os
from pathlib import Path
import re
import stat
import sys
import tempfile

ROOT = Path(__file__).resolve().parents[1]
SIZE = 4194304
SECTOR = 4096
NOTES = 0x380000
# Maximum file lengths, including the deliberately stricter kernel limit. The root partition ends where the notes begin.
LAYOUT = (
    (0x1000, "bootloader.bin", 0x7000),
    (0x8000, "partitions.bin", SECTOR),
    (0x10000, "loader.bin", 0x10000),
    (0xD0000, "kernel.bin", 1826816),
    (0x290000, "root.bin", 983040),
)


class Refusal(SystemExit):
    """A safe, user-facing validation error."""


def check(ok, message):
    if not ok:
        raise Refusal(message)


def digest(data):
    return hashlib.sha256(data).hexdigest()


def private(path, size):
    info = path.lstat()
    check(stat.S_ISREG(info.st_mode) and (os.name == "nt" or stat.S_IMODE(info.st_mode) == 0o600),
          f"Expected a regular mode 0600 file at {path}")
    check(info.st_size == size, f"{path} must be exactly {size} bytes.")
    data = path.read_bytes()
    check(len(data) == size, f"Short or oversized read from {path}")
    return data


def checked_secret(path, size):
    data = private(path, size)
    expected = private(Path(str(path) + ".sha256"), 65)
    check(expected == (digest(data) + "\n").encode(), f"SHA256 mismatch for {path}")
    return data


def write_private(out, data):
    if os.name != "nt":
        os.fchmod(out.fileno(), 0o600)
    out.write(data)
    out.flush()
    os.fsync(out.fileno())


def matches_chip(esp, data):
    # This is the checksum provided by the ESP32 ROM and RAM stub.
    return esp.flash_md5sum(0, SIZE) == hashlib.md5(data, usedforsecurity=False).hexdigest()


def backup(esp, verify_chip=False):
    directory = ROOT / "backups"
    directory.mkdir(mode=0o700, exist_ok=True)
    check(not directory.is_symlink(), "Refusing a linked backup folder.")
    if os.name != "nt":
        directory.chmod(0o700)
    print("Reading all 4194304 bytes before any changes...")
    data = esp.read_flash(0, SIZE)
    check(len(data) == SIZE, "Incomplete backup read. Stopping.")
    if verify_chip:
        check(matches_chip(esp, data), "Backup differs from the chip. Stopping.")
    fd, name = tempfile.mkstemp(prefix="backup-", suffix=".bin", dir=directory)
    path = Path(name)
    side = Path(name + ".sha256")
    created = [path]
    try:
        with os.fdopen(fd, "wb") as out:
            write_private(out, data)
        with side.open("xb") as out:
            created.append(side)
            write_private(out, (digest(data) + "\n").encode())
        check(checked_secret(path, SIZE) == data, "Backup verification failed.")
    except BaseException:
        for item in reversed(created):
            item.unlink(missing_ok=True)
        raise
    print(f"Verified private backup at {path} (keep its .sha256 file).")
    return path


def check_root(kernel, size):
    # Old kernels round the 0xf0000 window down to 512 KiB. Check the built-in device tree.
    if size <= 524288:
        return
    node = kernel.partition(b"flash@40290000\0")[2].partition(b"partitions\0")[0]
    check(size <= NOTES - 0x290000 and b"mtd-rom\0" in node and
          bytes.fromhex("40290000 00100000") in node[:128],
          "Large root.bin requires the matching kernel with a 1 MiB flash window.")


def package_images(directory, update=False):
    hashes = {}
    for line in (directory / "SHA256SUMS").read_text(encoding="ascii").splitlines():
        match = re.fullmatch(r"([0-9a-f]{64})  ([a-z0-9.]+)", line)
        check(match and match[2] not in hashes, "Malformed SHA256SUMS.")
        hashes[match[2]] = match[1]
    pair = {"kernel.bin", "root.bin"}
    check(set(hashes) == {name for _, name, _ in LAYOUT} or (update and set(hashes) == pair),
          "Unexpected image manifest.")
    parts = []
    for offset, name, limit in LAYOUT:
        if update and name not in pair:
            continue
        data = (directory / name).read_bytes()
        check(0 < len(data) <= limit, f"Invalid {name} size (limit {limit} bytes).")
        check(digest(data) == hashes[name], f"SHA256 mismatch for {name}")
        parts.append((offset, name, data))
    files = {name: data for _, name, data in parts}
    check_root(files["kernel.bin"], len(files["root.bin"]))
    return parts


def images(directory, update):
    parts = package_images(directory, update)
    if not update:
        record = checked_secret(ROOT / "record.bin", SECTOR)
        check(record[:4] == b"SAG1" and record[132:] == b"\xff" * (SECTOR - 132),
              "Invalid SAG1 sector.")
        check(record[100:132] == private(ROOT / "bridge" / "kart.anahtar", 32),
              "Record and bridge key differ.")
        add_record(parts, record)
    return parts


def add_record(parts, record):
    parts.insert(4, (0x28E000, "record.bin", record))


def identify(esp, esptool):
    check(esp.CHIP_NAME == "ESP32", "Classic ESP32 required.")
    check(not getattr(esp, "secure_download_mode", False), "Secure download mode detected.")
    check(esp.get_secure_boot_enabled() == False, "Secure boot enabled or unknown.")
    check(esp.get_flash_encryption_enabled() == False, "Flash encryption enabled or unknown.")
    esptool.attach_flash(esp)
    # JEDEC capacity byte 0x16 means 2**22 bytes.
    ident = esp.flash_id()
    check((ident >> 16) & 0xff == 0x16 and ident & 0xff not in (0, 255),
          "Expected a recognized 4 MB flash chip.")
    print("Classic ESP32, 4 MB flash, secure boot and flash encryption off.")


def write_verified(esp, esptool, parts, install):
    # Write the exact bytes already checked, even if a file changes during the prompt.
    esptool.write_flash(esp, [(offset, data) for offset, _, data in parts],
                        flash_mode="keep", flash_freq="keep", flash_size="keep")
    for offset, label, data in parts:
        check(digest(esp.read_flash(offset, len(data))) == digest(data),
              f"Readback failed for {label}. Keep the backup for recovery.")
    if install:
        esp.erase_region(NOTES, SIZE - NOTES)
        check(esp.read_flash(NOTES, SIZE - NOTES) == b"\xff" * (SIZE - NOTES),
              "Notes erase verification failed.")


def main():
    parser = argparse.ArgumentParser(prog="flash.sh", allow_abbrev=False, usage="[WIFI=open|vendor] %(prog)s PORT [--update] | %(prog)s restore PORT BACKUP")
    parser.add_argument("--update", action="store_true")
    parser.add_argument("args", nargs="+")
    opts = parser.parse_args()
    restore = opts.args[0] == "restore"
    if (restore and (opts.update or len(opts.args) != 3)) or (not restore and len(opts.args) != 1):
        parser.error("invalid arguments")
    port = opts.args[1] if restore else opts.args[0]
    check("://" not in port, "Use a local serial device.")
    if not restore:
        wifi = os.environ.get("WIFI", "open")
        check(wifi in ("open", "vendor"), "WIFI must be open or vendor")
        directory = ROOT / "out" / wifi
        check(directory.is_dir(), f"Missing out/{wifi}. Run WIFI={wifi} ./build.sh image first.")
        print(f"Using out/{wifi}")
    os.umask(0o077)
    import esptool

    check(esptool.__version__.split(".")[0] == "5", "Install esptool 5.x.")
    esp = esptool.detect_chip(port=port, baud=115200)
    try:
        identify(esp, esptool)
        esp = esptool.run_stub(esp) if hasattr(esptool, "run_stub") else esp.run_stub()
        check(esp.IS_STUB, "Could not load the RAM stub.")
        check(callable(getattr(esptool, "write_flash", None)), "Missing esptool write API.")
        backup(esp)
        if restore:
            path = Path(opts.args[2])
            parts = [(0, "full backup including notes and credentials", checked_secret(path, SIZE))]
        else:
            parts = images(directory, opts.update)
        install = not (restore or opts.update)
        print("Erase and replace these ranges (end excluded):")
        for offset, label, data in parts:
            end = offset + (len(data) + SECTOR - 1) // SECTOR * SECTOR
            print(f"  0x{offset:06x}..0x{end:06x}  {label} ({len(data)} bytes)")
        if install:
            check(callable(getattr(esp, "erase_region", None)), "Missing esptool erase API.")
            print("  0x380000..0x400000  ERASE ALL NOTES")
        if opts.update:
            print("Record and notes will be preserved.")
        if not restore:
            print("The loader also tests and erases scratch sector 0x28f000 at boot.")
        check(input("Type yes to proceed: ") == "yes", "Cancelled. Flash unchanged.")
        write_verified(esp, esptool, parts, install)
        print("Readback verified. Resetting.")
        esp.hard_reset()
    finally:
        esp._port.close()


if __name__ == "__main__":
    try:
        main()
    except (KeyboardInterrupt, EOFError):
        sys.exit("Interrupted. Keep any completed backup.")
    except ImportError:
        sys.exit("Install esptool 5.x in this Python environment.")
    except Exception as error:
        sys.exit(f"Stopped ({type(error).__name__}). Check the device, esptool API and local files.")
