#!/usr/bin/env python3
# SPDX-License-Identifier: Apache-2.0
"""Check staged files, including upstream archive members, before packaging."""
import gzip
import hashlib
import os
from pathlib import Path, PurePosixPath
import re
import sys
import tarfile

LICENSE = {
    "linux-xtensa": "GPL-2.0-only WITH Linux-syscall-note (UAPI), per-file terms",
    "uclibc-ng-xtensa": "LGPL-2.1, per-file terms",
    "binutils-gdb-xtensa": "GPL-3.0-or-later, per-file terms",
    "gcc-xtensa": "GPL-3.0-or-later, GCC-exception-3.1 where marked",
    "config-esp32s3": "MIT, GPL-2.0-or-later",
    "xtensa-dynconfig": "GPL-3.0, MIT and GNU headers",
    "xtensa-overlays": "MIT, GPL-2.0-or-later",
    "boot": "ESP-IDF Apache-2.0 except where marked, see LICENSES.md",
    "micro-ecc": "BSD-2-Clause",
    "wpa": "BSD-3-Clause and public domain notices",
    "cedarmac": "MIT, see NOTICE.md",
    "cedarphy": "MIT OR Apache-2.0 (MIT selected)",
    "lua": "MIT",
    "Monocypher": "BSD-2-Clause OR CC0-1.0",
    "gen_esp32part.py": "Apache-2.0",
}
BAD_NAME = re.compile(
    r"(^|/)(?:\._.*|\.git|\.env(?:\..*)?|__pycache__|backups?|backup-.*\.bin.*|"
    r"record\.bin.*|adres\.txt|.*\.(?:anahtar|kimlik|key|pem|p12|bak)|"
    r"esp32-wifi-lib.*|esp-phy-lib.*|lib(?:phy|pp|net80211|coexist|smartconfig|espnow|wapi|esp_wifi|esp_phy|xt_hal)\.a|"
    r"bootloader_dio_40m\.elf)(?:$|/)", re.I)
PRIVATE = re.compile(rb"-----BEGIN (?:[A-Z0-9 ]+ )?PRIVATE KEY-----\s+[A-Za-z0-9+/]{24}")
CREDENTIAL = re.compile(rb"(?im)^\s*(?:wifi_(?:pass(?:word)?|ssid)|synap_anahtar(?:_hex)?|api_key|access_token)\s*=\s*['\"]?[A-Za-z0-9+/_.-]{8,}")
NOTICE = re.compile(rb"(?i)copyright|spdx-(?:license-identifier|filecopyrighttext)|public domain")
TEXT = re.compile(r"(?i)^(?:copying|licen[cs]e|licence|notice|copyright|exceptions?)(?:[-.].*)?$")
paths = [os.fsencode(Path.cwd()), os.fsencode(Path.home()) + b"/"]
account = os.environ.get("USER", "")
if account and account != "root":
    paths.extend(os.fsencode(prefix + account + "/") for prefix in ("/Users/", "/home/"))


def check_name(name, upstream=False):
    member = PurePosixPath(name)
    if member.is_absolute() or ".." in member.parts or BAD_NAME.search(name):
        raise SystemExit("Unsafe package member: " + name)
    if not upstream and ("/vendor/" in name or any(s in name for s in ("\\", "\n", "\r"))):
        raise SystemExit("Unexpected package path")


def check_bytes(name, data, upstream=False):
    if any(p in data for p in paths) or PRIVATE.search(data):
        raise SystemExit("Private material or build path in " + name)
    if not upstream and account and account != "root" and re.search(
            rb"(?<![A-Za-z0-9_])" + re.escape(os.fsencode(account)) + rb"(?![A-Za-z0-9_])", data):
        raise SystemExit("Build user in " + name)
    if b"SAG1" in data and re.search(rb"SAG1.{128}\xff{3964}", data, re.S):
        raise SystemExit("Provisioning sector in " + name)
    if not upstream and (CREDENTIAL.search(data) or
                         re.search(rb"/(?:home|Users)/[^/\s]+/[^\s]*?/build/", data)):
        raise SystemExit("Possible credential or host path in " + name)
    compiler_fixture = upstream and ("/testsuite/" in name or
        ("/libgo/go/go/internal/" in name and "/testdata/" in name))
    if data.startswith(b"!<arch>\n") and not compiler_fixture:
        raise SystemExit("Unexpected binary archive in " + name)


def header_notices(data):
    """Keep comment blocks verbatim, including the terms following attribution."""
    if b"\0" in data[:4096] or not NOTICE.search(data[:8192]):
        return b""
    blocks = []
    # C, assembly and shell/Python headers, including adjacent line comments.
    for match in re.finditer(rb"/\*.*?\*/|(?:^[ \t]*(?://|#|--|;)[^\n]*\n)+",
                             data[:32768], re.M | re.S):
        block = match[0]
        if NOTICE.search(block):
            blocks.append(block)
    if not blocks:
        blocks = [line for line in data[:8192].splitlines() if NOTICE.search(line)]
    return b"\n".join(blocks)


def local_notices(src):
    with gzip.GzipFile(str(src / "notices/local.txt.gz"), "wb", mtime=0) as out:
        for path in sorted(src.rglob("*")):
            name = path.relative_to(src)
            if name.parts[0] in ("archives", "notices", "relink") or not path.is_file():
                continue
            text = header_notices(path.read_bytes())
            if text:
                out.write(b"\n--- " + name.as_posix().encode() + b" ---\n" + text + b"\n")


def inspect_archive(path, component, out):
    # Keep exact attribution lines plus complete stand-alone license texts.
    # Full headers, including exceptions, stay in the matching source archives.
    with tarfile.open(path, "r:gz") as archive:
        for entry in archive:
            name = entry.name
            check_name(name, True)
            if entry.issym() or entry.islnk():
                if entry.linkname.startswith("/"):
                    raise SystemExit("Absolute link in " + name)
                continue
            if entry.isdir():
                continue
            if not entry.isfile():
                raise SystemExit("Non-file in " + name)
            data = archive.extractfile(entry).read()
            check_bytes(name, data, True)
            if b"\x00" in data[:4096]:
                continue
            if TEXT.match(PurePosixPath(name).name) or "/LICENSES/" in name or (
                    component == "lua" and name.endswith("/lua.h")):
                notice = data
            else:
                notice = header_notices(data)
            if notice:
                out.write(b"\n--- " + name.encode("utf-8", "replace") + b" ---\n" + notice + b"\n")


def collect(src):
    with (src / "MANIFEST.tsv").open("w") as manifest:
        print("Component\tRevision\tLicense\tSHA256\tArchive", file=manifest)
        expected = set(LICENSE)
        for path in sorted((src / "archives").iterdir()):
            name = path.name
            if name.endswith(".py"):
                revision, comp = name.split("-", 1)
            else:
                comp, revision = name.removesuffix(".tar.gz").rsplit("-", 1)
            expected.remove(comp)
            sha = hashlib.sha256(path.read_bytes()).hexdigest()
            print(comp, revision, LICENSE[comp], sha, name, sep="\t", file=manifest)
            print("Scanning", comp, flush=True)
            dest = src / "notices" / (comp + ".txt.gz")
            with gzip.GzipFile(str(dest), "wb", compresslevel=1, mtime=0) as out:
                if name.endswith(".py"):
                    out.write(path.read_bytes())
                else:
                    inspect_archive(path, comp, out)
        if expected:
            raise SystemExit("Incomplete source archive set")


def staged(root):
    for path in sorted(root.rglob("*")):
        name = path.relative_to(root).as_posix()
        check_name(name)
        if path.is_symlink():
            raise SystemExit("Staged link: " + name)
        if path.is_dir() or (name.startswith("archives/") and name.endswith(".tar.gz")):
            continue
        data = path.read_bytes()
        if name.endswith(".gz"):
            data = gzip.decompress(data)
        check_bytes(name, data)
        if name == "kernel.bin" and b"cedar: carrier up" not in data:
            raise SystemExit("Missing open Wi-Fi driver")
        if name.endswith(".bin") and name not in (
                "kernel.bin", "loader.bin", "bootloader.bin", "root.bin", "partitions.bin"):
            raise SystemExit("Unexpected image: " + name)


if __name__ == "__main__":
    source, images = map(Path, sys.argv[1:])
    staged(source)
    staged(images)
    local_notices(source)
    collect(source)
