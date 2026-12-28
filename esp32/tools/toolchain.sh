# SPDX-License-Identifier: Apache-2.0
# Sourced by build.sh. Keep the S3 target triplet but build target libraries for LX6.

build_configs() {
    local work=$1 dyn=$1/dynconfig conf=$1/config plugin
    if [[ -n ${XTENSA_CONFIG_DIR:-} ]]; then
        cp "$XTENSA_CONFIG_DIR"/{esp32,esp32s3}.so "$work/"
    else
        source_tree jcmvbkbc/xtensa-dynconfig 6615c332f41a "$dyn"
        source_tree espressif/xtensa-overlays ef3bd5ed567e "$work/overlays"
        source_tree jcmvbkbc/config-esp32s3 f595d8653421 "$conf/esp32s3"
        ln -s "$work/overlays/xtensa_esp32" "$conf/esp32"
        make -C "$dyn" CONF_DIR="$conf" esp32.so
        make -C "$dyn" CONF_DIR="$conf" ORIG=1 esp32s3.so
        cp "$dyn"/{esp32,esp32s3}.so "$work/"
    fi
    for plugin in "$work/esp32.so" "$work/esp32s3.so"; do
        [[ -s $plugin ]] || die "missing $plugin"
        readelf -h "$plugin" | grep 'DYN ' || die "invalid plugin: $plugin"
    done
    if cmp -s "$work/esp32.so" "$work/esp32s3.so"; then die "identical LX6 and S3 plugins"; fi
}

build_compiler() {
    local work=$1 src=$1/src classic=$1/esp32.so
    build_configs "$work"
    source_tree jcmvbkbc/binutils-gdb-xtensa 6109869be64d "$src/binutils"
    source_tree jcmvbkbc/gcc-xtensa f9a78b24ea6b "$src/gcc"
    source_tree jcmvbkbc/linux-xtensa "$LINUX" "$src/linux"
    source_tree jcmvbkbc/uclibc-ng-xtensa 28290f2b8d06 "$src/uclibc"
    mkdir -p "$work"/{binutils,gcc,headers} "$SR/usr" "$TC/lx6lib"
    local common=(--target="$T" --prefix="$TC" --with-sysroot="$SR" --disable-nls)
    local tf="-mauto-litpools -mfdpic -Os"
    export XTENSA_GNU_CONFIG=$work/esp32s3.so
    (cd "$work/binutils"
     "$src/binutils/configure" "${common[@]}" --disable-gdb --disable-gdbserver --disable-sim \
        --disable-werror --disable-gprofng --enable-plugins --disable-relro MAKEINFO=true
     make -j"$JOBS" MAKEINFO=true
     make install MAKEINFO=true)
    make -C "$src/linux" ARCH=xtensa INSTALL_HDR_PATH="$SR/usr" O="$work/headers" headers_install
    export XTENSA_GNU_CONFIG=$classic
    (cd "$work/gcc"
     "$src/gcc/configure" "${common[@]}" --disable-multilib --disable-libssp --disable-libquadmath \
        --disable-libgomp --disable-libsanitizer --disable-libmudflap --disable-bootstrap --enable-target-optspace \
        --enable-languages=c --enable-shared --enable-threads=posix --enable-tls --enable-__cxa_atexit \
        --disable-libatomic --disable-lto CFLAGS_FOR_TARGET="$tf" LDFLAGS_FOR_TARGET=-mfdpic MAKEINFO=true
     make -j"$JOBS" all-gcc MAKEINFO=true
     make install-gcc MAKEINFO=true)

    build_runtime "$work"
}

build_runtime() {
    build_libc "$1"
    build_libgcc "$1"
}

build_libc() {
    local src=$1/src
    local libc=$src/uclibc tls=$src/uclibc/libpthread/nptl/sysdeps/xtensa
    mkdir -p "$tls"
    cp "$ROOT/tools/uclibc"/{gen_tlsdesc.c,tlsdesc.h} "$tls/"
    sed "s|@KERNEL_HEADERS@|$SR/usr/include|" "$ROOT/tools/uclibc/config" > "$libc/.config"
    local u=(make -C "$libc" ARCH=xtensa CROSS_COMPILE="$T-" PREFIX="$SR")
    "${u[@]}" oldconfig < /dev/null
    "${u[@]}" -j"$JOBS"
    "${u[@]}" install
    [[ -s $SR/usr/lib/libc.a ]] || die "missing static uClibc"
}

build_libgcc() {
    local work=$1 posix=$1/posix
    # libgcc's POSIX thread model needs pthread declarations. Stage the
    # matching uClibc headers separately from the single-thread board libc.
    source_tree jcmvbkbc/uclibc-ng-xtensa 28290f2b8d06 "$posix/src"
    sed -e "s|@KERNEL_HEADERS@|$SR/usr/include|" \
        -e 's/^HAS_NO_THREADS=y/# HAS_NO_THREADS is not set/' \
        -e 's/^# UCLIBC_HAS_THREADS_NATIVE is not set/UCLIBC_HAS_THREADS_NATIVE=y/' \
        "$ROOT/tools/uclibc/config" > "$posix/src/.config"
    local h=(make -C "$posix/src" ARCH=xtensa CROSS_COMPILE="$T-" PREFIX="$posix")
    "${h[@]}" oldconfig < /dev/null
    "${h[@]}" install_headers
    [[ -s $posix/usr/include/pthread.h ]] || die "missing uClibc POSIX headers"
    # The pinned overlay defaults to windowed. Linux runs call0-only userspace.
    local flags="-mabi=call0 -mauto-litpools -mfdpic -Os -isystem $posix/usr/include"
    make -C "$work/gcc" MAKEINFO=true CFLAGS_FOR_TARGET="$flags" configure-target-libgcc
    # The sysroot has static libc only. Keep GCC's shared-enabled split
    # between libgcc and libgcc_eh, and install the static runtime and CRT.
    local rt=$work/gcc/$T/libgcc
    local parts=(libgcc.a libgcc_eh.a crtbegin.o crtbeginT.o crtend.o)
    make -C "$rt" -j"$JOBS" CFLAGS="$flags" "${parts[@]}"
    local target=$TC/lib/gcc/$T/$("$T-gcc" -dumpfullversion)
    (cd "$rt" && install -m 644 "${parts[@]}" "$target/")
    local libgcc
    libgcc=$("$T-gcc" -print-libgcc-file-name)
    [[ -s $libgcc ]] || die "missing classic libgcc"
    cp "$libgcc" "$TC/lx6lib/libgcc.a"
    "$T-ar" t "$TC/lx6lib/libgcc.a" | grep -Fx _divsf3.o || die "missing _divsf3.o in classic libgcc"

    printf 'int main(void) { return 0; }\n' | "$T-gcc" --sysroot="$SR" -B"$TC/lx6lib/" \
        -static -mabi=call0 -mfdpic -mauto-litpools -x c - -o "$work/link-check"
}
