# Licensing and provenance

Copyright 2026 The Dugerior authors. [Apache-2.0](LICENSE) covers original
applications, loader, bridge, relay, documentation and host tools unless a
file states otherwise. Preserve per-file notices and exceptions.

**Keep vendor images local.** Both RF binary repositories expressly license
object form under Apache-2.0. They do not provide corresponding source for
those objects. The kernel uses GPL-2.0-only, which is incompatible with
Apache-2.0 for this combined work. No vendor objects belong in this source
tree. The open kernel removes the RF archives. The default bootloader is built from source. The prebuilt fallback has unverified terms and is for local use only.

## License texts included with the source

The root [Apache license](LICENSE) applies to the original work described above.
Keep these component notices with the corresponding files and patches.

- Linux and mkcramfs — [GPL v2](licenses/GPL-2.0) and the
  [Linux system call exception](licenses/Linux-syscall-note) where marked.
- uClibc-ng — [LGPL v2.1](licenses/LGPL-2.1).
- CedarMAC — [MIT](licenses/cedarmac/LICENSE), [credits](licenses/cedarmac/NOTICE.md)
  and [ESP-IDF terms](licenses/cedarmac/ESP-IDF-LICENSE.txt).
- cedarphy — [MIT](licenses/cedarphy-MIT).
- WPA supplicant — [copyright](licenses/wpa/COPYING) and [BSD terms](licenses/wpa/README).
- [Lua](licenses/lua.txt) and [Monocypher](licenses/monocypher.md).

## Distributing an image

For each published image supply the matching complete corresponding
source for GPL-2.0 parts at the exact revisions, including the Linux tree,
all integrated drivers, local patches, configuration and scripts needed
to build and install it. Supply the matching uClibc-ng source and changes,
and relinkable application objects or equivalent complete source and
instructions to rebuild and relink each static executable against a
modified library. Preserve the LGPL rights to modify and debug those
changes. Include all applicable copyright, attribution, license, exception,
change and NOTICE texts for every component, including the bootloader.

After the open kernel, programs and source bootloader image stages, run
`WIFI=open tools/release.sh`. It collects the images, installer, source
archives, configurations, notices, relinkable objects and checksums in
`out/release/`. See OFFLINE.md for contents, host prerequisites and checks.
Keep credentials, records, device backups and vendor images private.

### Bootloader link map

The nonempty sections at ESP32 load addresses in
`build/image/idf/bootloader.map` come from ESP-IDF
`051e4c4eb20346e043cdd47bc388fde75ff8af63`.

| Components | Terms |
| --- | --- |
| `main`, `bootloader_support`, `esp_bootloader_format`, `efuse`, `esp_hw_support`, `esp_rom`, `esp_hal_security`, `esp_hal_wdt`, `hal`, `log` | Apache-2.0 |
| `soc` (dport_access and gpio_periph) | Apache-2.0 OR MIT |
| Compiler archives seen during linking | libgcc under GPL-3.0-or-later with GCC Runtime Library Exception 3.1 where marked. Picolibc has per-file terms including Tensilica MIT, Arm BSD-3-Clause and Cygnus permissive notices. |

The compiler archives appear in archive selection and cross references.
No nonempty load sections from them were found. ROM symbols such as
memcpy are absolute addresses. The required micro-ecc checkout
`24c60e243580c7868f4334a1ba3123481fe1aa48` (BSD-2-Clause) supplied
no linked code. Preserve the applicable source and toolchain notices.
The source-built bootloader is untested on hardware.

## Files maintained here

| Files | Terms |
| --- | --- |
| `kernel/linux.patch`, configuration, vendor driver, Linux adaptation in `kernel/open/`, `kernel/tools/synap-pbkdf2.c` and WPA host tests | Linux GPL-2.0 terms. Keep the exact driver and device tree tags including GPL-2.0-or-later where specified. Original host scripts and the vendor linker script carry Apache-2.0. |
| `kernel/wpa.patch` | Mixed patch. The Espressif esp_wpa_main.c hunk follows Apache-2.0. The upstream supplicant wpa.c and wpa_i.h hunks follow BSD-3-Clause. |
| `kernel/open/patches/` | 01–03 follow CedarMAC MIT. 04 follows the BSD-3-Clause supplicant. 05 modifies GPL-2.0 Linux startup code. |
| `programs/lua.patch` | MIT, see [Lua notice](licenses/lua.txt). |
| `tools/mkcramfs.c` | [npitre/cramfs-tools a95eecbf8994](https://github.com/npitre/cramfs-tools/blob/a95eecbf8994/mkcramfs.c), GPL-2.0-or-later per source header. Local changes include uncompressed storage, the size allowance, fixed-width host types and a device-name allocation check. |
| `tools/uclibc/` | Library configuration and local Xtensa additions. The two source files carry LGPL-2.1-or-later. |

Thanks to Denys Fedoryshchenko for CedarMAC and cedarphy and to jcmvbkbc
for the ESP32 Linux port. Open kernel `7974b3a8…` joined a WPA2 phone
hotspot on both reported boots, once on the second attempt. Five minutes
of watching showed no drop or panic line. Longer stability is unknown.

## Pinned inputs

Pins are in [build.sh](build.sh) and [tools/toolchain.sh](tools/toolchain.sh).
The linked revisions identify the license evidence inspected for this build.

| Component | Upstream evidence and terms |
| --- | --- |
| Classic ESP32 Linux port by jcmvbkbc | [3b01ad2a1f71, COPYING](https://github.com/jcmvbkbc/linux-xtensa/blob/3b01ad2a1f71b72b27fefa08e4bf6acbe1de874f/COPYING), GPL-2.0-only with Linux-syscall-note. The syscall exception covers normal user-space use. |
| Binutils | [6109869be64d](https://github.com/jcmvbkbc/binutils-gdb-xtensa/tree/6109869be64d), COPYING3 and gas/as.c, ld/ldmain.c, binutils/objcopy.c headers, GPL-3.0-or-later. |
| GCC 14.1.0 and libgcc | [f9a78b24ea6b](https://github.com/jcmvbkbc/gcc-xtensa/tree/f9a78b24ea6b), COPYING3, COPYING.RUNTIME and libgcc/config/xtensa/lib1funcs.S. GPL-3.0-or-later with GCC Runtime Library Exception 3.1 where marked. |
| uClibc-ng | [28290f2b8d06](https://github.com/jcmvbkbc/uclibc-ng-xtensa/tree/28290f2b8d06), README, COPYING.LIB and COPYING.LIB.boilerplate specify LGPL-2.1. Follow individual notices. Static distribution requires satisfying relinking and library source obligations. |
| Xtensa host modules | [xtensa-dynconfig 6615c332f41a](https://github.com/jcmvbkbc/xtensa-dynconfig/tree/6615c332f41a) includes GPLv3 COPYING, MIT Cadence xtensa-config.c and GNU headers under GPL-2.0-or-later or GPL-3.0-or-later. The README explains the runtime exception and recipients' ability to rebuild the plugin. |
| Processor descriptions | [xtensa_esp32 ef3bd5ed567e](https://github.com/espressif/xtensa-overlays/tree/ef3bd5ed567e/xtensa_esp32) and [config-esp32s3 f595d8653421](https://github.com/jcmvbkbc/config-esp32s3/tree/f595d8653421). Tensilica MIT notices in the compiled binutils and GDB configuration sources. Both binutils xtensa-config.h headers are GPL-2.0-or-later. The S3 core-isa.h carries the Tensilica MIT notice. |
| Lua 5.4 | [1ab3208a1fce, lua.h](https://github.com/lua/lua/blob/1ab3208a1fce/lua.h), MIT, Lua.org and PUC-Rio. |
| Monocypher | [0d85f98c9d9b, LICENCE.md](https://github.com/LoupVaillant/Monocypher/blob/0d85f98c9d9b0227e42cf795cb527dff372b40a4/LICENCE.md), BSD-2-Clause OR CC0-1.0. See [local notice](licenses/monocypher.md). |
| CedarMAC | [645edaf0b169](https://github.com/nuclearcat/cedarmac/tree/645edaf0b16988873f2fc14e0ab15526246d85c8), MIT, Denys Fedoryshchenko. Keep LICENSE, NOTICE.md with OpenMAC and other credits, and ESP-IDF-LICENSE.txt. |
| cedarphy | [1aae00301d42](https://github.com/nuclearcat/cedarphy/tree/1aae00301d42d3083a2bd2c4bb33591b5540c4b5), Denys Fedoryshchenko. README, LICENSE-MIT and LICENSE-APACHE offer MIT OR Apache-2.0. This kernel selects MIT. |
| ESP-IDF | [051e4c4eb203](https://github.com/espressif/esp-idf/tree/051e4c4eb20346e043cdd47bc388fde75ff8af63), Apache-2.0 except where marked. [Supplicant README and COPYING](https://github.com/espressif/esp-idf/tree/051e4c4eb20346e043cdd47bc388fde75ff8af63/components/wpa_supplicant) specify BSD-3-Clause, Jouni Malinen and contributors. The open subset uses BSD SHA-1 and AES sources including public-domain Rijndael credits. Vendor glue includes Apache-2.0 Espressif files and both notices in port/eloop.c. |
| Vendor RF libraries | [esp32-wifi-lib ec08f0cee472](https://github.com/espressif/esp32-wifi-lib/tree/ec08f0cee472c46e9e9c2c5f8180f74653e8c2dd) and [esp-phy-lib 20f1db053a0e](https://github.com/espressif/esp-phy-lib/tree/20f1db053a0e6cb9f1c09d255c43bf42483041d0). Each README.rst explicitly applies the repository's Apache-2.0 LICENSE to binary libraries. |
| Arduino ESP32 tools | [5e19e086c43d](https://github.com/espressif/arduino-esp32/tree/5e19e086c43d0fa5e5a596497ff8f11a0a43f6c2) has LGPL-2.1 in LICENSE.md. tools/gen_esp32part.py explicitly says Apache-2.0. The SDK version header identifies IDF 4.4.7. The pinned tree contains no separate license or linked-component inventory for tools/sdk/esp32/bin/bootloader_dio_40m.elf. Its complete redistribution terms remain unverified. |

## Host tools

The VM used esptool 5.1.0 (distribution metadata and LICENSE, GPL-2.0-or-later)
and zlib 1.3 (zlib.h, Zlib). The optional relay uses a floating Wrangler 4
dependency. The npm metadata checked for 4.177.0 lists MIT OR Apache-2.0.
The host tool ranges are separate from the firmware source pins.

The Ubuntu package notices for the host libraries used here identify GMP
6.3.0 as GPL-2.0-or-later OR LGPL-3.0-or-later, MPFR 4.2.1 and MPC 1.3.1
as LGPL-3.0-or-later, and libelf 0.190 as LGPL-3.0-or-later OR
GPL-2.0-or-later, subject to individual notices. OpenSSL 3.0.13 is
Apache-2.0. The WPA host test uses its EVP interface locally to wrap
dummy data. The test executable is temporary and never enters a firmware
image.
