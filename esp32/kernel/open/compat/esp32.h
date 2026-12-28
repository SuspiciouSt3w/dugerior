/* SPDX-License-Identifier: GPL-2.0-only */
#pragma once
/* The D0WD Wi-Fi driver owns the clock gates exclusively. */
enum {
	CLOCK_REG = 0x3ff000cc, RESET_REG = 0x3ff000d0,
	CLOCK_COMMON = 0x3c9, CLOCK_WLAN = 0x406, CLOCK_RF = 0x30800,
	CLOCK_RNG = 1 << 15, RESET_MAC = 1 << 2, RESET_RF = 0x618,
	POWER_REG = 0x3ff48084, ISO_REG = 0x3ff48088,
	EFUSE_LO = 0x3ff5a004, EFUSE_HI = 0x3ff5a008,
	SYNAP_ROM_MHZ_ADDR = 0x3ffe01e0, /* CPU MHz word used by the ROM delay */
	CPU_LINE = 17, WIFI_SOURCE = 0, CAL_BYTES = 1904
};
#define SYNAP_ROM_MHZ SYNAP_ROM_MHZ_ADDR
void coex_bt_high_prio(void);
u8 temprature_sens_read(void);
void set_xpd_sar(bool on);
