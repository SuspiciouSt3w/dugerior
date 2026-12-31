#!/usr/bin/env bash
# SPDX-License-Identifier: Apache-2.0
# Run after the matching kernel, programs and source-bootloader image builds.
set -euo pipefail
cd "$(dirname "$0")/.."
export LC_ALL=C
umask 022
fail() { echo "Release stopped: $*" >&2; exit 1; }
[[ ${WIFI-open} == open && ${BOOTLOADER-source} == source && -z ${EK:-} ]] || fail "open source build only"
exec 9>build/build.lock
flock -n 9 || fail "build in progress"
[[ $(cat build/kernel/wifi-mode) == open ]] || fail "wrong kernel"
grep -qx BOOTLOADER=source out/open/SOURCES.txt || fail "wrong bootloader"
(cd out/open && sha256sum -c SHA256SUMS)
sed -n '/^Local inputs/,$p' out/open/SOURCES.txt | tail -n +2 | sha256sum --quiet -c -
for name in bootloader partitions loader kernel root; do
    cmp "build/image/$name.bin" "out/open/$name.bin"
done
cmp build/kernel/kernel.bin out/open/kernel.bin
python3 tools/check_bootloader.py build/image
python3 tests/check_root.py
stage=$(mktemp -d out/.release.XXXXXXXX)
trap 'rm -rf -- "$stage"' EXIT
src=$stage/dugerior-esp32-source
img=$stage/dugerior-esp32-images
mkdir -p "$img"/{tools,bridge} "$src"/{configs,relink/objects,notices,archives}
cp out/open/{bootloader,loader,partitions,kernel,root}.bin out/open/{SHA256SUMS,SOURCES.txt} "$img/"
cp install.py INSTALL-WITH-AI.md LICENSE "$img/"
cp tools/{flash,make_record}.py "$img/tools/"
cp bridge/{dugerior_board,dugerior_hook,synap_kopru}.py bridge/cloud-setup.sh "$img/bridge/"
cp -R out/open/notices "$img/"
diff -r licenses "$img/notices/licenses" || fail "rebuild image with current notices"
cmp LICENSES.md "$img/notices/LICENSES.md" || fail "stale licensing guide"
cp -R "$img/notices/licenses" "$src/"
cp --parents build.sh flash.sh install.py INSTALL-WITH-AI.md OFFLINE.md README.md LICENSE LICENSES.md \
    kernel/linux.{patch,config} kernel/wpa.patch kernel/tools/open.sh \
    programs/*.[ch] programs/lua.patch loader/{stub.ld,start.S,stub.c,partitions.csv} \
    tools/{bootloader.config,bootloader.sh,check_bootloader.py,toolchain.sh,mkcramfs.c,flash.py,make_record.py} \
    tools/{no-network.py,link.sh,relink.sh,release.sh,release_scan.py,archives.sh,archives.sha256} \
    tools/uclibc/{config,tlsdesc.h,gen_tlsdesc.c} bridge/{dugerior_board,dugerior_hook,synap_kopru}.py bridge/cloud-setup.sh tests/{*.py,wpa.sh,wpa_state.c} \
    "$src/"
find kernel/open -type f ! -name '._*' -exec cp --parents -t "$src" {} +
cp out/open/SOURCES.txt "$src/"
cp out/open/SHA256SUMS "$src/IMAGES.sha256"
cp build/kernel/obj/.config "$src/configs/linux.config"
cp build/image/idf/sdkconfig "$src/configs/sdkconfig"
sed 's|^KERNEL_HEADERS=.*|KERNEL_HEADERS="@KERNEL_HEADERS@"|' build/toolchain/src/uclibc/.config > "$src/configs/uclibc.config"
cp build/programs/objects/*.o "$src/relink/objects/"
(cd build/programs/root && sha256sum tek hafiza lua) > "$src/relink/PROGRAMS.sha256"
(cd "$src" && sed -n '/^Local inputs/,$p' SOURCES.txt | tail -n +2 | sha256sum --quiet -c -)
if [[ ${OFFLINE:-0} == 1 ]]; then
    inputs=archives
elif [[ -d build/clean-inputs ]]; then
    inputs=build/clean-inputs
else
    inputs=build/clean-inputs
    bash tools/archives.sh "$inputs"
fi
while read -r hash file; do cp "$inputs/$file" "$src/archives/"; done < tools/archives.sha256
(cd "$src/archives" && sha256sum --quiet -c ../tools/archives.sha256)
cp build/kernel/cedarphy/LICENSE-APACHE "$img/notices/cedarphy-APACHE"
cp build/programs/monocypher/LICENCE.md "$img/notices/Monocypher-LICENCE.md"
cp -R "$img/notices/." "$src/notices/"
python3 tools/release_scan.py "$src" "$img"
cp "$src"/notices/*.txt.gz "$img/notices/"
cp "$src/MANIFEST.tsv" "$img/"
sums() {
    (cd "$1"; find . -type f ! -path "./$2" -print0 | sort -z | xargs -0 sha256sum > "$2"
     sha256sum --quiet -c "$2")
}
sums "$src" SHA256SUMS
sums "$img" PACKAGE.SHA256SUMS
for package in dugerior-esp32-{images,source}; do
    tar -C "$stage" --sort=name --mtime=@0 --owner=0 --group=0 --numeric-owner \
        -cf - "$package" | gzip -n -1 > "$stage/$package.tar.gz"
done
sums "$stage" SHA256SUMS
if [[ -e out/release ]]; then
    prior=$(mktemp -d out/.previous.XXXXXXXX)
    mv out/release "$prior/"
    echo "Previous output saved in $prior"
fi
mv "$stage" out/release
trap - EXIT
(cd out/release && sha256sum *.tar.gz)
