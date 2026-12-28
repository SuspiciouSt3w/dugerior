#!/usr/bin/env python3
# SPDX-License-Identifier: Apache-2.0
"""Install an unpacked Dugerior release with a single esptool connection."""
import argparse
from contextlib import contextmanager, redirect_stderr, redirect_stdout
import getpass
from ipaddress import IPv4Address
import logging
import os
from pathlib import Path
import re
import shlex
import subprocess
import sys
import tempfile
import time
import venv

from tools import flash, make_record
from tools.flash import check

ROOT = Path(__file__).resolve().parent
ENV = ROOT / ".installer"
PACKAGE = ROOT if (ROOT / "SHA256SUMS").is_file() else ROOT / "out" / "open"


class Parser(argparse.ArgumentParser):
    def error(self, message):
        self.exit(2, "Invalid arguments. Use --help. Never pass Wi-Fi details here.\n")


def arguments():
    parser = Parser(description="Dugerior for classic ESP32", allow_abbrev=False)
    actions = parser.add_subparsers(dest="action", required=True)
    for action in ("check", "install", "restore"):
        p = actions.add_parser(action, allow_abbrev=False)
        if action == "restore":
            p.add_argument("backup", type=Path)
        else:
            p.add_argument("--package", type=Path, default=PACKAGE, help="local image folder")
        if action != "check":
            p.add_argument("--yes-erase-everything", action="store_true", help=(
                "Skip ERASE. An assistant may pass this only after the person "
                "agreed in their own words. Wi-Fi still requires a terminal."))
    return parser.parse_args()


@contextmanager
def quiet():
    # esptool may report MACs, addresses, raw bytes or exception details.
    previous = logging.root.manager.disable
    logging.disable(sys.maxsize)
    try:
        with open(os.devnull, "w") as sink, redirect_stdout(sink), redirect_stderr(sink):
            yield
    finally:
        logging.disable(previous)


def dependencies():
    try:
        with quiet():
            import esptool
            from serial.tools.list_ports import comports
            if esptool.__version__.split(".")[0] == "5":
                return esptool, comports
    except ImportError:
        pass
    python = ENV / ("Scripts/python.exe" if os.name == "nt" else "bin/python")
    check(Path(sys.prefix).resolve() != ENV.resolve(), "Private esptool setup failed.")
    if not python.is_file() or not (ENV / "ready").is_file():
        print("Installing esptool 5 in a private .installer folder here.", flush=True)
        venv.create(ENV, with_pip=True)
        subprocess.run([python, "-m", "pip", "install", "esptool>=5,<6"],
                       check=True, stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL)
        (ENV / "ready").touch()
    raise SystemExit(subprocess.call([python, Path(__file__).resolve(), *sys.argv[1:]]))


def terminal():
    check(sys.stdin.isatty() and sys.stderr.isatty(),
          "Run this command yourself in a terminal. Do not send Wi-Fi details in chat.")


def choose_port(comports):
    with quiet():
        ports = sorted({p.device for p in comports() if "://" not in p.device})
    check(ports, "No serial port found. Check the USB data cable and driver.")
    if len(ports) == 1:
        return ports[0]
    terminal()
    for n, device in enumerate(ports, 1):
        print(n, device)
    choice = input("Board port number: ")
    check(choice in {str(i) for i in range(1, len(ports)+1)}, "No port selected.")
    return ports[int(choice)-1]


def provision(parts):
    terminal()
    try:
        name, password = make_record.credentials(hidden_name=True)
    except (ValueError, getpass.GetPassWarning):
        raise flash.Refusal("Use a hidden terminal, name 1-31 and password 8-63 UTF-8 bytes.")
    path = make_record.KEY
    path.parent.mkdir(mode=0o700, exist_ok=True)
    check(not path.parent.is_symlink(), "Refusing a linked bridge folder.")
    if os.path.lexists(path):
        check(input("Keep and reuse the existing card key? Type KEEP: ") == "KEEP",
              "Cancelled. Existing key unchanged.")
        key = flash.private(path, 32)
        check(key not in (bytes(32), b"\xff"*32), "Invalid card key.")
    else:
        key = make_record.new_key()
        with path.open("xb") as out:
            flash.write_private(out, key)
        check(flash.private(path, 32) == key, "Cannot verify the card key.")
    flash.add_record(parts, make_record.sector(name, password, key))


def save_address(address):
    path = make_record.KEY.with_name("adres.txt")
    fd, tmp = tempfile.mkstemp(dir=path.parent)
    try:
        with os.fdopen(fd, "wb") as out:
            flash.write_private(out, f"{address}\n".encode("ascii"))
        os.replace(tmp, path)
    finally:
        Path(tmp).unlink(missing_ok=True)


def watch(port):
    stages = (
        (b"rst:", "ROM boot"),
        (b"Dugerior classic ESP32 loader", "loader"),
        (b"Linux version", "Linux startup"),
        (b"cedar: init", "Wi-Fi driver"),
        (b"TRACE boot", "system startup"),
        (b"TRACE listening", "bridge service"),
        (b"cedar: try=", "Wi-Fi connection attempt"),
        (b"cedar: carrier up", "Wi-Fi link, waiting for an address"),
        (b"TRACE no data:", "Wi-Fi link without data"),
    )
    deadline = time.monotonic() + 90
    reached = "no recognized boot message"
    pending = b""
    while (remaining := deadline - time.monotonic()) > 0:
        port.timeout = min(0.5, remaining)
        chunk = port.read(min(1024, max(1, port.in_waiting)))
        lines = (pending + chunk).split(b"\n")
        pending = lines.pop()[-1024:]
        for line in lines:
            match = re.match(rb"^TRACE address ([0-9.]{7,15})(?:\s|$)", line)
            if match:
                try:
                    address = IPv4Address(match[1].decode("ascii"))
                except ValueError:
                    continue
                if not (address.is_unspecified or address.is_multicast or address.is_reserved):
                    save_address(address)
                    return
            for marker, stage in stages:
                if marker in line:
                    reached = stage
    raise flash.Refusal("No network address confirmed. Last step: " + reached + ".")


def recovery(path):
    args = [sys.executable, str(Path(__file__).resolve()), "restore", str(path)]
    return subprocess.list2cmdline(args) if os.name == "nt" else shlex.join(args)


def changes(current, target):
    """Leave matching sectors intact. Bound the size of each write."""
    parts = []
    start = None
    for pos in range(0, flash.SIZE, flash.SECTOR):
        end = pos + flash.SECTOR
        same = current[pos:end] == target[pos:end]
        if start is not None and (same or pos - start >= 65536):
            parts.append((start, "backup", target[start:pos]))
            start = None
        if not same and start is None:
            start = pos
    if start is not None:
        parts.append((start, "backup", target[start:]))
    return parts


def run(opts):
    installing = opts.action == "install"
    if opts.action == "restore":
        target = flash.checked_secret(opts.backup, flash.SIZE)
    else:
        check((opts.package / "SHA256SUMS").is_file(),
              "A local image package is needed. Use --package FOLDER.")
        parts = flash.package_images(opts.package)
        print("All five image checksums match.")
    esptool, comports = dependencies()
    port = choose_port(comports)
    writing = False
    try:
        with quiet():
            esp = esptool.detect_chip(port=port, baud=115200)
        try:
            with quiet():
                flash.identify(esp, esptool)
            print("Classic ESP32, 4 MB. Secure boot and flash encryption off.")
            if opts.action == "check":
                return
            print("Reading and checking a full backup. It may contain secrets.", flush=True)
            with quiet():
                esp = esptool.run_stub(esp) if hasattr(esptool, "run_stub") else esp.run_stub()
                check(esp.IS_STUB, "Could not load the RAM stub.")
                backup = flash.backup(esp, verify_chip=True)
            print(f"Private backup verified at {backup}. Keep its .sha256 file too.")
            print("EVERYTHING on the board will be replaced, including all notes.")
            if not opts.yes_erase_everything:
                terminal()
                check(input("Type ERASE to continue: ") == "ERASE", "Cancelled. Flash unchanged.")
            if installing:
                provision(parts)
            else:
                parts = changes(flash.checked_secret(backup, flash.SIZE), target)
            print("Writing and verifying. Keep the board connected.", flush=True)
            with quiet():
                if parts:
                    writing = True
                    flash.write_verified(esp, esptool, parts, installing)
                if installing:
                    esp._port.reset_input_buffer()
                else:
                    check(flash.matches_chip(esp, target), "Restored flash differs from backup.")
                esp.hard_reset()
                if installing:
                    watch(esp._port)
        finally:
            with quiet():
                esp._port.close()
    except BaseException:
        if writing:
            print("Stopped after writing began. To restore the previous contents, run:")
            print(recovery(backup))
        raise
    print("Joined the network. Address saved for the bridge." if installing else "Backup restored and verified.")


def main():
    if sys.version_info < (3, 10):
        sys.exit("Use Python 3.10 or newer.")
    os.umask(0o077)
    opts = arguments()
    try:
        run(opts)
    except flash.Refusal as exc:
        sys.exit(str(exc))
    except (EOFError, KeyboardInterrupt):
        sys.exit("Cancelled.")
    except SystemExit as exc:
        if isinstance(exc.code, int):
            raise
        sys.exit("Device tool stopped.")
    except subprocess.SubprocessError:
        sys.exit("Cannot install esptool. Check Python venv support and internet access.")
    except Exception:
        sys.exit("Stopped. Check local files, permissions, USB cable and serial port access.")


if __name__ == "__main__":
    main()
