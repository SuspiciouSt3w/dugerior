# SPDX-License-Identifier: Apache-2.0
"""Run the real entry points on temporary data, without access to any board."""
import hashlib
import os
from pathlib import Path
import shutil
import subprocess
import sys
import tempfile
import unittest

ROOT = Path(__file__).resolve().parents[1]
OFFSETS = dict(bootloader=0x1000, partitions=0x8000, loader=0x10000,
               kernel=0xd0000, root=0x290000)
ORIGINAL = b"z" * 4194304


def checksum(data):
    return hashlib.sha256(data).hexdigest()


class Flash(unittest.TestCase):
    def setUp(self):
        tmp = tempfile.TemporaryDirectory()
        self.addCleanup(tmp.cleanup)
        self.d = Path(tmp.name)
        (self.d / "tools").mkdir()
        (self.d / "bridge").mkdir()
        for path in ("flash.sh", "tools/flash.py", "tools/make_record.py"):
            shutil.copy(ROOT / path, self.d / path)
        shutil.copy(ROOT / "tests/fake_esptool.py", self.d / "tools/esptool.py")
        self.flash = self.d / "flash.data"
        self.flash.write_bytes(ORIGINAL)
        self.record = self.d / "record.bin"
        self.key = self.d / "bridge/kart.anahtar"
        self.image = self.d / "out/open"
        self.image.mkdir(parents=True)
        self.generate()

    def generate(self, size=4100):
        with (self.image / "SHA256SUMS").open("w") as manifest:
            for name in OFFSETS:
                data = name.encode().ljust(size if name == "kernel" else 91, b"!")
                (self.image / (name + ".bin")).write_bytes(data)
                print(checksum(data), name + ".bin", sep="  ", file=manifest)

    def invoke(self, command, text, error=None, fault="", wifi=None):
        env = dict(os.environ, FAULT=fault)
        env.pop("WIFI", None)
        if wifi is not None:
            env["WIFI"] = wifi
        p = subprocess.run(command, cwd=self.d, input=text, text=True, timeout=10,
                           capture_output=True, env=env)
        output = p.stdout + p.stderr
        if error:
            self.assertNotEqual(p.returncode, 0, output)
            self.assertIn(error, output)
        else:
            self.assertEqual(p.returncode, 0, output)

    def provision(self, text="test-net\nthrowaway\n", error=None):
        # Replace only the hidden prompt so no terminal or secret is needed.
        self.invoke([sys.executable, "-c",
                     "import getpass,runpy; getpass.getpass=input; "
                     "runpy.run_path('tools/make_record.py',run_name='__main__')"],
                    text, error)

    def write(self, *args, answer="yes", error=None, fault="", wifi=None):
        (self.d / "closed").unlink(missing_ok=True)
        (self.d / "reset").unlink(missing_ok=True)
        self.invoke(["./flash.sh", *(args or ["FAKE"])], answer+"\n", error, fault, wifi)
        self.assertTrue((self.d / "closed").exists())
        self.assertEqual((self.d / "reset").exists(), error is None)

    def expect_flash(self, update=False):
        expected = bytearray(ORIGINAL)
        for name, addr in OFFSETS.items():
            if update and name not in ("kernel", "root"):
                continue
            data = (self.image / (name + ".bin")).read_bytes()
            size = (len(data) + 4095) & ~4095
            expected[addr:addr+size] = data.ljust(size, b"\xff")
        if not update:
            expected[0x28e000:0x28f000] = self.record.read_bytes()
            expected[0x380000:] = b"\xff" * 0x80000
        self.assertTrue(self.flash.read_bytes() == expected)

    def test_record(self):
        for text in ("\n", "ş"*16+"\n", "abc\nshort\n", "abc\n"+"x"*64+"\n"):
            self.provision(text, "UTF-8")
            self.assertFalse(self.record.exists())
        self.provision()
        key = self.key.read_bytes()
        self.assertEqual(len(key), 32)
        record = b"SAG1" + b"test-net".ljust(32,b"\0") + b"throwaway".ljust(64,b"\0") + key
        self.assertEqual(self.record.read_bytes(), record.ljust(4096, b"\xff"))
        self.provision(error="Refusing")
        self.assertEqual(self.key.read_bytes(), key)

    def test_install_restore(self):
        self.provision()
        self.write()
        self.expect_flash()
        backup, = (self.d / "backups").glob("*.bin")
        self.assertTrue(backup.read_bytes() == ORIGINAL)
        self.write("restore", "FAKE", str(backup))
        self.assertTrue(self.flash.read_bytes() == ORIGINAL)
        self.assertEqual(len(list(backup.parent.glob("*.bin"))), 2)

    def test_explicit_open(self):
        self.write("FAKE", "--update", wifi="open")
        self.expect_flash(update=True)

    def test_explicit_vendor(self):
        self.image = self.d / "out/vendor"
        self.image.mkdir()
        self.generate(size=123)
        self.write("FAKE", "--update", wifi="vendor")
        self.expect_flash(update=True)

    def test_missing_directory(self):
        self.image.rename(self.d / "out/vendor")
        self.invoke(["./flash.sh", "FAKE"], "yes", "Missing out/open")
        self.assertFalse((self.d / "backups").exists())
        self.assertEqual(self.flash.read_bytes(), ORIGINAL)

    def test_invalid_wifi(self):
        self.invoke(["./flash.sh", "FAKE"], "yes", "WIFI must be", wifi="../open")
        self.assertFalse((self.d / "backups").exists())
        self.assertEqual(self.flash.read_bytes(), ORIGINAL)

    def test_update(self):
        self.write("FAKE", "--update")
        self.expect_flash(update=True)

    def test_refusals(self):
        self.provision()
        for fault, error in [("chip", "Classic ESP32 required"), ("download", "Secure download"),
                             ("secure", "Secure boot"), ("encrypted", "Flash encryption"),
                             ("size", "4 MB flash chip"), ("short", "Incomplete backup")]:
            self.write(fault=fault, error=error)
        self.write(answer="YES", error="Cancelled")
        self.key.write_bytes(bytes(32))
        self.write(error="Record and bridge key differ")
        self.record.chmod(0o644)
        self.write(error="0600")
        (self.image / "kernel.bin").write_bytes(b"bad")
        self.write(error="SHA256 mismatch")
        self.generate(size=1826817)
        self.write(error="Invalid kernel.bin size")
        self.assertTrue(self.flash.read_bytes() == ORIGINAL)

    def test_readback(self):
        self.provision()
        self.write(fault="readback", error="Readback failed")
        self.assertEqual(self.flash.read_bytes()[0x380000:], ORIGINAL[0x380000:])


if __name__ == "__main__":
    unittest.main()
