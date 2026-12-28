#!/usr/bin/env bash
# SPDX-License-Identifier: GPL-2.0-only
set -euo pipefail
cd "$(dirname "$0")/.."
mac=${1:-build/kernel/cedarmac}/components
bsd=${2:-build/kernel/wpa}/src/crypto
tmp=$(mktemp -d)
trap 'rm -rf -- "$tmp"' EXIT
cc -std=gnu11 -O1 -g -fsanitize=address,undefined -fno-sanitize-recover=all \
    -I kernel/open/compat -I "$mac/cedarmac" -I "$mac/cedarmac/include" \
    -I "$mac/cedarmac_hw/include" -I "$mac/cedarmac_wpa/include" -I "$bsd" \
    -DCONFIG_CEDARMAC_STA_ONLY=1 -DCONFIG_CEDARMAC_STA_NO_FT=1 \
    -DCONFIG_CEDARMAC_STA_NO_SAE=1 -DCONFIG_CRYPTO_INTERNAL=1 \
    tests/wpa_state.c "$bsd"/{sha1,sha1-internal,sha1-prf,aes-internal,aes-internal-dec,aes-unwrap}.c \
    -lcrypto -o "$tmp/check"
"$tmp/check"
