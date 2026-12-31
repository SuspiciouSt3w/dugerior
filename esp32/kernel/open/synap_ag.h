/* SPDX-License-Identifier: GPL-2.0 */
/* Private wlan0 ioctls shared with userspace. */
#ifndef SYNAP_AG_H
#define SYNAP_AG_H
#include <linux/sockios.h>
#include <linux/types.h>

#define SYNAP_AG_AYARLA	(SIOCDEVPRIVATE + 0)	/* read struct synap_ag_ayar and reconnect */
#define SYNAP_AG_DURUM	(SIOCDEVPRIVATE + 1)	/* write struct synap_ag_durum */
#define SYNAP_AG_SUREC	(SIOCDEVPRIVATE + 2)	/* log tasks to the kernel log without /proc */
#define SYNAP_AG_TAZELE	(SIOCDEVPRIVATE + 3)
#define SYNAP_AG_TEMIZLE	(SIOCDEVPRIVATE + 4)
#define SYNAP_AG_KAYIT	(SIOCDEVPRIVATE + 5)	/* write at most SYNAP_AG_KAYIT_BOY bytes of diagnostic text */
#define SYNAP_AG_KIMLIK	(SIOCDEVPRIVATE + 6)	/* use the next fallback MAC at boot and return its index, 0 for factory */
#define SYNAP_AG_ISIK (SIOCDEVPRIVATE + 7) /* unsigned seconds, 0 clears GPIO2 */
#define SYNAP_AG_KAYIT_BOY	240

struct synap_ag_ayar {
	char ssid[33];		/* up to 32 bytes plus NUL */
	char sifre[65];		/* WPA2, NUL-terminated 64 hex PMK or 8-63 byte passphrase */
};

struct synap_ag_durum {
	__s32 bagli;		/* 1 when connected */
	__s32 neden;		/* last disconnect reason (wifi_err_reason_t), 0 for none */
	__s32 hata;		/* last driver error, 0 for none */
};
#endif
