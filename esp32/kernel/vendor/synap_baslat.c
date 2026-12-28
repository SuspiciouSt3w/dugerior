// SPDX-License-Identifier: GPL-2.0
/* Call vendor esp_wifi_init_internal only with synapwifi_init=1. Leave the radio off. */
#include <linux/init.h>
#include <linux/string.h>
#include "synap_osi.h"

extern wifi_osi_funcs_t synap_osi_real;
int esp_wifi_init_internal(const void *);
int esp_wifi_set_mode(int);
int esp_wifi_deinit_internal(void);
int synap_hw_baslat(void);

int esp_supplicant_init(void);
int esp_wifi_set_storage(int);
int esp_wifi_set_sleep_min_active_time(uint32_t us);
int esp_wifi_set_keep_alive_time(uint32_t us);
int esp_wifi_set_sleep_wait_broadcast_data_time(uint32_t us);

struct sifre { u32 boy, surum; void *is[11]; };
struct ayar { /* IDF v6.1.1 wifi_init_config_t */
	wifi_osi_funcs_t *osi; struct sifre s;
	int srx, drx, tx_tur, stx, dtx, rxm_tur, rxm, ctx, csi, amprx, amptx, amsdu, nvs, nano, ba, cpu, beacon, sbuf;
	u64 ozellik; bool pm; int espnow, hetb; bool hesigb, gizli; u8 rmac; int yigin, sihir;
};
static bool ac;
static int __init ac_oku(char *s) { ac = s && *s == '1'; return 0; }
early_param("synapwifi_init", ac_oku);

/* Initialize the library once without starting the radio. May sleep. Order from IDF wifi_init.c:399-512. */
int synap_wifi_baslat(void)
{
	static struct ayar a = { .osi = &synap_osi_real, .s = { sizeof(struct sifre), 1 },
		.srx = 2, .drx = 1, .tx_tur = 1, .dtx = 1, .rxm = 5, .cpu = 0, .beacon = 752, .sbuf = 6,
		.pm = false, .hetb = 1, .yigin = 3584, .sihir = 0x1F2F3F4F };
	static bool denendi;
	static int r;

	if (denendi)
		return r;
	denendi = true;
	r = synap_hw_baslat();
	if (r) {
		pr_err("synapwifi: synap_hw_baslat = %d\n", r);
		return r;
	}
	esp_wifi_set_sleep_min_active_time(50000);
	esp_wifi_set_keep_alive_time(10000000);
	esp_wifi_set_sleep_wait_broadcast_data_time(15000);
	r = esp_wifi_init_internal(&a);
	pr_info("synapwifi: esp_wifi_init_internal = 0x%x (0=ok)\n", r);
	if (r)
		return r;
	r = esp_supplicant_init();
	pr_info("synapwifi: esp_supplicant_init = 0x%x\n", r);
	if (r)
		return r;
	esp_wifi_set_storage(1); /* settings in RAM only */
	r = esp_wifi_set_mode(1);
	pr_info("synapwifi: STA mode = 0x%x\n", r);
	return r;
}

static int __init synap_baslat(void)
{
	if (ac)
		synap_wifi_baslat();
	return 0;
}
late_initcall_sync(synap_baslat);
