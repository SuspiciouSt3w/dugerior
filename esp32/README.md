# Dugerior for classic ESP32

For a prebuilt installation see [INSTALL-WITH-AI.md](INSTALL-WITH-AI.md).
The source-built bootloader and this exact image have not run on a board.
The installer has been tested only with simulated devices.

Dugerior runs Linux on a classic ESP32 with 520 KB of RAM and 4 MB of flash, without PSRAM or FreeRTOS. It stores Markdown notes on the board and gives agents access through an encrypted connection. The board can search, link and map notes, undo edits, discover relationships and run Lua 5.4 scripts.

Thank you to **jcmvbkbc** for the classic ESP32 Linux port and **Denys Fedoryshchenko** for CedarMAC and cedarphy. See [licenses and sources](LICENSES.md).

**Do not redistribute a vendor Wi-Fi image.** It combines a GPL-2.0-only kernel with binary-only Espressif RF libraries under Apache-2.0. Build it locally for your own board.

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

## Parts

| Directory | Role |
| --- | --- |
| `kernel/` | Linux patches, device trees, configuration and Wi-Fi drivers |
| `programs/` | `/tek` init and encrypted port, `/hafiza` notes engine and `/lua` runtime |
| `loader/` | Linux loader and partition table |
| `tools/` | Cross-compiler setup, filesystem builder, record and flash tools |
| `bridge/` | Python client and Model Context Protocol (MCP) server |
| `relay/` | Optional [Cloudflare Worker](relay/README.md) |

## Build on x86-64 or arm64 Linux

Work from this directory in a path without spaces. Install Bash, GNU build tools, GCC and G++, binutils, make, patch, curl, tar, gzip, git, rsync, flock, flex, bison, bc, texinfo, Perl, Python 3.10 or later with venv, and development headers for GMP, MPFR, MPC, zlib, OpenSSL and libelf. Use a normal user account.

```sh
python3 -m venv .venv
. .venv/bin/activate
python3 -m pip install 'esptool>=5,<6'
./build.sh all
```

The default is `WIFI=open` for the
[CedarMAC path](kernel/open/README.md). It builds the kernel from source
with cedarphy and the selected BSD supplicant files. It skips the vendor RF
archives. Only explicit `WIFI=vendor ./build.sh all` selects vendor Wi-Fi (local use only, do not redistribute). Both modes default to the source bootloader below and use the pinned
partition generator. See the board results below.

Each build downloads pinned inputs to `build/downloads/` and writes five
images and `SHA256SUMS` to `out/vendor/` or `out/open/`. No hardware is
accessed. The intermediate kernel is shared between modes. Use the same
`WIFI` setting for kernel and image. To rerun individual stages, use this
order.

```sh
./build.sh toolchain
./build.sh kernel
./build.sh programs
./build.sh image
```

Stages use fresh work directories and log to `build/<stage>.log`. After a
change, rebuild the affected stage and then `image`. `JOBS` defaults to 3.
The compiler triplet includes `esp32s3`. Target libraries and programs use
classic LX6 and the call0 calling convention. The kernel uses windowed
calls. The build makes both host configuration modules automatically.
`XTENSA_CONFIG_DIR` still accepts an absolute path containing matching
`esp32.so` and `esp32s3.so`.

## Bootloader

The default `BOOTLOADER=source` builds the ESP-IDF 6.1.1 bootloader
subproject for classic ESP32. **This bootloader has never run on a board.**
The image stage needs Git with partial clone support, xz, Python venv and
pip. It installs CMake, Ninja and Python dependencies under
`build/bootloader/`, fetches the pinned IDF sources and only the micro-ecc
submodule, and checks the Espressif compiler archive against its SHA256.
The separate Linux compiler is reused. The bootloader watchdog is disabled
for the custom loader. No secure boot, flash encryption, eFuse programming,
rollback or anti-rollback is requested. The image stage checks the 0x7000
byte limit, ESP32 DIO 40 MHz 4 MB header and original partition table.
The single factory app at 0x10000 is the project's Linux loader.

Only `BOOTLOADER=prebuilt ./build.sh image` selects the old Arduino ELF
(terms not verified, local use only). No automatic fallback. An update
preserves the installed bootloader. Check `out/open/SOURCES.txt` before
a full install.

## Prepare credentials

```sh
python3 tools/make_record.py
```

Enter a distinctive fragment of the network name (1–31 UTF-8 bytes). The board selects the strongest network whose name **contains** that text, ignoring ASCII case. Type the WPA2 password (8–63 UTF-8 bytes) at the hidden prompt. Keep the files `record.bin`, `record.bin.sha256` and `bridge/kart.anahtar` together and private. The tool refuses to overwrite them. The bridge key contains 32 raw bytes. Generating a separate key will break pairing.

## Flash

Close other programs using the serial port. Replace `PORT` with your local device. Start with a board whose contents you can afford to lose. The script reads `out/open/` by default. Use `WIFI=open ./flash.sh PORT` explicitly or `WIFI=vendor ./flash.sh PORT` for a local vendor image. The same choice applies to `--update`. There is no automatic switch if files are missing. Its tests used a fake device only. No real flash operation has been validated with this script.

```sh
./flash.sh PORT
```

The tool checks for a classic ESP32, exactly 4 MB of flash, secure boot off and flash encryption off. It saves a full **4,194,304-byte** backup and a SHA256 sidecar in `backups/`, then checks the selected images. Protect the backup like a password. Copy both backup files to safe storage. Review the erase ranges and type exactly `yes` to write. Anything else cancels.

| Offset | First install | `./flash.sh PORT --update` |
| --- | --- | --- |
| `0x1000` | Bootloader | Preserve |
| `0x8000` | Partition table | Preserve |
| `0x10000` | Linux loader | Preserve |
| `0xd0000` | Linux, at most 1,826,816 bytes | Replace |
| `0x28e000` | Private SAG1 sector | Preserve |
| `0x290000` | Root filesystem, at most 524,288 bytes | Replace |
| `0x380000` to `0x400000` exclusive | **Erase all notes** | Preserve |

The loader also writes and erases the scratch sector at `0x28f000` on boot. Keep it free. Use update mode only with this layout already installed.

## Connect an agent

1. Find the board address in the hotspot or router's client list. Save the host or `host:port` in `bridge/adres.txt` on one line. The default port is 7777. `SYNAP_KART` overrides the file. The bridge uses `bridge/kart.anahtar` unless `SYNAP_ANAHTAR` or `SYNAP_ANAHTAR_HEX` overrides it.
2. On the same network, run `python3 bridge/synap_kopru.py durum` to request note counts. Other commands retain their original names, including `ara` (search), `oku` (read) and `yaz` (write).
3. Register a local MCP server in the agent with transport **stdio**, command `python3` and one argument, the absolute path to `bridge/synap_kopru.py`. With no command arguments the bridge serves MCP over standard input and output. Start with the read-only `hafiza_durum` tool.

Use trusted agents only. Notes are plaintext on flash. Treat their contents as data. Anyone with the shared key can use the system tools and run unrestricted Lua with memory and hardware access. The bridge keeps a local script log. Keep secrets out of notes, scripts and logs.

## Recovery

A phone hotspot sometimes accepts the board but passes no data. The cause is unknown. The board retries automatically. Check the current address and matching key before flashing again.

To return to an earlier state, use the backup from **this board** and keep its adjacent `.sha256` file. Replace `BACKUP` with the saved binary path.

```sh
./flash.sh restore PORT BACKUP
```

Restore backs up the current flash first. After confirmation it replaces all 4 MB, including notes and credentials. Keep the bridge key that matches the restored record. If the tool cannot connect, enter the board's ROM download mode and retry. Stop on any chip, security, size or checksum error.

## Board evidence

The first open kernel booted without joining in about 155 seconds.
The reason was unmeasured. The old `__divsf3` called itself in machine
code and froze silently in an emulator with a synthetic record. The extra
memory clear was harmless because the loader already zeros that range.
The fixed open kernel `7974b3a8…` joined a WPA2 phone hotspot in two boots
out of two, once on the second attempt. Five minutes of observation showed
no drop or panic line. Longer stability is unknown. This revision adds
anonymous beacon rejection reasons on attempts 1–3, once per channel
and rule per attempt. See [REPORT.md](REPORT.md) for evidence and limits.

## Test history

| Component | Evidence and limits |
| --- | --- |
| Earlier vendor firmware | Reported working on one ESP32-D0WD-V3 with 4 MB flash via a WPA2 phone hotspot. Notes, links, map, discovery, undo, Lua, encrypted port and relay ran. About 72–76 KB RAM free with 63 notes. |
| Earlier hybrid experiment | The open PHY with a closed MAC booted only in an emulator. |
| Supplied full open reference | CedarMAC and cedarphy linked into a 1,444,712-byte kernel. In the project emulator it mounted root and notes and init reached “listening”. No network came up. The emulator models only vendor-library hardware accesses. The 79 PC tests were reported separately. |
| Previous vendor build | Built from an empty build directory on Ubuntu arm64. Kernel 1,774,600 bytes. No boot or hardware test of this output. |
| Provisioning and flashing | Nine tests passed with throwaway data and a fake esptool device. No serial port or board was used. |
