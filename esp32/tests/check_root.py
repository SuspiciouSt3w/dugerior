#!/usr/bin/env python3
# SPDX-License-Identifier: Apache-2.0
"""Check the actual little-endian cramfs tree and XIP bytes without mounting it."""
from pathlib import Path
import stat
import struct
import subprocess
import sys
import zlib


def check(ok, message):
    if not ok:
        raise SystemExit(message)


def inode(offset):
    mode, size, bits = struct.unpack_from("<III", image, offset)
    check(mode < 65536 and size < 1 << 24, "Expected root ownership")
    return mode, size, (bits >> 6) * 4, (bits & 63) * 4


def directory(entry):
    mode, length, pos, _ = entry
    check(stat.S_ISDIR(mode), "Missing directory")
    end = pos + length
    children = {}
    while pos < end:
        child = inode(pos)
        pos += 12
        name = image[pos:pos+child[3]].rstrip(b"\0").decode("ascii")
        check(name and name not in children, "Invalid directory entry")
        children[name] = child
        pos += child[3]
    check(pos == end, "Bad directory length")
    return children


def program(name, stack):
    mode, size, offset, _ = root[name]
    path = build / "programs/root" / name
    data = path.read_bytes()
    check(mode == stat.S_IFREG | 0o755 and size == len(data) > 0, name)
    for start in range(0, size, 4096):
        block, = struct.unpack_from("<I", image, offset + 4 * (start // 4096))
        check(block >> 30 == 3, f"{name} has a compressed or indirect block")
        addr = (block & 0x3fffffff) << 2
        chunk = data[start:start+4096]
        check(addr % 4096 == 0 and image[addr:addr+len(chunk)] == chunk, name)
    info = subprocess.check_output(["readelf", "-W", "-l", "-S", path], text=True)
    headers = [line.split() for line in info.splitlines() if "GNU_STACK" in line]
    check(len(headers) == 1 and int(headers[0][5], 16) == stack, f"{name} stack")
    for section in (".xt.prop", ".xt.lit", ".comment", ".xtensa.info"):
        check(section not in info.split(), f"{name} contains {section}")
    print(f"/{name} 0755, {size} bytes, stack {stack}")


build = Path(__file__).resolve().parents[1] / "build"
image = Path(sys.argv[1]).read_bytes() if sys.argv[1:] else (build / "image/root.bin").read_bytes()
magic, total = struct.unpack_from("<II", image)
check(magic == 0x28cd3d45 and total == len(image), "Bad cramfs header")
crc, = struct.unpack_from("<I", image, 32)
check(crc == zlib.crc32(image[:32]+bytes(4)+image[36:]), "Bad cramfs CRC")
root = directory(inode(64))
empty = {"notlar", "proc", "sys", "tmp"}
check(set(root) == empty | {"dev", "tek", "hafiza", "lua"}, "Unexpected root entries")
for name in empty:
    check(not directory(root[name]), f"/{name} must be empty")
devices = directory(root["dev"])
check(set(devices) == {"console"}, "Unexpected devices")
check(devices["console"][:2] == (stat.S_IFCHR | 0o600, 0x501), "Bad console")
print("/dev/console c 5 1 and empty /notlar /proc /sys /tmp verified")
for name, stack in (("tek", 8192), ("hafiza", 8192), ("lua", 12288)):
    program(name, stack)
