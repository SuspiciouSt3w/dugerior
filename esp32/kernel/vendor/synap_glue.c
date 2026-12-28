// SPDX-License-Identifier: GPL-2.0
/* Extra symbols required outside the vendor function table and a boot registration probe. */
#include <linux/hex.h>
#include <linux/io.h>
#include <linux/string.h>
#include <linux/slab.h>
#include "synap_osi.h"

extern wifi_osi_funcs_t synap_osi_real;
int wifi_osi_funcs_register(wifi_osi_funcs_t *osi);
int esp_wifi_internal_osi_funcs_md5_check(const char *md5);
/* Keep linker references without calling these functions. */
int esp_wifi_init_internal(const void *cfg);
int esp_wifi_start(void);
void *const synap_wifi_kokler[] = { esp_wifi_init_internal, esp_wifi_start };

const char *WIFI_EVENT = "WIFI_EVENT";

#define YAZICI(ad) int ad(const char *fmt, ...) \
{ va_list a; int r; va_start(a, fmt); r = vprintk(fmt, a); va_end(a); return r; }
YAZICI(net80211_printf)
YAZICI(phy_printf)

int puts(const char *s) { return printk("%s\n", s); }
int hexstr2bin(const char *hex, u8 *buf, size_t len) { return hex2bin(buf, hex, len); }

static DEFINE_SPINLOCK(phy_lock);
u32 phy_enter_critical(void)
{
	unsigned long f;

	spin_lock_irqsave(&phy_lock, f);
	return f;
}
void phy_exit_critical(u32 f) { spin_unlock_irqrestore(&phy_lock, f); }

static int __init synap_wifi_dene(void)
{
	static wifi_osi_funcs_t bozuk;
	int iyi, kotu_surum, kotu_magic;

	bozuk = synap_osi_real; bozuk._version++;
	kotu_surum = wifi_osi_funcs_register(&bozuk);
	bozuk = synap_osi_real; bozuk._magic = 0;
	kotu_magic = wifi_osi_funcs_register(&bozuk);
	iyi = wifi_osi_funcs_register(&synap_osi_real);
	pr_info("synapwifi: register: valid=0x%x, bad version=0x%x, bad magic=0x%x (0=ok)\n",
		iyi, kotu_surum, kotu_magic);
	return 0;
}
late_initcall(synap_wifi_dene);

/* Additional classic ESP32 library requirements. */
u8 g_espnow_user_oui[3]; /* ESP-NOW unused */
int rtc_get_xtal(void) { return 40; } /* MHz, C/esp_hw_support/port/esp32/rtc_clk.c */
/* The DPORT workaround covers dual-core operation. A simple read suffices here. */
u32 esp_dport_access_reg_read(u32 adres) { return readl((void __iomem *)adres); }

/* The library .bss is outside Linux memory, so the kernel leaves it uncleared. */
extern char _wifi_bss_start[], _wifi_bss_end[];
static int __init synap_bss_sil(void)
{
	memset(_wifi_bss_start, 0, _wifi_bss_end - _wifi_bss_start);
	return 0;
}
pure_initcall(synap_bss_sil);
