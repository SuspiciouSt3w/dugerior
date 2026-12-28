# SPDX-License-Identifier: Apache-2.0
"""Offline checks against the generated image. No device access."""
import hashlib
from pathlib import Path
import sys
import unittest

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "tools"))
from check_bootloader import check_config, check_image


class Bootloader(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        image = ROOT / "build/image"
        cls.boot = (image / "bootloader.bin").read_bytes()
        cls.table = (image / "partitions.bin").read_bytes()
        cls.config = (image / "idf/config/sdkconfig.h").read_text()

    def test_source(self):
        check_config(self.config)
        check_image(self.boot, self.table)

    def test_header(self):
        for pos, bit in ((0, 1), (2, 1), (3, 1), (3, 16), (12, 1)):
            data = bytearray(self.boot[:-32])
            data[pos] ^= bit
            with self.assertRaisesRegex(SystemExit, "DIO"):
                check_image(data + hashlib.sha256(data).digest(), self.table)

    def test_layout(self):
        with self.assertRaisesRegex(SystemExit, "length"):
            check_image(bytes(0x7001), self.table)
        with self.assertRaisesRegex(SystemExit, "hash"):
            check_image(self.boot[:-1] + bytes([self.boot[-1] ^ 1]), self.table)
        with self.assertRaisesRegex(SystemExit, "table"):
            check_image(self.boot, self.table[:2] + b"\x01" + self.table[3:])

    def test_config(self):
        for option in ("SECURE_BOOT", "SECURE_FLASH_ENC_ENABLED", "BOOTLOADER_APP_ROLLBACK_ENABLE",
                       "BOOTLOADER_APP_ANTI_ROLLBACK"):
            with self.assertRaisesRegex(SystemExit, option):
                check_config(self.config + f"\n#define CONFIG_{option} 1\n")


if __name__ == "__main__":
    unittest.main()
