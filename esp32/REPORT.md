# Open Wi-Fi revision, 28 December 2026

## Hardware test

On 28 December 2026, we updated an existing classic ESP32 installation with the open Wi-Fi kernel and root filesystem built from [commit `8dbf53c`](https://github.com/SuspiciouSt3w/dugerior/commit/8dbf53c). Both partitions were verified after flashing. Linux booted, the Dugerior service began listening, and the board obtained an IP address and responded to a Mac over Wi-Fi.

| Partition | Bytes | SHA-256 |
| --- | ---: | --- |
| Kernel | 1,449,096 | `22d434a22a6b165cab9d9943b162f89bade4a3120988034b5b1190296c1faae4` |
| Root filesystem | 454,656 | `eb6c36cbd83af43af2954882edb75b56982531adeef5748546a47088e1249cef` |

The update left the bootloader, network configuration and notes partitions untouched. This test did not cover a fresh installation, the source-built bootloader, long-term stability or the Obsidian plugin connected to a physical board.

## Evidence

The first open kernel (1,444,712 bytes, SHA256
`b2bba76338555fe49081e382cabea4dcb43a20d376b9ad8db3a39a97bde3e029`)
booted on hardware. It did not join within about 155 seconds. No measurement
identified where that boot stopped making progress.

The previous machine code contains a self-call at
`4016345b: call8 40163454 <__divsf3>`. A synthetic network record reproduced
a silent freeze in the emulator. Recursion is a plausible explanation for
the first board symptom, but that boot has no execution trace. The fix
widens the operands, calls ROM `__divdf3` and truncates the result.
The build checks the linked instructions for recursion and the ROM call.

The extra early kernel clear of `.wifi_bss` is harmless. The loader's
`sinamalar` calls `bellek(0x3FFB0000, 0x3FFE0000)`, which finishes by
zeroing every word, including the entire Wi-Fi BSS. Later probes at
0x3ffb4000 and above are outside it. Uninitialized memory in that range
does not explain the failure.

The fixed kernel (1,449,032 bytes, SHA256
`7974b3a8a914af024bc28c207dc51fca48e9b5288fe437081dc2fc83b10e7d9d`)
joined a WPA2 phone hotspot on two of two reported boots. Association,
key exchange and address acquisition succeeded on the first attempt in one
boot. The other needed a second attempt. No drop or panic line appeared
in five minutes of observation. Longer stability is unknown.
These two boots refer to the earlier build, separate from the hardware test above.

## Reading `cedar: pwr stage=phy init=1 rc=1`

In the pinned open cedarphy, `target/esp32/cedar_link_esp32.c` forwards
the return of `cedar_register_chipv7_phy` directly. Its contract and
implementation in [src/cedar_init.c](https://github.com/nuclearcat/cedarphy/blob/1aae00301d42d3083a2bd2c4bb33591b5540c4b5/src/cedar_init.c#L343-L461) make 1 a request
to save fresh calibration results. Calibration ran and either the
previous block was unusable or the results differed. Here `power_up`
in `kernel/open/cedar_linux.c` supplies a freshly zeroed buffer and
full calibration mode 2 on first entry. It frees the buffer without
persisting it. This is expected and signals neither a PHY failure nor
network association. The log alone cannot distinguish the two branches.

## Current behavior

Build and flash both default to `WIFI=open`. Explicit
`WIFI=open ./flash.sh PORT --update` selects kernel and root only.
`WIFI=vendor` selects local-only vendor output. No silent fallback.
The fake device tests cover both choices, absent output, invalid input,
backup, verification, safety refusals and restore.

During attempts 1–3, `cedar: ch=N reject=RULE` appears at most once per
rule per channel per attempt. Visible unrelated names are skipped.
Missing or unusable names can be reported without identifying a network.
Rules include frame or header failure, weaker or equal signal, channel,
malformed element, hidden or absent name, missing privacy or RSN,
RSN version, group or pairwise cipher, key management and capability bits.
The labels contain no identifiers or frame data. Selection still uses
the same passive dwell, name comparison, cipher rules and key handling.
No hardware timing measurement was made.

## Reproduction in the Linux VM

From the copied esp32 directory with the existing toolchain and programs.

```sh
WIFI=open JOBS=3 ./build.sh kernel
. .venv/bin/activate
WIFI=open ./build.sh image
python3 tests/test_bootloader.py -v
python3 -m esptool --chip esp32 image-info out/open/bootloader.bin
python3 -m esptool --chip esp32 image-info out/open/loader.bin
python3 build/downloads/*-gen_esp32part.py -q out/open/partitions.bin
bash tests/wpa.sh
python3 tests/test_flash.py -v
python3 tests/check_root.py
test ! -s build/kernel/undefined
grep -E ' _wifi_(dram|bss)_(start|end)$' build/kernel/obj/System.map
(cd out/open && sha256sum -c SHA256SUMS && wc -c *.bin && cat SHA256SUMS)
```

## VM results

The kernel and image stages passed on Ubuntu arm64, including linked
startup and division checks. No unresolved kernel symbols. WPA checks
under address and undefined-behavior sanitizers, nine fake flash tests,
the root filesystem test and all five checksum checks passed.
`.wifi_dram` spans 0x3ffae6e0 to 0x3ffafe04 exclusive, leaving 508 bytes
(previously 572). BSS ends at 0x3ffb0cd4. Kernel headroom is 377,720 bytes.

| File | Bytes | SHA256 |
| --- | ---: | --- |
| kernel.bin | 1,449,096 | `22d434a22a6b165cab9d9943b162f89bade4a3120988034b5b1190296c1faae4` |
| loader.bin | 8,832 | `50b87e21b0c43d11a0068d8ee279caeaa0a0a128e7177b3922976cd8c532d59a` |
| partitions.bin | 3,072 | `010bd5331134b4bdcf7afabbf250e24fd6445ff115f18f87ff9518993f37bc06` |
| root.bin | 454,656 | `b00310c4e3694aa1fa95fe57acb00e7357bb6e14da4414b5b55b8b7a31ca7eed` |
| bootloader.bin (source, default) | 24,800 | `f657e32e4a838b5eab396c14c99be5241f3e686069ced8faa47adf517a9eb8a2` |
| bootloader.bin (prebuilt, initial run) | 17,536 | `3d234a7471f67b013686dabd4dee7c1fa915c9928463616a94bc9297acf1abf8` |

## Source-built second stage

**This bootloader has never run on hardware.** Boot and handoff to the
custom loader are unverified. The old ELF is available only via
`BOOTLOADER=prebuilt WIFI=open ./build.sh image` (terms not verified,
local use only). This reproduced the old digest. Rebuilding with both
`./build.sh image` and `WIFI=open ./build.sh image` produced the same
source-built digest above. The partition table and Linux loader stayed
byte-identical.

The sparse ESP-IDF 6.1.1 checkout at
`051e4c4eb20346e043cdd47bc388fde75ff8af63` uses only micro-ecc as a
submodule. The arm64 compiler archive for Espressif GCC 15.2.0_20251204
passed SHA256 `c8a8255009803036ba3def98a97a7134ee5a8ac5db048425e126fcf07f27ce1c`
from the pinned tools.json. The separate environment, compiler and
checkout are under build/. Initial CMake runs exposed missing hardware
support directories in the sparse checkout. These are now included.
IDF warns that the debugger ROM symbol file is unavailable. No ROM ELF
was fetched. That optional debugger setup is outside the image build.

All four bootloader tests passed. The binary spans 0x1000 through
0x70df, leaving 3,872 bytes before 0x8000. Both images passed esptool
checksum and validation hash checks for ESP32, DIO, 40 MHz and 4 MB.
The generated config disables secure boot, encryption, rollback and
anti-rollback. The bootloader watchdog is off for this non-IDF app.
No eFuse burn, write or program routine was found in the linked text.
See [the component inventory](LICENSES.md#bootloader-link-map) derived
from the link map and source headers.

The linked `bootloader_utility_load_partition_table` in
`components/bootloader_support/src/bootloader_utility.c` (172–176)
assigns `bs->factory` by type 0 and subtype 0. With no OTA data,
`bootloader_utility_get_selected_boot_partition` returns FACTORY_INDEX
(378–381). The decoded original table has exactly one such entry at
0x10000, size 0x10000. This is a static check independent of its label.

## Earlier WPA2 review of kernel/open/cedar_wpa.c

Reviewed the single-station WPA2 personal profile, the pinned station
callers, hardware key API and transmit completion callback. This is a
source review plus host functional testing. Hardware security and radio
interoperability remain unverified.

| Finding | Change and verification |
| --- | --- |
| Pairwise installation could succeed before a failed group install. The failure flag alone left a live key, and the transmit predicate could still report it usable until the station task reset. | The failure path clears the hardware key table and wipes the link immediately, then records failure. Transmit requires a ready, healthy link. The host test fails the second install and checks the emulated active bits, pending bytes and transmit state. |
| Random generation and key derivation failures could leave pending or previous link state in memory. | Both failures use the same cleanup. The temporary derivation input is also wiped. A simulated random-source error during rekey verifies cleanup. |
| Unsupported or missing credentials in personal_select left the previous master key resident. A later reset cleared the failure flag. | Invalid selection wipes the master key and marks it unavailable across resets. A new valid selection restores eligibility. Normal link reset still retains a valid profile for reconnection. |
| The transmit capacity test added 16 to an unchecked length. Some public entry points also dereferenced absent buffers. | Check the length against capacity before subtraction, require 16 bytes of space and reject absent buffers. Host checks cover an overflowing length, one byte short and exact fit. |

The receive path checks declared EAPOL lengths, descriptor type, replay
counter and AP nonce. It verifies the message authentication code before
unwrapping key data. Initial pairwise installation requires the advertised
RSN element and a group key. A completed exchange can answer a higher-counter
retry without reinstalling keys. Reusing an installed key preserves transmit
and receive counters. Pairwise rekey waits for the old-key reply's transmit
acknowledgment before committing. The initial exchange accepts a queued
reply and the Linux data path separately waits for its acknowledgment.

The host harness uses the pinned SHA-1 and AES sources, dummy credentials,
OpenSSL key wrapping and simulated register writes. It exercises message
exchange, rejected short and invalid-tag input, replay filtering, retries,
group updates, rekey completion, failure cleanup and counter preservation
under AddressSanitizer and UndefinedBehaviorSanitizer. The random source,
radio integrity indication, hardware key writes, queue timing and actual
acknowledgments are simulated or outside these tests. Acknowledgment loss
and reconnect behavior on a real access point still need testing. The Linux
adapter retains credentials for reconnection separately from this session.

