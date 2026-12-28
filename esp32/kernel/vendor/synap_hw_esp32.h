/* SPDX-License-Identifier: GPL-2.0-only */
/*
 * Classic ESP32 register addresses and constants.
 * C/ refers to ESP-IDF v6.1.1 (051e4c4eb20346e043cdd47bc388fde75ff8af63) components/
 */
#ifndef SYNAP_HW_ESP32_H
#define SYNAP_HW_ESP32_H

/* Return codes expected by the library */
#define SYNAP_ESP_OK                0             /* C/esp_common/include/esp_err.h:22 */
#define SYNAP_ESP_FAIL              (-1)          /* C/esp_common/include/esp_err.h:23 */
#define SYNAP_ESP_ERR_NO_MEM        0x101         /* C/esp_common/include/esp_err.h:25 */
#define SYNAP_ESP_ERR_INVALID_ARG   0x102         /* C/esp_common/include/esp_err.h:26 */
#define SYNAP_ESP_ERR_INVALID_STATE 0x103         /* C/esp_common/include/esp_err.h:27 */
#define SYNAP_ESP_ERR_NOT_SUPPORTED 0x106         /* C/esp_common/include/esp_err.h:30 */

/* Radio clocks and reset */
#define SYNAP_SAAT_REG              0x3ff000cc    /* C/soc/esp32/register/soc/dport_reg.h:1031 + reg_base.h:6 */
#define SYNAP_SIFIR_REG             0x3ff000d0    /* C/soc/esp32/register/soc/dport_reg.h:1064 + reg_base.h:6 */
#define SYNAP_SAAT_ORTAK            0x000003c9    /* C/soc/esp32/register/soc/dport_reg.h:1050 */
#define SYNAP_SAAT_WIFI             0x00000406    /* C/soc/esp32/register/soc/dport_reg.h:1041 */
#define SYNAP_SAAT_BT               0x00030800    /* C/soc/esp32/register/soc/dport_reg.h:1046, 0x61 << 11 */
#define SYNAP_SAAT_PHY              0x00000000    /* No separate bit on classic, C/esp_hal_clock/esp32/include/hal/clk_gate_ll.h:160-163 */
#define SYNAP_SAAT_RNG              0x00008000    /* C/soc/esp32/register/soc/dport_reg.h:1062 */
#define SYNAP_SAAT_GEREKLI          0x00008f8f    /* C/esp_phy/esp32/include/phy_init_deps.h:9 */
#define SYNAP_SIFIR_WIFIMAC         0x00000004    /* C/soc/esp32/register/soc/dport_reg.h:1069 */
#define SYNAP_SIFIR_BT              0x00000618    /* C/esp_hal_clock/esp32/include/hal/clk_gate_ll.h:62 */
#define SYNAP_SIFIR_GUC             0x0000021d    /* C/soc/esp32/register/soc/dport_reg.h:1082 */

/* IDF clk.c startup settings missing in Linux */
/* IDF also disables SDIO and Ethernet clocks (clk.c:252-256). Leave them for their Linux drivers. */
#define SYNAP_ACILIS_SIL            0x00030c06    /* C/esp_system/port/soc/esp32/clk.c:250-251,310, Wi-Fi and BT only */
#define SYNAP_ACILIS_AC             0x00000000    /* Only RNG enabled after clk.c:310 (313) */

/* Radio power domain */
#define SYNAP_GUC_REG               0x3ff48084    /* C/soc/esp32/register/soc/rtc_cntl_reg.h:1281 + reg_base.h:21 */
#define SYNAP_GUC_KAPALI            0x00020000    /* C/soc/esp32/register/soc/rtc_cntl_reg.h:1350 */
#define SYNAP_YALITIM_REG           0x3ff48088    /* C/soc/esp32/register/soc/rtc_cntl_reg.h:1453 + reg_base.h:21 */
#define SYNAP_YALITIM_ACIK          0x10000000    /* C/soc/esp32/register/soc/rtc_cntl_reg.h:1474 */
#define SYNAP_GUC_BEKLE_US          10            /* C/esp_phy/src/phy_init.c:435 */

/* Read-only factory MAC address */
#define SYNAP_MAC_ALT_REG           0x3ff5a004    /* C/soc/esp32/register/soc/efuse_reg.h:53 + reg_base.h:38 */
#define SYNAP_MAC_UST_REG           0x3ff5a008    /* C/soc/esp32/register/soc/efuse_reg.h:63 + reg_base.h:38 */
/* Byte order in C/efuse/esp32/esp_efuse_table.c:270-275, check byte at 279 */
#define SYNAP_ROM_CRC8              0x4005d144    /* esp_crc8: C/esp_rom/esp32/ld/esp32.rom.ld:82, esp32.rom.api.ld:18 */
/* g_ticks_per_us_pro in C/esp_rom/esp32/ld/esp32.rom.ld:1368. Reserve this page in the device tree. */
#define SYNAP_ROM_MHZ               0x3ffe01e0
/* Range accepted despite checksum mismatch in C/esp_hw_support/mac_addr.c:288 */
#define SYNAP_MAC_OZEL_UST          0x18fe
#define SYNAP_MAC_OZEL_ILK          0x346a85c7
#define SYNAP_MAC_OZEL_SON          0x346a85f8

/* Interrupt sources (matrix rows), caller ic_set_interrupt_handler+27,+43 */
#define SYNAP_KAYNAKLAR             { 0 }         /* C/soc/esp32/include/soc/interrupts.h:18 */
/* CPU line 17 is level-triggered, priority 1 (C/xtensa/esp32/include/xtensa/config/core-isa.h, XCHAL_INT17_*).
 * Free in the patch 0039 device tree. */
#define SYNAP_CPU_HATTI             17

/* Radio configuration */
#define SYNAP_KALIBRASYON_TAM       2             /* C/esp_phy/include/esp_phy_init.h:60 */
#define SYNAP_KALIBRASYON_BOY       1904          /* C/esp_phy/include/esp_phy_init.h:47-51 (4+6+1894) */

/* Official PHY initialization data in C/esp_phy/esp32/phy_init_data.c:15-123, maximum power 20 dBm (C/esp_phy/Kconfig:99).
 * 107 explicit bytes, remainder zero-initialized by C */
#include "synap_phy.h"

#endif
