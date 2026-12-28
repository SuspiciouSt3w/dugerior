#!/usr/bin/env bash
# SPDX-License-Identifier: Apache-2.0
# Copy only inputs explicitly pinned by the open build.
set -euo pipefail
dest=$1
mkdir -p "$dest"
cache=build/downloads
while read -r repo pin; do
    file=${repo##*/}-$pin.tar.gz
    case "$repo" in
        espressif/esp-idf)
            cp "$cache/boot-$pin.tar.gz" "$dest/"
            tar -C build/kernel/wpa --sort=name --mtime=@0 --owner=0 --group=0 --numeric-owner \
                -czf "$dest/wpa-$pin.tar.gz" COPYING README src ;;
        espressif/arduino-esp32) cp "$cache/$pin-gen_esp32part.py" "$dest/" ;;
        jcmvbkbc/gcc-xtensa)
            # The cross compiler builds C only. Drop the Go TLS example fixtures.
            gzip -dc "$cache/$file" | tar --delete -f - --wildcards \
                '*/libgo/go/crypto/tls/example_test.go' '*/libgo/go/crypto/tls/testdata/example-*.pem' |
                gzip -n -1 > "$dest/$file" ;;
        jcmvbkbc/linux-xtensa)
            # Omit the unrelated SGX self-test signing fixture.
            gzip -dc "$cache/$file" | tar --delete -f - --wildcards '*/tools/testing/selftests/sgx/sign_key.pem' |
                gzip -n -1 > "$dest/$file" ;;
        kmackay/micro-ecc|LoupVaillant/Monocypher|espressif/xtensa-overlays|jcmvbkbc/*|lua/lua|nuclearcat/*)
            cp "$cache/$file" "$dest/" ;;
        *) exit 1 ;;
    esac
done < <(awk '/^Local inputs/ {exit} $1 ~ /\// && $2 ~ /^[a-f0-9]+$/ {print $1, $2}' out/open/SOURCES.txt)
