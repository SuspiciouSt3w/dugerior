# CedarMAC on classic ESP32

From the project root, use `WIFI=open ./build.sh all`. Open is the default. A failed
open build stops without falling back to vendor objects.

## Inputs and integration

[build.sh](../../build.sh) applies the common Linux patch and uses
[open.sh](../tools/open.sh) to install these sources into the kernel build tree.

| Input | Commit and license |
| --- | --- |
| [CedarMAC](https://github.com/nuclearcat/cedarmac/tree/645edaf0b16988873f2fc14e0ab15526246d85c8) | `645edaf0b16988873f2fc14e0ab15526246d85c8`, MIT. Retain LICENSE, NOTICE.md and the referenced ESP-IDF-LICENSE.txt. |
| [cedarphy](https://github.com/nuclearcat/cedarphy/tree/1aae00301d42d3083a2bd2c4bb33591b5540c4b5) | `1aae00301d42d3083a2bd2c4bb33591b5540c4b5`, MIT OR Apache-2.0. This build uses the MIT option. |
| [wpa_supplicant](https://github.com/espressif/esp-idf/tree/051e4c4eb20346e043cdd47bc388fde75ff8af63/components/wpa_supplicant) | `051e4c4eb20346e043cdd47bc388fde75ff8af63`, selected crypto files under BSD-3-Clause with upstream AES credits. Keep README and COPYING. |

Denys Fedoryshchenko holds the Cedar project copyrights. See
[LICENSES.md](../../LICENSES.md) for the Linux adaptation and other inputs.

[Makefile.cedar](Makefile.cedar) builds the station, hardware interface,
WPA2-PSK/CCMP-128 code and standalone PHY into one built-in object. Patches
01–03 adapt receive buffers and division for the kernel. Patch 04 lets the
password derivation yield. The open path skips `kernel/wpa.patch`,
`kapali.sh`, the full IDF checkout and both RF archive repositories.
The image stage builds the ESP-IDF bootloader from a sparse source checkout by default. It has not run on hardware.

`cedar_port.c` provides platform hooks. The ESP32 link unit owns the PHY
state. `cedar.ld` places byte-accessed data in ordinary RAM. Keep the 8 KiB
radio stack there with `SYNAP_DMA_STACK`. The device tree enables hardware
writes via `synap_hw.izin=1`.

## Evidence and limits

The supplied reference kernel was 1,444,712 bytes. It booted in the
project emulator, mounted root and notes, and reached “listening”.
Networking never came up there. The emulator models only the hardware
accesses used by the vendor library. The older open-PHY/closed-MAC
experiment and 79 reported PC tests are separate results.

See [REPORT.md](../../REPORT.md) for this build and host checks. The previous fixed open kernel joined a phone hotspot on two boots. Clock and ROM assumptions,
interrupt line 17, DMA, cache-off flash writes, hardware key handling,
calibration, transmit power and local channel compliance remain unverified.
