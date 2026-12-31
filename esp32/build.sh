#!/usr/bin/env bash
# SPDX-License-Identifier: Apache-2.0
set -eEuo pipefail
export LC_ALL=C
exec 3>&2
die() { echo "build: $*" >&3; exit 1; }
cd -- "$(dirname -- "$0")"
ROOT=$(pwd -P)
case "$(uname -sm)" in
    "Linux x86_64"|"Linux aarch64") ;;
    *) die "use x86-64 or aarch64 Linux" ;;
esac
[[ $ROOT =~ ^[a-zA-Z0-9_./+-]+$ ]] || die "use a simple build path without spaces"
stage=${1:-all}
[[ $# -le 1 ]] || die "usage: ./build.sh [toolchain|kernel|programs|image|all]"
case "$stage" in toolchain|kernel|programs|image|all) ;; *) die "unknown stage: $stage" ;; esac
case ${LIGHT:-0} in
    0) light_flag= ;;
    2) light_flag=-DISIK=2 ;;
    *) die "LIGHT must be 0 or 2" ;;
esac
WIFI=${WIFI-open}
case "$WIFI" in
    open) ;;
    vendor) [[ -z $light_flag ]] || die "LIGHT=2 requires open Wi-Fi"
            echo "WARNING: vendor Wi-Fi is for local use only, do not redistribute" >&3 ;;
    *) die "WIFI must be open or vendor" ;;
esac

BOOTLOADER=${BOOTLOADER-source}
case "$BOOTLOADER" in
    source) ;;
    prebuilt) echo "WARNING: prebuilt bootloader terms not verified, local use only" >&3 ;;
    *) die "BOOTLOADER must be source or prebuilt" ;;
esac

B=$ROOT/build
CACHE=$B/downloads
if [[ ${OFFLINE:-0} == 1 ]]; then
    [[ $WIFI == open && $BOOTLOADER == source ]] || die "offline requires open Wi-Fi and source bootloader"
    CACHE=$ROOT/archives
    [[ -d $CACHE ]] || die "unpack the source release first"
fi
OUT=$ROOT/out/$WIFI
export T=xtensa-esp32s3-linux-uclibcfdpic TC=$B/toolchain/arac
export SR=$TC/$T/sysroot PATH=$TC/bin:$PATH
export XTENSA_GNU_CONFIG=$B/toolchain/esp32.so
export TMPDIR=$B/tmp
JOBS=${JOBS:-3}
[[ $JOBS =~ ^[1-9][0-9]*$ ]] || die "invalid JOBS"
mkdir -p "$CACHE" "$TMPDIR" "$OUT"
exec 9>"$B/build.lock"
flock -n 9 || die "another build is running"
LINUX=3b01ad2a1f71b72b27fefa08e4bf6acbe1de874f
IDF=051e4c4eb20346e043cdd47bc388fde75ff8af63
ARDUINO=5e19e086c43d0fa5e5a596497ff8f11a0a43f6c2
log=$B/$stage.log
trap 'echo "build: failed at line $LINENO. See $log" >&3' ERR

download() {
    local url=$1 dest=$2
    [[ -s $dest ]] && return 0
    [[ ${OFFLINE:-0} != 1 ]] || die "missing offline input: ${dest##*/}"
    curl --fail --silent --show-error --location --retry 3 --proto '=https' \
        "$url" -o "$dest.part"
    mv -f "$dest.part" "$dest"
}

# Git fetch cannot resolve abbreviated commit IDs. GitHub archives accept them.
source_tree() {
    local repo=$1 pin=$2 dest=$3 file=$CACHE/${1##*/}-$2.tar.gz
    download "https://codeload.github.com/$repo/tar.gz/$pin" "$file"
    mkdir -p "$dest"
    tar -xzf "$file" --strip-components=1 -C "$dest" || {
        if [[ ${OFFLINE:-0} != 1 ]]; then rm -f "$file"; fi
        die "bad archive for $repo at $pin, rerun to download again"
    }
}

# Only generated directories beneath build/ may be discarded.
fresh() {
    case "$1" in toolchain|kernel|programs|image) ;; *) die "invalid work directory" ;; esac
    rm -rf -- "$B/$1"
    mkdir -p "$B/$1"
}

limit() {
    [[ -s $1 && $(stat -c %s "$1") -le $2 ]] || die "missing or oversized ${1##*/} (limit $2)"
}

require_compiler() {
    [[ -f $B/toolchain/complete && -s $XTENSA_GNU_CONFIG && -x $TC/bin/$T-gcc &&
       -s $TC/lx6lib/libgcc.a && -s $SR/usr/lib/libc.a ]] || die "run ./build.sh toolchain first"
}

toolchain() {
    fresh toolchain
    source "$ROOT/tools/toolchain.sh"
    build_compiler "$B/toolchain"
    touch "$B/toolchain/complete"
}

check_divsf3() {
    local rom
    rom=$(awk '$1 == "__divdf3" { print substr($3, 3, 8) }' "$ROOT/kernel/open/cedar.ld")
    "$T-objdump" -d --disassemble=__divsf3 "$1" | awk -v rom="$rom" '
        $2 == "<__divsf3>:" { entry = $1 }
        /^[[:xdigit:]]+:/ {
            # Xtensa long calls load the destination into a register just before callx.
            if ($3 ~ /^(callx?(0|4|8|12)|jx?)$/) {
                target = $4
                if ($3 ~ /x/) {
                    if ($4 != reg || !addr) bad = 1
                    target = addr
                }
                if (target == entry) bad = 1
                if ($3 ~ /^call/ && target == rom) found = 1
            }
            reg = addr = ""
            if ($3 == "l32r" && match($0, /\([[:xdigit:]]+/)) {
                reg = substr($4, 1, length($4)-1)
                addr = substr($0, RSTART+1, RLENGTH-1)
            }
        }
        END { exit !(entry && rom && found && !bad) }
    '
}

kernel() {
    require_compiler
    fresh kernel
    local d=$B/kernel
    source_tree jcmvbkbc/linux-xtensa "$LINUX" "$d/linux"
    patch --batch --fuzz=0 -d "$d/linux" -p1 < "$ROOT/kernel/linux.patch"
    if [[ $WIFI == open ]]; then
        source_tree nuclearcat/cedarmac 645edaf0b16988873f2fc14e0ab15526246d85c8 "$d/cedarmac"
        source_tree nuclearcat/cedarphy 1aae00301d42d3083a2bd2c4bb33591b5540c4b5 "$d/cedarphy"
        # Fetch only the supplicant sources and notices used by Makefile.cedar.
        local wpa=https://raw.githubusercontent.com/espressif/esp-idf/$IDF/components/wpa_supplicant file
        if [[ ${OFFLINE:-0} == 1 ]]; then
            mkdir -p "$d/wpa"
            tar -xzf "$CACHE/wpa-$IDF.tar.gz" -C "$d/wpa"
        else
            mkdir -p "$d/wpa/src/crypto" "$CACHE/wpa-$IDF/src/crypto"
            for file in COPYING README \
                src/crypto/{sha1,sha1-internal,sha1-prf,sha1-pbkdf2,aes-internal,aes-internal-dec,aes-unwrap}.c \
                src/crypto/{aes,aes_i,aes_wrap,crypto,md5,sha1,sha1_i}.h; do
                download "$wpa/$file" "$CACHE/wpa-$IDF/$file"
                cp "$CACHE/wpa-$IDF/$file" "$d/wpa/$file"
            done
        fi
        bash "$ROOT/kernel/tools/open.sh" "$d/cedarmac" "$d/cedarphy" "$d/wpa" "$d/linux"
    else
        source_tree espressif/esp-idf "$IDF" "$d/idf"
        source_tree espressif/esp32-wifi-lib ec08f0cee472c46e9e9c2c5f8180f74653e8c2dd "$d/wifi"
        source_tree espressif/esp-phy-lib 20f1db053a0e6cb9f1c09d255c43bf42483041d0 "$d/phy"
        patch --batch --fuzz=0 -d "$d/idf" -p1 < "$ROOT/kernel/wpa.patch"
        bash "$ROOT/kernel/tools/kapali.sh" "$d/idf" "$d/wifi" "$d/phy" "$d/linux"
    fi
    export KBUILD_BUILD_USER=root KBUILD_BUILD_HOST=vm KBUILD_BUILD_VERSION=2
    export KBUILD_BUILD_TIMESTAMP='Sun Dec 27 10:50:29 UTC 2026'
    mkdir -p "$d/obj"
    cp "$ROOT/kernel/linux.config" "$d/obj/.config"
    local cmd=(make -C "$d/linux" O="$d/obj" ARCH=xtensa CROSS_COMPILE="$T-" SYNAP_LIGHT="$light_flag")
    "${cmd[@]}" olddefconfig
    grep -Fx 'CONFIG_SYNAP_WIFI=y' "$d/obj/.config" || die "Wi-Fi driver disabled"
    "${cmd[@]}" -j"$JOBS" xipImage
    "$T-nm" -u "$d/obj/vmlinux" > "$d/undefined"
    [[ ! -s $d/undefined ]] || die "unresolved kernel symbols in $d/undefined"
    if [[ $WIFI == open ]]; then
        # Check the linked boot path, not just the existence of a clear routine.
        local elf=$d/obj/vmlinux end
        check_divsf3 "$elf" || die "__divsf3 must call ROM __divdf3 without recursion"
        end=$("$T-nm" "$elf" | awk '$3 == "_wifi_bss_end" {print $1}')
        "$T-objdump" -d --disassemble=_startup "$elf" | awk -v last="$end" '
            /l32r.*a2,.*3ffb0000/ { start = NR }
            start && /l32r.*a3,/ && last && index($0, last) { bound = NR }
            bound && /s32i(\.n)?[[:space:]]+a0, a2, 0/ { store = NR }
            store && /bltu[[:space:]]+a2, a3,/ { loop = NR }
            loop && /<init_arch>/ { ok = 1 }
            END { exit !ok }
        ' || die "missing early .wifi_bss clear in open kernel"
    fi
    limit "$d/obj/arch/xtensa/boot/xipImage" 1826816
    cp "$d/obj/arch/xtensa/boot/xipImage" "$d/kernel.bin"
    echo "$WIFI" > "$d/wifi-mode"
}

programs() {
    require_compiler
    fresh programs
    local d=$B/programs p=$ROOT/programs
    local S=$d/lua M=$d/monocypher/src r=$d/root
    source_tree lua/lua 1ab3208a1fce "$S"
    source_tree LoupVaillant/Monocypher 0d85f98c9d9b0227e42cf795cb527dff372b40a4 "$d/monocypher"
    patch --batch --fuzz=0 -d "$S" -p1 < "$p/lua.patch"
    mkdir -p "$r"/{dev,notlar,proc,sys,tmp}
    mkdir -p "$d/objects"
    (cd "$d/objects"
    local cc=("$T-gcc" -c -ffile-prefix-map="$ROOT"=. --sysroot="$SR" -B"$TC/lx6lib/" -Os -std=gnu99 -mabi=call0 -mfdpic -mauto-litpools -static)
    "${cc[@]}" -ffunction-sections -Wall -DYAZILIR -DAG -DDHCP -DSIFRELI $light_flag \
        '-DAG_ADI="wlan0"' -I"$p" -I"$M" "$p/synap.c" "$M/monocypher.c"
    "${cc[@]}" -DYOL=160 -DAKB=1024 -DBLOK=4080 -DKOVA=2048 -DSAYAC=512 -DDAR=1 -DIMZA=24 -DKART -DLUA_KART \
        -ffunction-sections -fdata-sections -I"$S" "$p/hafiza.c"
    "${cc[@]}" -ffunction-sections -fdata-sections -DLUAI_MAXCCALLS=60 \
        -I"$S" "$p/kart-lua.c" \
        "$S"/l{api,code,ctype,debug,do,func,gc,lex,mem,object,opcodes,parser,state,string,table,tm,undump,vm,zio,auxlib,baselib,tablib,strlib,mathlib,iolib,dump}.c)
    bash "$ROOT/tools/link.sh" "$d/objects" "$r"
    touch "$d/complete"
}

open_notices() {
    local n=$OUT/notices k=$B/kernel
    mkdir -p "$n"
    cp LICENSE LICENSES.md licenses/{lua.txt,monocypher.md} "$n/"
    mkdir -p "$n/licenses/cedarmac" "$n/licenses/wpa"
    cp licenses/{GPL-2.0,LGPL-2.1,Linux-syscall-note,cedarphy-MIT,lua.txt,monocypher.md} "$n/licenses/"
    cp licenses/cedarmac/{LICENSE,NOTICE.md,ESP-IDF-LICENSE.txt} "$n/licenses/cedarmac/"
    cp licenses/wpa/{COPYING,README} "$n/licenses/wpa/"
    if [[ $BOOTLOADER == source ]]; then
        cp "$B/image/idf/notices/"* "$n/"
        cp "$B/image/idf/python-versions.txt" "$n/"
    fi
    cp "$k/linux/LICENSES/preferred/GPL-2.0" "$B/toolchain/src/uclibc/COPYING.LIB" \
       "$B/toolchain/src/gcc/COPYING.RUNTIME" "$n/"
    cp "$k/cedarmac/LICENSE" "$n/CedarMAC-MIT"
    cp "$k/cedarmac/"{NOTICE.md,ESP-IDF-LICENSE.txt} "$k/cedarphy/LICENSE-MIT" "$n/"
    cp "$k/wpa/"{COPYING,README} "$n/"
    {
        echo "Open sources and pins. See notices/LICENSES.md for license details."
        echo "jcmvbkbc/linux-xtensa $LINUX"
        echo "espressif/esp-idf $IDF"
        echo "espressif/arduino-esp32 $ARDUINO"
        echo "BOOTLOADER=$BOOTLOADER"
        if [[ $BOOTLOADER == source ]]; then cat "$B/image/idf/pins"; fi
        awk '$1 == "source_tree" && $3 ~ /^[a-f0-9]+$/ && $2 !~ /esp(32-wifi|-phy)-lib/ {print $2, $3}' \
            build.sh tools/toolchain.sh | sort -u
        echo "Local inputs (SHA256)"
        sha256sum build.sh tools/link.sh tools/toolchain.sh tools/bootloader.{sh,config} tools/check_bootloader.py tools/uclibc/* kernel/linux.{config,patch} \
            kernel/tools/open.sh programs/*.[ch] programs/lua.patch loader/* tools/mkcramfs.c
        find kernel/open -type f ! -name '._*' -print0 | sort -z | xargs -0 sha256sum
    } > "$OUT/SOURCES.txt"
}

image() {
    require_compiler
    local d=$B/image r=$B/programs/root
    [[ -f $B/kernel/wifi-mode && $(< "$B/kernel/wifi-mode") == "$WIFI" ]] ||
        die "run WIFI=$WIFI ./build.sh kernel first"
    limit "$B/kernel/kernel.bin" 1826816
    [[ -f $B/programs/complete ]] || die "run ./build.sh programs first"
    fresh image
    local base=https://raw.githubusercontent.com/espressif/arduino-esp32/$ARDUINO/tools
    local boot=$CACHE/$ARDUINO-bootloader_dio_40m.elf gen=$CACHE/$ARDUINO-gen_esp32part.py
    download "$base/gen_esp32part.py" "$gen"
    (cd "$ROOT/loader"
     "$T-gcc" -Os -mabi=call0 -mno-fdpic -mlongcalls -ffreestanding -nostdlib -static -fno-pic \
        -Wl,-T,stub.ld -Wl,--no-relax -Wl,-z,noexecstack start.S ${EK:-} stub.c -o "$d/stub.elf")
    local convert=(python3 -m esptool --chip esp32 elf2image --flash-mode dio --flash-freq 40m --flash-size 4MB)
    if [[ $BOOTLOADER == source ]]; then
        source "$ROOT/tools/bootloader.sh"
        build_bootloader
    else
        download "$base/sdk/esp32/bin/bootloader_dio_40m.elf" "$boot"
        "${convert[@]}" -o "$d/bootloader.bin" "$boot"
    fi
    "${convert[@]}" -o "$d/loader.bin" "$d/stub.elf"
    python3 "$gen" --flash-size 4MB -q "$ROOT/loader/partitions.csv" "$d/partitions.bin"
    python3 "$ROOT/tools/check_bootloader.py" "$d"
    cp "$B/kernel/kernel.bin" "$d/kernel.bin"
    # npitre/cramfs-tools a95eecbf8994, with the supplied uncompressed-file changes.
    cc -O2 "$ROOT/tools/mkcramfs.c" -lz -o "$d/mkcramfs"
    printf '/dev/console c 600 0 0 5 1 0 0 0\n' > "$d/devices"
    "$d/mkcramfs" -q -X -X -D "$d/devices" "$r" "$d/root.bin"
    limit "$d/bootloader.bin" 28672
    limit "$d/partitions.bin" 4096
    limit "$d/loader.bin" 65536
    limit "$d/root.bin" 983040
    (cd "$ROOT/tools" && python3 -B - "$d" <<'PYROOT'
from pathlib import Path
import sys
from flash import check_root
images = Path(sys.argv[1])
check_root((images / "kernel.bin").read_bytes(), (images / "root.bin").stat().st_size)
PYROOT
    )
    if [[ $WIFI == open ]]; then open_notices; fi
    (cd "$d"
     sha256sum bootloader.bin partitions.bin loader.bin kernel.bin root.bin > SHA256SUMS
     cp ./*.bin "$OUT/"
     cp SHA256SUMS "$OUT/")
}

run_stage() {
    log=$B/$1.log
    printf 'Building %s (log in build/%s.log)\n' "$1" "$1"
    "$1" > "$log" 2>&1
}
# Invalidate old release checksums before replacing any of their inputs.
rm -f "$OUT/SHA256SUMS"
if [[ $stage == all ]]; then
    for step in toolchain kernel programs image; do run_stage "$step"; done
else
    run_stage "$stage"
fi
echo "Finished $stage."
if [[ $WIFI == vendor ]]; then echo "Do not redistribute a vendor Wi-Fi image. It combines a GPL kernel with closed code."; fi
