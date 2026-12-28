# SPDX-License-Identifier: Apache-2.0
"""File-backed esptool 5 test double. No serial or network dependencies."""
import os
from pathlib import Path

__version__ = "5.1.0"
flash = Path("flash.data")
fault = os.environ.get("FAULT")


class Device:
    CHIP_NAME = "ESP32-S3" if fault == "chip" else "ESP32"
    secure_download_mode = fault == "download"
    IS_STUB = False
    changed = False

    def __init__(self):
        self._port = self

    def get_secure_boot_enabled(self):
        return fault == "secure"

    def get_flash_encryption_enabled(self):
        return fault == "encrypted"

    def flash_id(self):
        return 0x1740ef if fault == "size" else 0x1640ef

    def read_flash(self, offset, size):
        assert self.IS_STUB
        with flash.open("rb") as f:
            f.seek(offset)
            data = f.read(size)
        if fault == "short" or (self.changed and fault == "readback"):
            return data[:-1]
        return data

    def erase_region(self, offset, size):
        assert (offset, size) == (0x380000, 0x80000)
        with flash.open("r+b") as f:
            f.seek(offset)
            f.write(b"\xff" * size)

    def hard_reset(self):
        Path("reset").touch()

    def close(self):
        Path("closed").touch()


def detect_chip(*, port, baud):
    assert port == "FAKE" and baud == 115200
    return Device()


def attach_flash(esp):
    assert not esp.IS_STUB


def run_stub(esp):
    esp.IS_STUB = True
    return esp


def write_flash(esp, addr_data, *, flash_freq, flash_mode, flash_size):
    assert esp.IS_STUB and flash_freq == flash_mode == flash_size == "keep"
    assert list(Path("backups").glob("*.bin.sha256"))
    with flash.open("r+b") as f:
        for offset, data in addr_data:
            assert offset % 4096 == 0 and offset + len(data) <= 4194304
            f.seek(offset)
            f.write(data.ljust((len(data) + 4095) & ~4095, b"\xff"))
    esp.changed = True
