# SPDX-License-Identifier: Apache-2.0
# Standalone IDF bootloader subproject. Keep IDF and Linux build tools separate.
build_bootloader() (
    local work=$B/bootloader src=$B/bootloader/idf-$IDF
    local ecc=components/bootloader/subproject/components/micro-ecc/micro-ecc
    local version=15.2.0_20251204 arch archive sum
    unset XTENSA_GNU_CONFIG
    export IDF_SKIP_CHECK_SUBMODULES=1 IDF_COMPONENT_MANAGER=0 IDF_TARGET=esp32
    export IDF_PATH=$src IDF_TOOLS_PATH=$work/idf-tools XDG_CACHE_HOME=$work/cache
    export PIP_CACHE_DIR=$work/cache/pip PYTHONNOUSERSITE=1
    mkdir -p "$work"
    local pin=24c60e243580c7868f4334a1ba3123481fe1aa48
    local obj=$B/image/idf
    mkdir -p "$obj"
    if [[ ${OFFLINE:-0} != 1 ]]; then
        if [[ ! -d $src/.git ]]; then
            git init -q "$src"
            git -C "$src" remote add origin https://github.com/espressif/esp-idf.git
            git -C "$src" config remote.origin.promisor true
            git -C "$src" config remote.origin.partialclonefilter blob:none
        fi
        if [[ $(git -C "$src" rev-parse --verify -q HEAD || true) != "$IDF" ]]; then
            git -C "$src" fetch --depth=1 --filter=blob:none --no-tags origin "$IDF"
        fi
        # Exclude unrelated components and all radio submodules.
        git -C "$src" sparse-checkout set --cone tools \
            components/{bootloader,bootloader_support,efuse,esptool_py,freertos,hal,log,partition_table,soc,spi_flash,xtensa} \
            components/esp_{app_format,blockdev,bootloader_format,common,hw_support,libc,rom,security,stdio,system,tee} \
            components/esp_hal_{ana_conv,clock,dma,gpio,gpspi,i2s,mspi,pmu,regi2c,rtc_timer,security,systimer,timg,uart,usb,wdt}
        git -C "$src" checkout -q --detach "$IDF"
        git -C "$src" submodule update --init --depth 1 -- "$ecc"
        [[ $(git -C "$src/$ecc" rev-parse HEAD) == "$(git -C "$src" rev-parse "HEAD:$ecc")" ]] || die "wrong micro-ecc pin"
        [[ $(git -C "$src/$ecc" rev-parse HEAD) == "$pin" ]] || die "unexpected micro-ecc revision"
        # Export tracked source only, omitting tests, example credentials and binary libraries.
        (cd "$src"
         git ls-files -t | sed -n 's/^H //p' |
             grep -Ev '(^|/)(test[^/]*|examples|mocks|ci|\.git[^/]*)(/|$)|\.(a|pyc|bin|elf|pem|der|key|zip|p12)$' |
             grep -vxF "$ecc" |
             tar --no-recursion --sort=name --owner=0 --group=0 --numeric-owner --mtime=@0 \
                 -czf "$CACHE/boot-$IDF.tar.gz" -T -)
        (cd "$src/$ecc"
         git ls-files | tar --no-recursion --owner=0 --group=0 --numeric-owner --mtime=@0 \
             -czf "$CACHE/micro-ecc-$pin.tar.gz" -T -)
    fi
    src=$B/image/sdk
    export IDF_PATH=$src
    mkdir -p "$src/$ecc"
    tar -xzf "$CACHE/boot-$IDF.tar.gz" -C "$src"
    tar -xzf "$CACHE/micro-ecc-$pin.tar.gz" -C "$src/$ecc"
    printf '%s\n' "${IDF:0:10}" > "$src/version.txt"
    # No HAL object is needed for this bootloader. Omit the prebuilt link entirely.
    sed -i '/^add_prebuilt_library(xtensa_xt_hal/,$d' "$src/components/xtensa/CMakeLists.txt"

    case $(uname -m) in
        aarch64) arch=aarch64; sum=c8a8255009803036ba3def98a97a7134ee5a8ac5db048425e126fcf07f27ce1c ;;
        x86_64) arch=x86_64; sum=3d50f5cd5f173acfd524e07c1cd69bc99585731a415ca2e5bce879997fe602b8 ;;
    esac
    archive=xtensa-esp-elf-$version-$arch-linux-gnu.tar.xz
    if [[ ! -f $work/$version/complete || ${OFFLINE:-0} != 1 ]]; then
        download "https://github.com/espressif/crosstool-NG/releases/download/esp-$version/$archive" "$CACHE/$archive"
        echo "$sum  $CACHE/$archive" | sha256sum -c - || die "boot compiler checksum"
    fi
    if [[ ! -f $work/$version/complete ]]; then
        mkdir -p "$work/$version"
        tar -xJf "$CACHE/$archive" --strip-components=1 -C "$work/$version"
        touch "$work/$version/complete"
    fi
    if [[ ! -f $work/env/complete ]]; then
        [[ ${OFFLINE:-0} != 1 ]] || die "prepare the bootloader Python environment first"
        python3 -m venv "$work/env"
        "$work/env/bin/python" -m pip install 'cmake>=3.22,<4' ninja 'esp-idf-kconfig>=3.11.1,<4' \
            'esptool>=5.3,<6' 'esp-idf-size>=2,<3' 'pyparsing>=3.1,<3.4' pyelftools packaging
        touch "$work/env/complete"
    fi
    export PATH="$work/env/bin:$work/$version/bin:$PATH"
    export IDF_PYTHON_ENV_PATH=$work/env
    export SOURCE_DATE_EPOCH=1798368629
    cp tools/bootloader.config "$obj/sdkconfig"
    cmake -G Ninja -S "$src/components/bootloader/subproject" -B "$obj" \
        -DIDF_PATH="$src" -DIDF_TARGET=esp32 -DPYTHON="$work/env/bin/python" \
        -DSDKCONFIG="$obj/sdkconfig" -DPYTHON_DEPS_CHECKED=1 -DIDF_COMPONENT_MANAGER=0
    cmake --build "$obj" -j "$JOBS"
    xtensa-esp-elf-nm "$obj/bootloader.elf" > "$obj/symbols"
    if grep -Ei ' [tT] .*efuse.*(burn|write|program)' "$obj/symbols"; then
        die "unexpected linked eFuse write routine"
    fi
    for symbol in bootloader_utility_load_partition_table bootloader_utility_get_selected_boot_partition; do
        grep -Eq " [Tt] $symbol$" "$obj/symbols" || die "missing $symbol"
    done
    cp "$obj/bootloader.bin" "$B/image/"
    echo "kmackay/micro-ecc $pin" > "$obj/pins"
    echo "$archive $sum" >> "$obj/pins"
    python -m pip freeze > "$obj/python-versions.txt"
    local licenses=$work/$version/share/licenses
    mkdir -p "$obj/notices"
    cp "$src/LICENSE" "$obj/notices/ESP-IDF"
    cp "$src/$ecc/LICENSE.txt" "$obj/notices/micro-ecc"
    cp "$licenses/gcc/"{COPYING.RUNTIME,COPYING3} "$licenses/picolibc/"COPYING.* "$obj/notices/"
)
