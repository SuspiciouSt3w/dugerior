# Rebuilding Dugerior for classic ESP32

Use Linux arm64 or x86-64, a simple path without spaces and the host tools
listed in README.md. Run commands from the unpacked source directory.
`sha256sum -c SHA256SUMS` checks the release files before use.
`MANIFEST.tsv` lists the archives, revisions, terms and hashes. SOURCES.txt
records the local patches and build inputs. Configs under configs/ are the
final Linux, uClibc-ng and bootloader configurations. Only the absolute
kernel headers directory in uClibc is replaced by @KERNEL_HEADERS@.

## Host tools

The archive contains source for the Linux cross compiler, binutils,
configuration modules and runtime. Use an existing matching build/toolchain
directory or symlink, or run `OFFLINE=1 WIFI=open ./build.sh toolchain` first.
Do not rebuild a toolchain over a working copy. The compiler source pins and
local runtime changes are in tools/toolchain.sh and tools/uclibc/.

Host Python packages and the separate ESP boot compiler are prerequisites.
Prepare them before disconnecting. Activate a Python 3.10+ environment with
esptool 5.1.0. Reuse build/bootloader/env and build/bootloader/15.2.0_20251204
from the source bootloader build, or provide symlinks to those directories.
For a fresh host, prepare the former with Python venv and install
`notices/python-versions.txt` with pip -r, then create its empty complete marker.
For the latter, put the matching xtensa-esp-elf Linux compiler tar.xz from
the release named in tools/bootloader.sh into archives/ before the first build.
The script checks the architecture-specific SHA256 before extracting it.
The two host tool environments and compiler binaries are outside the package.

## Offline build

```sh
export OFFLINE=1 WIFI=open JOBS=3
./build.sh kernel
./build.sh programs
./build.sh image
(cd out/open && sha256sum -c ../../IMAGES.sha256)
```

Offline mode uses archives/ and skips Git, downloads and pip. On Linux with
libseccomp.so.2, prefix any command with `python3 tools/no-network.py` to
deny new sockets to it and its children. To repeat the packaging step run
`OFFLINE=1 WIFI=open tools/release.sh` after the three stages.

## Relinking

`tools/relink.sh` unpacks uClibc-ng, applies the local Xtensa changes, rebuilds
it in an isolated sysroot and uses the exact commands in tools/link.sh with
relink/objects. It prints the new directory and hashes. Compare those with
relink/PROGRAMS.sha256. To use a modified library, pass an unpacked, modified
uClibc-ng source directory as the sole argument. Local configuration and the
two Xtensa additions still apply. You can modify the library and debug those
changes. Copy the three new programs to build/programs/root/ and repeat the
image stage to use them. Changes will affect the image checksum.

## Scope

The Linux tree omits an unrelated SGX signing test fixture. GCC omits the
Go TLS example and its key and certificate fixtures. The IDF archive is the
bootloader component and tools subset, without tests or prebuilt libraries.
tools/bootloader.sh drops an unused prebuilt Xtensa HAL link and supplies the
IDF version from the pin. The supplicant archive contains the files used by
the open build. Vendor RF code and prebuilt bootloaders are outside this kit.
The original source headers accompany the source. notices/*.txt.gz gathers
per-file attribution and license lines from source headers plus license files.
See LICENSES.md for details and the per-file exceptions.
