#!/usr/bin/env bash
# SPDX-License-Identifier: Apache-2.0
# Called by both build.sh and the stand-alone relinking kit.
set -euo pipefail
objects=$1
root=$2
mkdir -p "$root"
cc=("$T-gcc" --sysroot="$SR" -B"$TC/lx6lib/" -Os -std=gnu99 -mabi=call0 -mfdpic -mauto-litpools -static)
"${cc[@]}" -ffunction-sections -Wl,--gc-sections -Wl,-z,stack-size=8192 \
    "$objects"/{synap,monocypher}.o -o "$root/tek"
# The memory engine holds the Lua core too: cards are data it can run and check.
"${cc[@]}" -Wl,--gc-sections -Wl,-z,stack-size=12288 "$objects/hafiza.o" \
    "$objects"/l{api,code,ctype,debug,do,dump,func,gc,lex,mem,object,opcodes,parser,state,string,table,tm,undump,vm,zio}.o \
    -lm -o "$root/hafiza"
"${cc[@]}" -ffunction-sections -fdata-sections -Wl,--gc-sections -Wl,-z,stack-size=12288 \
    "$objects/kart-lua.o" \
    "$objects"/l{api,code,ctype,debug,do,func,gc,lex,mem,object,opcodes,parser,state,string,table,tm,undump,vm,zio,auxlib,baselib,tablib,strlib,mathlib,iolib,dump}.o \
    -lm -o "$root/lua"
"$T-size" "$root"/{tek,hafiza,lua}
"$T-strip" "$root"/{tek,hafiza,lua}
for binary in "$root"/{tek,hafiza,lua}; do
    "$T-objcopy" -R .xt.prop -R .xt.lit -R .comment -R .xtensa.info "$binary"
done
chmod 755 "$root"/{tek,hafiza,lua}
