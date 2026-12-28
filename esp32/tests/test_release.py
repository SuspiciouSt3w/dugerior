# SPDX-License-Identifier: Apache-2.0
"""Synthetic release scan failures. No access to real provisioning data."""
import os
from pathlib import Path
import sys
import unittest

sys.path.insert(0, str(Path(__file__).resolve().parents[1]))
from tools.release_scan import check_bytes, check_name, header_notices


class Scan(unittest.TestCase):
    def test_names(self):
        for name in ("libphy.a", "libnet80211.a", "out/vendor/kernel.bin", "bridge/adres.txt",
                     "kart.anahtar", "backups/copy", "record.bin", "credentials.key", "../file"):
            with self.subTest(name=name), self.assertRaises(SystemExit):
                check_name(name)

    def test_content(self):
        for data in (os.fsencode(Path.cwd()), b"SAG1" + bytes(128) + b"\xff"*3964,
                     b"wifi_" + b"password=synthetic", b"!<arch>\n"):
            with self.assertRaises(SystemExit):
                check_bytes("fake.c", data)

    def test_notice(self):
        block = b"/* Copyright 1900\n License text.\n No warranty. */"
        self.assertEqual(header_notices(block + b"\nint value;"), block)


if __name__ == "__main__":
    unittest.main()
