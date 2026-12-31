#!/usr/bin/env bash
# SPDX-License-Identifier: Apache-2.0
# open.sh CEDARMAC CEDARPHY WPA_SUPPLICANT LINUX: installs the open Wi-Fi driver into a patched kernel tree.
set -euo pipefail
H=$(cd -- "$(dirname -- "$0")/../open" && pwd -P); E=$4/drivers/net/wireless/espressif; D=$E/synapwifi
patch --batch --fuzz=0 -s -d "$4" -p1 < "$H/patches/05-wifi-bss.patch"
rm -rf -- "$D"; mkdir -p "$D/wpa_supplicant/src"
cp -r "$H"/{*.c,*.h,cedar.ld,compat} "$D/"; cp "$H/Makefile.cedar" "$D/Makefile"
mkdir "$D/cedarmac"; cp -r "$1"/{components,LICENSE,NOTICE.md,ESP-IDF-LICENSE.txt} "$D/cedarmac/"
mkdir "$D/cedarphy"; cp -r "$2"/{src,target,LICENSE-MIT} "$D/cedarphy/"
cp -r "$3/src/crypto" "$D/wpa_supplicant/src/"
cp "$3"/{COPYING,README} "$D/wpa_supplicant/"
rm "$D/cedarphy/src/cedar_place.h"    # replaced by compat/cedar_place.h
for p in 01-legacy-rx 02-kernel-div 03-rx-slots; do patch --batch --fuzz=0 -s -d "$D/cedarmac" -p1 < "$H/patches/$p.patch"; done
patch --batch --fuzz=0 -s -d "$D/cedarphy" -p1 < "$H/patches/06-power-track.patch"
patch --batch --fuzz=0 -s -d "$D/wpa_supplicant" -p1 < "$H/patches/04-pbkdf2.patch"
grep -q synapwifi "$E/Makefile" || echo 'obj-$(CONFIG_SYNAP_WIFI) += synapwifi/' >> "$E/Makefile"
