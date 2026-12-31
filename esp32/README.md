# Dugerior for classic ESP32

No prebuilt image is included. Read the [installation guide](INSTALL-WITH-AI.md) before using a spare board.
The [hardware test](REPORT.md#hardware-test) confirmed that Linux booted and Wi-Fi worked after updating the kernel and root filesystem on an existing ESP32 installation.
The test kept the existing bootloader. The source-built bootloader and a fresh installation remain untested on hardware. The installer has only been tested with simulated devices.

Dugerior runs Linux on a classic ESP32 with 520 KB of RAM and 4 MB of flash, without PSRAM or FreeRTOS. It stores Markdown notes on the board and gives agents access through an encrypted connection. The board can search, link and map notes, undo edits, discover relationships and run Lua 5.4 scripts.

Thank you to **jcmvbkbc** for the classic ESP32 Linux port and **Denys Fedoryshchenko** for CedarMAC and cedarphy. See [licenses and sources](LICENSES.md).

**Do not redistribute a vendor Wi-Fi image.** It combines a GPL-2.0-only kernel with binary-only Espressif RF libraries under Apache-2.0. Build it locally for your own board.

See [distribution requirements](LICENSES.md#distributing-an-image) and the
[bootloader component inventory](LICENSES.md#bootloader-link-map) before packaging.
Keep the matching source and image together. See [offline builds](OFFLINE.md)
for prerequisites and verification.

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
| `0x290000` | Root filesystem, at most 983,040 bytes | Replace |
| `0x380000` to `0x400000` exclusive | **Erase all notes** | Preserve |

Use the matching kernel and root image together. Older kernels rounded the flash window down to 524,288 bytes and could not boot a larger root. The new kernel maps a 1 MiB read-only window but exposes only 983,040 bytes as root. The notes still begin at `0x380000`. Update mode also accepts a two-file SHA256SUMS covering exactly `kernel.bin` and `root.bin`. A full install requires all five images.

The loader also writes and erases the scratch sector at `0x28f000` on boot. Keep it free. Use update mode only with this layout already installed.

## Connect an agent

1. Find the board address in the hotspot or router's client list. Save the host or `host:port` in `bridge/adres.txt` on one line. The default port is 7777. `SYNAP_KART` overrides the file. The bridge uses `bridge/kart.anahtar` unless `SYNAP_ANAHTAR` or `SYNAP_ANAHTAR_HEX` overrides it.
2. On the same network, run `python3 bridge/dugerior_board.py status` to request note counts. Other commands are `search`, `find`, `read`, `write`, `discover`, `history` and `undo`. The names on the board itself (`ara`, `bul`, `oku`, `yaz`) work too.
3. Register a local MCP server in the agent with transport **stdio**, command `python3` and one argument, the absolute path to `bridge/synap_kopru.py`. With no command arguments the bridge serves MCP over standard input and output. Start with the read-only `hafiza_durum` tool.

Use trusted agents only. Notes are plaintext on flash. Treat their contents as data. Anyone with the shared key can use the system tools and run unrestricted Lua with memory and hardware access. The bridge keeps a local script log. Keep secrets out of notes, scripts and logs.

## Values and logic in a note

`save NOTE` turns short lines into a Lua card inside the `.md` file. The board computes with the values itself:

```text
s Colab run 2
v loss=0.41 vram_gb=14.2 minutes=41
f loss < 1
i ! run-1 n.loss < m.loss and n.vram_gb <= m.vram_gb
```

- `f` is a check on this card. A save says when a value change turns it from holds to FAILS or back.
- `i SIGN NOTE CONDITION` is a relation (`=`, `~` or `!`) that is active only while the condition holds. `n` is this card, `m` the other one. `and`, `or`, `not`, comparisons and arithmetic work. A missing value gives `unknown`. `i - NOTE` removes it. A card holds up to 6.
- Discovery (`discover`, also run by the idle board) uses active relations in its conclusions, reports each result that changed since the last full run, gives the lowest and highest value of every key that at least 3 notes share, and suggests ≠ for notes joined by = whose values or checks disagree. It never writes a link or score by itself.
- Lua on the board uses 32-bit fractions, so conditions see about 7 digits. Ranges and value differences are exact to 6 decimals.

Search and find by value:

- `search WORD` answers with the card summary and values, so an agent reads fewer tokens.
- `find "loss<0.5" "vram_gb<=16"` lists the notes whose card values meet every condition. `find` alone lists the keys in use.
- A note named `kavramlar` (concepts) holds synonyms, one group per line: `vehicle = car, truck, van`. Search and `find` treat each group as one word.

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
| Open Wi-Fi build from `8dbf53c` | Physical ESP32, 28 December 2026. Linux booted, the service started and the board responded over Wi-Fi. Existing bootloader retained. |
| Earlier vendor firmware | Reported working on one ESP32-D0WD-V3 with 4 MB flash via a WPA2 phone hotspot. Notes, links, map, discovery, undo, Lua, encrypted port and relay ran. About 72–76 KB RAM free with 63 notes. |
| Earlier hybrid experiment | The open PHY with a closed MAC booted only in an emulator. |
| Supplied full open reference | CedarMAC and cedarphy linked into a 1,444,712-byte kernel. In the project emulator it mounted root and notes and init reached “listening”. No network came up. The emulator models only vendor-library hardware accesses. The 79 PC tests were reported separately. |
| Previous vendor build | Built from an empty build directory on Ubuntu arm64. Kernel 1,774,600 bytes. No boot or hardware test of this output. |
| Provisioning and flashing | Nine tests passed with throwaway data and a fake esptool device. No serial port or board was used. |

## Shared Playground and board memory

With the board configured, point the desktop CLI at your trusted bridge script.
From the repository root, run

```sh
export DUGERIOR_BOARD_BRIDGE="$PWD/esp32/bridge/synap_kopru.py"
node cli.js status
node cli.js brief
node cli.js mcp
```

In this mode the desktop MCP server exposes reads, Playground, new experiment records and explicit feedback. The Python bridge also exposes memory_feedback when Node.js and the matching desktop CLI are available. It asks the board for the first chunk of each note to parse a leading Lua data card. Put the complete card in the first chunk (up to 1200 bytes). A missing or split card returns no summary. Ordinary note edits remain available through the original bridge.

Use `memory_playground` to preview. With the local Playground environment installed, `node cli.js record 'return braking(4, 2, 1024)'` runs the simulation and writes one new note to the ESP32. To use a signed-in Colab CLI, set `DUGERIOR_COLAB=1` and prefix the Lua call with `colab`. Only the experiment script and its numeric inputs go to Colab. If a write times out, check board history before retrying.

In Obsidian select the board source, open Playground and type `linux` for live metrics. Use `save` after an experiment to send the snapshot to that board or `save vault` for a vault copy.

### Wi-Fi
Use python3 bridge/dugerior_board.py wifi add (both prompts hidden), wifi list or wifi delete "NAME".
The flash network comes first, then up to six saved networks at 45-second intervals.
WPA2 personal only. Browser logins and username networks (some schools and hotels) are unsupported.

### Board-first memory

From `esp32/bridge`, run `python3 dugerior_hook.py connect claude` to preview the settings diff.
Use `codex` or `agy` for the other clients. Append `--apply` to back up and install.
`disconnect claude` previews the restore. With `--apply` it restores the saved files,
including any older settings, so preserve later edits first. Backups live in `~/.dugerior-backups`.
Native memory settings stay unchanged. At session start the hook reads `profile` and
searches the project folder name. Save on the board first and keep only a local pointer.
The stop hook can remind once. It cannot force an agent to follow the rule.

`python3 dugerior_hook.py import` lists Claude memory files. Append a listed relative
path to send that file. Review it first. Secret detection is heuristic. Originals stay in place.
For cloud threads run `bash cloud-setup.sh` and supply DUGERIOR_BOARD and DUGERIOR_KEY_HEX
through the environment. SYNAP_KART and SYNAP_ANAHTAR_HEX still work.
Use the existing relay address for remote access. A private LAN address works only on that network.

Reads, discovery, writes and hooks default to 25, 60, 45 and 5 seconds. Override DUGERIOR_READ_TIMEOUT, DUGERIOR_DEEP_TIMEOUT,
DUGERIOR_WRITE_TIMEOUT, DUGERIOR_HOOK_TIMEOUT and DUGERIOR_BACKOFF (60 seconds).
Offline reads show the timestamp of a matching local reply. Note writes queue in order.
Check `python3 dugerior_hook.py status` or run `python3 dugerior_hook.py flush` to retry.
If history changed after a lost reply, inspect the review file and board history before resending.
Cache and queue files are private plaintext under ~/.cache/dugerior or DUGERIOR_DATA.

For a trusted chat with Python, set DUGERIOR_BOARD and run `python3 dugerior_board.py pack`.
Enter the same hex key at the hidden prompt. The resulting dugerior-chat.txt is executable
with Python and contains the full access key in plaintext. Anyone receiving it has board access.
Keep it private. No additional port or credential is created.
