#!/usr/bin/env python3
# SPDX-License-Identifier: Apache-2.0
"""Check boot artifacts without a serial connection."""
import hashlib
from pathlib import Path
import struct
import sys


def require(ok, message):
    if not ok:
        raise SystemExit(message)


def check_image(data, table):
    require(24 <= len(data) <= 0x8000 - 0x1000, "Bootloader length outside slot")
    # ESP image magic, DIO, 4 MB (high nibble), 40 MHz (low), ESP32 chip ID.
    require(data[0] == 0xe9 and data[2:4] == b"\x02\x20" and data[12:14] == b"\0\0",
            "Expected ESP32 DIO 40 MHz 4 MB")
    require(data[23] == 1 and hashlib.sha256(data[:-32]).digest() == data[-32:],
            "Bootloader validation hash mismatch")
    require(hashlib.sha256(table).hexdigest() ==
            "010bd5331134b4bdcf7afabbf250e24fd6445ff115f18f87ff9518993f37bc06",
            "Partition table changed")
    apps = []
    for pos in range(0, len(table), 32):
        magic, kind, subtype, offset, size = struct.unpack_from("<HBBII", table, pos)
        if magic != 0x50aa:
            break
        if kind == 0:
            apps.append((subtype, offset, size))
        require((kind, subtype) != (1, 0), "Unexpected OTA data")
    require(apps == [(0, 0x10000, 0x10000)], "Expected one factory app at 0x10000")


def check_config(header):
    defines = {}
    for line in header.splitlines():
        if line.startswith("#define CONFIG_"):
            _, key, value = line.split(maxsplit=2)
            defines[key] = value
    for key, value in [("PARTITION_TABLE_OFFSET", 0x8000), ("BOOTLOADER_OFFSET_IN_FLASH", 0x1000),
                       ("IDF_TARGET_ESP32", 1)]:
        require(int(defines.get("CONFIG_" + key, "-1"), 0) == value, "Unexpected " + key)
    for key in ("SECURE_BOOT", "SECURE_FLASH_ENC_ENABLED", "BOOTLOADER_APP_ROLLBACK_ENABLE",
                "BOOTLOADER_APP_ANTI_ROLLBACK", "SECURE_SIGNED_APPS_NO_SECURE_BOOT",
                "BOOTLOADER_EFUSE_UPDATE", "BOOTLOADER_WDT_ENABLE"):
        require("CONFIG_" + key not in defines, "Unexpected " + key)


if __name__ == "__main__":
    path = Path(sys.argv[1])
    check_image((path / "bootloader.bin").read_bytes(), (path / "partitions.bin").read_bytes())
    if (path / "idf").exists():
        check_config((path / "idf/config/sdkconfig.h").read_text())
    print("ESP32 DIO 40 MHz 4 MB, factory app at 0x10000, bootloader fits")
