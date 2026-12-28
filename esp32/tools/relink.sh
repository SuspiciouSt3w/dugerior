#!/usr/bin/env bash
# SPDX-License-Identifier: Apache-2.0
# Rebuild the library in a separate sysroot. No write to the compiler or its libraries.
set -euo pipefail
cd "$(dirname "$0")/.."
ROOT=$(pwd -P)
die() { echo "$*" >&2; exit 1; }
export T=xtensa-esp32s3-linux-uclibcfdpic
export TC=$ROOT/build/toolchain/arac
export PATH=$TC/bin:$PATH XTENSA_GNU_CONFIG=$ROOT/build/toolchain/esp32.so LC_ALL=C
work=$(mktemp -d "$ROOT/build/relink.XXXXXXXX")
export SR=$work/sysroot TMPDIR=$work
JOBS=${JOBS:-3}
mkdir -p "$SR/usr/include" "$work/src/uclibc"
cp -a "$TC/$T/sysroot/usr/include/"{asm,asm-generic,linux} "$SR/usr/include/"
if [[ $# == 1 ]]; then
    cp -a "$1/." "$work/src/uclibc/"
elif [[ $# == 0 ]]; then
    tar -xzf archives/uclibc-ng-xtensa-28290f2b8d06.tar.gz --strip-components=1 -C "$work/src/uclibc"
else
    die "usage: tools/relink.sh [modified-uclibc-source-directory]"
fi
source tools/toolchain.sh
echo "Building uClibc in $work (see libc.log)"
build_libc "$work" > "$work/libc.log" 2>&1
[[ $(realpath "$("$T-gcc" --sysroot="$SR" -print-file-name=libc.a)") == "$SR/usr/lib/libc.a" ]] ||
    die "linker did not select rebuilt libc"
bash tools/link.sh relink/objects "$work/bin"
echo "Relinked programs in $work/bin"
(cd "$work/bin" && sha256sum tek hafiza lua)
