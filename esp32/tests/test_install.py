# SPDX-License-Identifier: Apache-2.0
"""Only synthetic flash, serial data and terminal input. No USB access."""
from contextlib import redirect_stderr, redirect_stdout
import hashlib
import io
import logging
from pathlib import Path, PureWindowsPath
import shlex
import stat
import sys
import tempfile
from types import SimpleNamespace
import unittest
from unittest.mock import Mock, patch

sys.path.insert(0, str(Path(__file__).resolve().parents[1]))
import install
from tools import flash, make_record

NAME, PASSWORD, KEY = "fake-hidden-network", "dummy-passphrase", b"dummy-card-value" * 2
ORIGINAL = b"!" * flash.SIZE
ADDRESS = "192.0.2.18"
LOG = f"{NAME} {PASSWORD} {KEY.decode()} {ADDRESS}"


class Device:
    CHIP_NAME = "ESP32"
    IS_STUB = False
    fault = ""
    reset = closed = False

    def __init__(self):
        self._port = self
        self.data = bytearray(ORIGINAL)
        self.buffer = (LOG + "\nTRACE boot\ncedar: carrier up\nTRACE address 999.1.2.3\n"
                       "TRACE address " + ADDRESS + " total 80 free 10 KB\n").encode()

    def get_secure_boot_enabled(self):
        return self.fault == "secure"

    def get_flash_encryption_enabled(self):
        return self.fault == "encrypted"

    def flash_id(self):
        return 0x1740ef if self.fault == "size" else 0x1640ef

    def run_stub(self):
        self.IS_STUB = True
        return self

    def read_flash(self, offset, size):
        assert self.IS_STUB
        if self.fault == "verify" and offset:
            return b""
        return bytes(self.data[offset:offset+size])

    def flash_md5sum(self, addr, size):
        assert addr == 0 and size == flash.SIZE
        return "bad" if self.fault == "digest" else hashlib.md5(self.data).hexdigest()

    def erase_region(self, start, length):
        assert start == flash.NOTES and length == flash.SIZE-start
        self.data[start:] = b"\xff" * length

    def reset_input_buffer(self):
        pass

    def hard_reset(self):
        self.reset = True

    def close(self):
        self.closed = True

    @property
    def in_waiting(self):
        return min(11, len(self.buffer))

    def read(self, size):
        assert self.reset and self.timeout <= 0.5
        res, self.buffer = self.buffer[:size], self.buffer[size:]
        return res


def write(esp, parts, **opts):
    assert opts == dict(flash_mode="keep", flash_freq="keep", flash_size="keep")
    print(LOG, file=sys.stderr)
    logging.warning(LOG)
    if esp.fault == "write":
        raise OSError(LOG)
    for offset, data in parts:
        esp.data[offset:offset+len(data)] = data


class Install(unittest.TestCase):
    def setUp(self):
        tmp = tempfile.TemporaryDirectory(prefix="fake space ")
        self.addCleanup(tmp.cleanup)
        self.root = Path(tmp.name)
        self.key = self.root / "bridge/kart.anahtar"
        self.address = self.key.with_name("adres.txt")
        self.board = Device()
        self.api = SimpleNamespace(detect_chip=Mock(return_value=self.board),
                                   attach_flash=Mock(), write_flash=Mock(side_effect=write))
        self.ports = [SimpleNamespace(device="/dev/cu.usbserial-1")]
        self.pkg = self.root / "images"
        self.pkg.mkdir()
        with (self.pkg / "SHA256SUMS").open("w") as manifest:
            for _, name, _ in flash.LAYOUT:
                data = name.encode()*5
                (self.pkg / name).write_bytes(data)
                print(flash.digest(data), name, sep="  ", file=manifest)
        for mock in (patch.object(flash, "ROOT", self.root), patch.object(make_record, "KEY", self.key),
                     patch.object(make_record, "new_key", return_value=KEY),
                     patch.object(install, "PACKAGE", self.pkg),
                     patch.object(install, "dependencies", return_value=(self.api, lambda: self.ports))):
            mock.start()
            self.addCleanup(mock.stop)

    def invoke(self, *args, answers=("ERASE",), tty=True, error=None):
        out = io.StringIO()
        out.isatty = lambda: tty
        argv = ["install.py", *(args or ["install"])]
        log = logging.StreamHandler(out)
        logging.root.addHandler(log)
        try:
            with (patch.object(sys, "argv", argv), patch.object(sys.stdin, "isatty", return_value=tty),
                  patch("builtins.input", side_effect=answers),
                  patch("getpass.getpass", side_effect=[NAME, PASSWORD]) as ask,
                  patch("subprocess.run") as run, patch("subprocess.call") as call,
                  patch("os.umask"), patch.object(install.time, "monotonic", side_effect=range(1000)),
                  redirect_stdout(out), redirect_stderr(out)):
                try:
                    install.main()
                except SystemExit as exc:
                    print(exc.code)
                    self.assertTrue(error and exc.code, "unexpected failure")
                else:
                    self.assertIsNone(error)
                run.assert_not_called()
                call.assert_not_called()
                if not tty:
                    ask.assert_not_called()
        finally:
            logging.root.removeHandler(log)
        output = out.getvalue()
        if error:
            self.assertIn(error, output)
        for secret in (NAME, PASSWORD, KEY.decode(), KEY.hex(), ADDRESS):
            self.assertNotIn(secret, output + str(argv) + str(self.api.detect_chip.call_args))
        for path in self.root.rglob("*"):
            if path.is_file():
                self.assertFalse("record" in path.name)
                if path not in (self.key, self.address):
                    data = path.read_bytes()
                    for secret in (NAME.encode(), PASSWORD.encode(), KEY, ADDRESS.encode()):
                        self.assertFalse(secret in data)
        return output

    def test_preflight(self):
        for fault, message in (("chip", "Classic ESP32 required"), ("size", "4 MB flash"),
                               ("secure", "Secure boot enabled"), ("encrypted", "Flash encryption"),
                               ("digest", "differs from the chip")):
            self.board.CHIP_NAME = "ESP32-S3" if fault == "chip" else "ESP32"
            self.board.fault = fault
            self.invoke(error=message)
            self.assertTrue(self.board.closed)
        self.api.write_flash.assert_not_called()
        self.assertFalse(any(self.root.rglob("backup-*.bin")))

    def test_package_first(self):
        self.invoke("install", "--package", str(self.root), error="local image package")
        (self.pkg / "root.bin").write_bytes(b"!")
        self.invoke(error="SHA256 mismatch")
        self.api.detect_chip.assert_not_called()

    def test_reject_wifi_options_without_echo(self):
        output = io.StringIO()
        with (patch.object(sys, "argv", ["install.py", "install", "--password", PASSWORD]),
              patch("os.umask"), redirect_stderr(output), self.assertRaises(SystemExit)):
            install.main()
        self.assertNotIn(PASSWORD, output.getvalue())
        self.api.detect_chip.assert_not_called()

    def test_check_and_ports(self):
        self.ports.append(SimpleNamespace(device="COM18"))
        for number, port in (("1", "/dev/cu.usbserial-1"), ("2", "COM18")):
            self.invoke("check", answers=[number])
            self.api.detect_chip.assert_called_with(port=port, baud=115200)
        self.assertFalse(self.board.IS_STUB or self.board.reset or (self.root / "backups").exists())
        self.assertIn('"C:\\fake path\\file.bin"', install.subprocess.list2cmdline(
            [str(PureWindowsPath("C:/fake path/file.bin"))]))

    def test_consent_and_terminal(self):
        self.invoke(answers=["erase"], error="Cancelled")
        self.invoke("install", "--yes-erase-everything", tty=False, error="yourself")
        self.api.write_flash.assert_not_called()
        self.assertFalse(self.key.exists())

    def test_failures_and_recovery(self):
        for fault, error in (("write", "Stopped."), ("verify", "Readback failed")):
            self.board.fault = fault
            output = self.invoke(error=error, answers=["ERASE", "KEEP"])
            cmd = next(s for s in output.splitlines() if "install.py" in s and " restore " in s)
            args = shlex.split(cmd)
            self.assertEqual(args[1:3], [str(Path(install.__file__).resolve()), "restore"])
            self.assertEqual(flash.checked_secret(Path(args[3]), flash.SIZE), ORIGINAL)
            self.assertTrue(self.board.closed)
            self.assertFalse(self.board.reset or self.address.exists())

    def test_timeout_and_existing_key(self):
        self.board.buffer = b"TRACE listening\ncedar: carrier up\n"
        self.key.parent.mkdir()
        old = KEY[::-1]
        self.key.write_bytes(old)
        self.key.chmod(0o600)
        self.invoke(answers=["ERASE", "no"], error="Existing key unchanged")
        self.api.write_flash.assert_not_called()
        output = self.invoke(answers=["ERASE", "KEEP"], error="waiting for an address")
        self.assertIn(" restore ", output)
        self.assertFalse(self.address.exists())
        self.assertTrue(self.key.read_bytes() == old == self.board.data[0x28e064:0x28e084])

    def test_install(self):
        self.assertIn("Joined the network", self.invoke())
        self.assertTrue(self.board.reset and self.board.closed)
        self.assertEqual(self.address.read_text().strip(), ADDRESS)
        self.assertTrue(self.key.read_bytes() == KEY)
        self.assertTrue(self.board.data[flash.NOTES:] == b"\xff" * (flash.SIZE-flash.NOTES))
        self.assertTrue(self.board.data[0x28e000:0x28f000] == make_record.sector(
            NAME.encode().ljust(32, b"\0"), PASSWORD.encode().ljust(64, b"\0"), KEY))
        backup, = self.root.rglob("backup-*.bin")
        for path in (self.key, self.address, backup, Path(str(backup)+".sha256")):
            self.assertEqual(stat.S_IMODE(path.stat().st_mode), 0o600)
        self.assertEqual(stat.S_IMODE(backup.parent.stat().st_mode), 0o700)

    def test_restore(self):
        backup = self.root / "previous.bin"
        side = Path(str(backup)+".sha256")
        data = b"X"*flash.SIZE
        backup.write_bytes(data)
        side.write_text(flash.digest(ORIGINAL)+"\n")
        for path in (backup, side):
            path.chmod(0o600)
        self.invoke("restore", str(backup), error="mismatch")
        self.api.detect_chip.assert_not_called()
        side.write_text(flash.digest(data)+"\n")
        self.invoke("restore", str(backup))
        self.assertTrue(self.board.data == data and self.board.reset)
        for _, block in self.api.write_flash.call_args.args[1]:
            self.assertLessEqual(len(block), 65536)

    def test_restore_only_different_sectors(self):
        target = bytearray(ORIGINAL)
        target[4096] = target[8193] = target[-1] = 0
        parts = install.changes(ORIGINAL, target)
        self.assertEqual([(offset, len(data)) for offset, _, data in parts],
                         [(4096, 8192), (flash.SIZE - 4096, 4096)])
        self.assertEqual(install.changes(ORIGINAL, ORIGINAL), [])


if __name__ == "__main__":
    unittest.main()
