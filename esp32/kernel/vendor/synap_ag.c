// SPDX-License-Identifier: GPL-2.0
/*
 * Linux wlan0 interface over the vendor Wi-Fi library (station only, WPA2-PSK).
 * Use a single task for all library calls because they acquire locks.
 */
#include <linux/mm.h>
#include <linux/delay.h>
#include <linux/etherdevice.h>
#include <linux/inetdevice.h>
#include <linux/kthread.h>
#include <linux/module.h>
#include <linux/netdevice.h>
#include <linux/random.h>
#include <linux/rtnetlink.h>
#include <linux/sched/signal.h>
#include <linux/hw_random.h>
#include <linux/skbuff.h>
#include <linux/slab.h>
#include <linux/uaccess.h>
#include <linux/ip.h>
#include <linux/udp.h>
#include <net/ip.h>
#include "synap_osi.h"
#include "synap_ag.h"

/* IDF v6.1.1 esp_wifi_types_generic.h */
enum { OLAY_TARANDI = 1, OLAY_STA_START = 2, OLAY_STA_STOP = 3, OLAY_BAGLANDI = 4, OLAY_KOPTU = 5 };
#define KOPTU_NEDEN	39	/* wifi_event_sta_disconnected_t.reason */
#define NEDEN_BIZ	8	/* WIFI_REASON_ASSOC_LEAVE indicates local disconnect */
#define AYAR_BOY	184	/* sizeof(wifi_config_t) */
#define AYAR_SSID	0
#define AYAR_SIFRE	32
#define AYAR_ESIK	120	/* sta.threshold.authmode */
#define WPA2_PSK	3
#define ARDIL_COK	8	/* maximum packets awaiting transmission */

int synap_wifi_baslat(void);
int synap_read_mac(uint8_t *mac, unsigned int tur);
int esp_wifi_start(void);
int esp_wifi_set_config(int arayuz, void *ayar);
int esp_wifi_connect_internal(void);
int esp_wifi_disconnect_internal(void);
int esp_wifi_set_ps(int kip);
int esp_wifi_scan_start(const void *ayar, bool bekle);
int esp_wifi_scan_get_ap_num(u16 *n);
int esp_wifi_scan_get_ap_record(void *kayit);
int esp_wifi_clear_ap_list(void);
int synap_kimlik_ilerlet(void);
int esp_wifi_internal_set_sta_ip(void);
int esp_wifi_internal_reg_rxcb(int arayuz, int (*al)(void *tampon, u16 boy, void *eb));
void esp_wifi_internal_free_rx_buffer(void *eb);
int esp_wifi_internal_tx(int arayuz, void *tampon, u16 boy);

/* Events and the network stack schedule work for the task. */
enum { IS_AYAR, IS_BASLADI, IS_BAGLAN, IS_BAGLANDI, IS_KOPTU, IS_IP, IS_GONDER, IS_TARANDI, IS_TAZELE };

static struct net_device *ag;
static struct task_struct *gorev;
static DECLARE_WAIT_QUEUE_HEAD(wq);
static unsigned long isler;
static struct sk_buff_head giden;
static struct synap_ag_ayar ayar;	/* protected by rtnl */
static struct synap_ag_durum durum;
static bool acik, basladi;
static bool adresli;	/* wlan0 has an IP address */
static struct { s16 sira, sonuc; } anahtar[2];	/* latest install, 0 pairwise, 1 group */

/* Boot probe connects without userspace. */
static bool oto;
/* Scan and join a match for the flash record or rescan every 15 seconds. */
static bool tara;
module_param(tara, bool, 0);
/* Delay radio startup this many seconds after boot. */
static unsigned int gec;
module_param(gec, uint, 0);
module_param(oto, bool, 0);
module_param_string(ssid, ayar.ssid, sizeof(ayar.ssid), 0);
module_param_string(sifre, ayar.sifre, sizeof(ayar.sifre), 0);

static void is_ver(int is)
{
	set_bit(is, &isler);
	wake_up(&wq);
}

/* From the synap_hw.c event queue. */
void synap_olay(const char *taban, int32_t kimlik, void *veri, size_t boy)
{
	switch (kimlik) {
	case OLAY_TARANDI:
		is_ver(IS_TARANDI);
		break;
	case OLAY_STA_START:
		is_ver(IS_BASLADI);
		break;
	case OLAY_BAGLANDI:
		is_ver(IS_BAGLANDI);
		break;
	case OLAY_KOPTU:
		durum.neden = boy > KOPTU_NEDEN ? ((u8 *)veri)[KOPTU_NEDEN] : 0;
		is_ver(IS_KOPTU);
		break;
	}
	pr_info("synap_ag: evt %d, %zu B\n", kimlik, boy);
}

/* Called when WPA hands a key to the driver. */
void synap_anahtar_oldu(int grup, int sira, int sonuc);
void synap_anahtar_oldu(int grup, int sira, int sonuc)
{
	anahtar[grup].sira = sira;
	anahtar[grup].sonuc = sonuc;
	if (sonuc)
		pr_err("synap_ag: %s key failed: 0x%x\n", grup ? "grp" : "pair", sonuc);
}

/*
 * The kernel drops unicast DHCP replies before address assignment. Convert to broadcast
 * for userspace delivery. UDP checksum zero means absent on IPv4.
 */
static void dhcp_cevir(struct sk_buff *skb)
{
	struct iphdr *ip = (void *)(skb->data + ETH_HLEN);
	struct udphdr *u = (void *)(ip + 1);

	if (skb->len < ETH_HLEN + sizeof(*ip) + sizeof(*u) || ((struct ethhdr *)skb->data)->h_proto != htons(ETH_P_IP) ||
	    ip->ihl != 5 || ip->protocol != IPPROTO_UDP || (ip->frag_off & htons(0x3fff)) ||
	    u->source != htons(67) || u->dest != htons(68) || ip->daddr == htonl(INADDR_BROADCAST))
		return;
	ip->daddr = htonl(INADDR_BROADCAST);
	ip_send_check(ip);
	u->check = 0;
}

/* Called from the Wi-Fi task. Copy and release scarce buffers immediately. */
static int al(void *tampon, u16 boy, void *eb)
{
	struct sk_buff *skb = netdev_alloc_skb_ip_align(ag, boy);

	if (skb) {
		skb_put_data(skb, tampon, boy);
		if (!READ_ONCE(adresli))
			dhcp_cevir(skb);
		skb->protocol = eth_type_trans(skb, ag);
		if (skb->pkt_type != PACKET_HOST)
			ag->stats.multicast++;
		ag->stats.rx_packets++;
		ag->stats.rx_bytes += boy;
	} else {
		ag->stats.rx_dropped++;
	}
	esp_wifi_internal_free_rx_buffer(eb);
	if (skb)
		netif_rx(skb);
	return 0;
}

static int sonuc(const char *ad, int r)
{
	if (r) {
		durum.hata = r;
		pr_err("synap_ag: %s = 0x%x\n", ad, r);
	}
	return r;
}

static int ayar_yaz(void)
{
	u8 *a = kzalloc(AYAR_BOY, GFP_KERNEL);
	int r;

	if (!a)
		return -ENOMEM;
	rtnl_lock();
	memcpy(a + AYAR_SSID, ayar.ssid, strnlen(ayar.ssid, 32));
	memcpy(a + AYAR_SIFRE, ayar.sifre, strnlen(ayar.sifre, 64));
	*(u32 *)(a + AYAR_ESIK) = ayar.sifre[0] ? WPA2_PSK : 0;
	rtnl_unlock();
	r = sonuc("esp_wifi_set_config", esp_wifi_set_config(0, a));
	kfree_sensitive(a);
	return r;
}

/*
 * The hardware random generator provides real noise only with the radio on
 * (ESP32 Technical Reference Manual, Random Number Generator).
 */
static void rastgele_besle(void)
{
	u32 r[16];
	int i;

	for (i = 0; i < ARRAY_SIZE(r); i++) {
		r[i] = readl((void __iomem *)0x3ff75144);
		udelay(20);
	}
	add_hwgenerator_randomness(r, sizeof(r), 256, false);
	memzero_explicit(r, sizeof(r));
}

static void baglan(void)
{
	if (!basladi || !acik)
		return;
	if (!ayar.ssid[0]) {
		if (tara)
			sonuc("esp_wifi_scan_start", esp_wifi_scan_start(NULL, false));
		return;
	}
	sonuc("esp_wifi_connect", esp_wifi_connect_internal());
}

/*
 * Keep credentials in a dedicated flash sector outside the image and boot arguments.
 * Read one word at a time via the instruction bus.
 */
#define KAYIT_ADRES	0x4028e000
#define KAYIT_IMZA	0x31474153	/* "SAG1" */
struct kayit { u32 imza; char ad[32]; char sifre[64]; };

static bool kayit_oku(struct kayit *k)
{
	u32 i;

	for (i = 0; i < sizeof(*k) / 4; i++)
		((u32 *)k)[i] = READ_ONCE(((const u32 *)KAYIT_ADRES)[i]);
	k->ad[31] = 0;
	k->sifre[63] = 0;
	return k->imza == KAYIT_IMZA && k->ad[0];
}

/* First network containing the recorded substring in signal strength order. */
static void ag_sec(const struct kayit *k, const u8 *ad)
{
	size_t n = strlen(k->ad), i;

	for (i = 0; i + n <= strlen(ad); i++) {
		if (strncasecmp(ad + i, k->ad, n))
			continue;
		rtnl_lock();
		strscpy(ayar.ssid, ad, sizeof(ayar.ssid));
		strscpy(ayar.sifre, k->sifre, sizeof(ayar.sifre));
		rtnl_unlock();
		pr_info("synap_ag: match found\n");
		return;
	}
}

/* Omit network names so logs can be shared. */
static void tarama_yaz(void)
{
	/* IDF wifi_ap_record_t offsets 39 channel, 44 signal, 48 security */
	u8 *k = kmalloc(160, GFP_KERNEL);
	struct kayit *a = kzalloc(sizeof(*a), GFP_KERNEL);
	u16 n = 0;

	if (!k || !a)
		goto birak;
	if (!kayit_oku(a))
		a->ad[0] = 0;
	if (sonuc("esp_wifi_scan_get_ap_num", esp_wifi_scan_get_ap_num(&n)))
		n = 0;
	pr_info("synap_ag: scan, %u APs\n", n);
	while (n-- && !esp_wifi_scan_get_ap_record(k)) {
		k[38] = 0;
		pr_info("synap_ag: AP ch %u, RSSI %d dBm, auth %u\n",
			k[39], (s8)k[44], *(u32 *)(k + 48));
		if (a->ad[0] && !ayar.ssid[0])
			ag_sec(a, k + 6);
	}
	esp_wifi_clear_ap_list();
birak:
	kfree_sensitive(a);
	kfree(k);
}

static void gonder(void)
{
	struct sk_buff *skb;
	int r;

	while ((skb = skb_dequeue(&giden))) {
		/* The library copies packets. On allocation failure drop and let TCP retry. */
		r = durum.bagli ? esp_wifi_internal_tx(0, skb->data, skb->len) : -ENETDOWN;
		if (r) {
			ag->stats.tx_dropped++;
		} else {
			ag->stats.tx_packets++;
			ag->stats.tx_bytes += skb->len;
		}
		dev_kfree_skb(skb);
	}
	if (netif_queue_stopped(ag))
		netif_wake_queue(ag);
}

static int ag_gorevi(void *v)
{
	unsigned int bekle = 0;	/* last delay in seconds, doubled after each failure */
	unsigned long an = 0;	/* reconnect time in jiffies, 0 for unset */

	if (gec)
		ssleep(gec);
	for (;;) {
		if (an) {
			long kalan = an - jiffies;

			if (kalan <= 0 || !wait_event_idle_timeout(wq, isler, kalan)) {
				an = 0;
				set_bit(IS_BAGLAN, &isler);
			}
		} else {
			wait_event_idle(wq, isler);
		}
		if (test_and_clear_bit(IS_AYAR, &isler)) {
			bekle = 0;
			an = 0;
			if (sonuc("init", synap_wifi_baslat()))
				continue;
			if (basladi && acik)
				esp_wifi_disconnect_internal();
			if (!tara && ayar_yaz())
				continue;
			if (!basladi)
				sonuc("esp_wifi_start", esp_wifi_start());
			else
				set_bit(IS_BAGLAN, &isler);
		}
		if (test_and_clear_bit(IS_BASLADI, &isler)) {
			basladi = true;
			rastgele_besle();
			sonuc("esp_wifi_set_ps", esp_wifi_set_ps(0));
			sonuc("esp_wifi_internal_reg_rxcb", esp_wifi_internal_reg_rxcb(0, al));
			set_bit(IS_BAGLAN, &isler);
		}
		if (test_and_clear_bit(IS_TARANDI, &isler) && tara && !ayar.ssid[0]) {
			tarama_yaz();
			if (!ayar.ssid[0])
				an = (jiffies + 15 * HZ) ?: 1;
			else if (!ayar_yaz())
				set_bit(IS_BAGLAN, &isler);
		}
		if (test_and_clear_bit(IS_KOPTU, &isler)) {
			durum.bagli = 0;
			netif_carrier_off(ag);
			pr_info("synap_ag: link down, code %d\n", durum.neden);
			if (acik && durum.neden != NEDEN_BIZ) {
				/*
				 * After a reboot the AP may still see us as connected and reject
				 * the first request. Immediate retries connected without passing data
				 * on the board. Give the AP time to recover.
				 */
				bekle = bekle ? min(bekle * 2, 30u) : 1;
				an = (jiffies + bekle * HZ) ?: 1;
			}
		}
		if (test_and_clear_bit(IS_BAGLANDI, &isler)) {
			bekle = 0;
			an = 0;
			durum.bagli = 1;
			durum.neden = 0;
			netif_carrier_on(ag);
			pr_info("synap_ag: link up\n");
		}
		if (test_and_clear_bit(IS_BAGLAN, &isler)) {
			if (acik)
				baglan();
			else if (basladi)
				esp_wifi_disconnect_internal();
		}
		if (test_and_clear_bit(IS_TAZELE, &isler) && durum.bagli) {
			esp_wifi_disconnect_internal();
			an = (jiffies + 3 * HZ) ?: 1;
		}
		if (test_and_clear_bit(IS_IP, &isler) && durum.bagli)
			sonuc("esp_wifi_internal_set_sta_ip", esp_wifi_internal_set_sta_ip());
		if (test_and_clear_bit(IS_GONDER, &isler))
			gonder();
	}
	return 0;
}

static int ag_ac(struct net_device *d)
{
	acik = true;
	netif_start_queue(d);
	if (ayar.ssid[0])
		is_ver(basladi ? IS_BAGLAN : IS_AYAR);
	return 0;
}

static int ag_kapat(struct net_device *d)
{
	netif_stop_queue(d);
	acik = false;
	skb_queue_purge(&giden);
	is_ver(IS_BAGLAN);
	return 0;
}

static netdev_tx_t ag_gonder(struct sk_buff *skb, struct net_device *d)
{
	skb_tx_timestamp(skb);
	skb_queue_tail(&giden, skb);
	if (skb_queue_len(&giden) >= ARDIL_COK)
		netif_stop_queue(d);
	is_ver(IS_GONDER);
	return NETDEV_TX_OK;
}

static int ag_ozel(struct net_device *d, struct ifreq *ifr, void __user *veri, int komut)
{
	struct synap_ag_ayar y;

	switch (komut) {
	case SYNAP_AG_AYARLA:
		if (!capable(CAP_NET_ADMIN))
			return -EPERM;
		if (copy_from_user(&y, veri, sizeof(y)))
			return -EFAULT;
		if (!y.ssid[0] || y.ssid[32] || y.sifre[64] || (y.sifre[0] && strlen(y.sifre) < 8))
			return -EINVAL;
		ayar = y;
		memzero_explicit(&y, sizeof(y));
		if (acik)
			is_ver(IS_AYAR);
		return 0;
	case SYNAP_AG_SUREC: {
		struct task_struct *t;

		rcu_read_lock();
		for_each_process(t)
			pr_info("task %d %c %s%s\n", task_pid_nr(t), task_state_to_char(t),
				t->comm, t->flags & PF_KTHREAD ? " (kernel)" : "");
		rcu_read_unlock();
		return 0;
	}
	case SYNAP_AG_TEMIZLE:	/* drop unused file entries without /proc/sys/vm/drop_caches */
		drop_slab();
		return 0;
	case SYNAP_AG_KAYIT: {
		char s[SYNAP_AG_KAYIT_BOY];
		int n;

		if (!capable(CAP_NET_ADMIN))
			return -EPERM;
		if (!durum.bagli)
			return -ENOTCONN;
		/* hardware key slots (0-1 group, 4 pairwise) */
		n = scnprintf(s, sizeof(s), "grp %d rc 0x%x, pair rc 0x%x, slots 0x%x, rx %lu bcast %lu drop %lu, tx %lu drop %lu\n",
			      anahtar[1].sira, anahtar[1].sonuc, anahtar[0].sonuc, readl((void __iomem *)0x3ff73814),
			      d->stats.rx_packets, d->stats.multicast, d->stats.rx_dropped, d->stats.tx_packets, d->stats.tx_dropped);
		return copy_to_user(veri, s, n + 1) ? -EFAULT : 0;
	}
	case SYNAP_AG_KIMLIK:
		return capable(CAP_NET_ADMIN) ? synap_kimlik_ilerlet() : -EPERM;
	case SYNAP_AG_TAZELE:
		/* Reconnect if the link appears up but passes no packets. */
		if (!capable(CAP_NET_ADMIN))
			return -EPERM;
		pr_info("synap_ag: rx %lu (bcast %lu drop %lu), tx %lu (drop %lu), reconnect\n",
			d->stats.rx_packets, d->stats.multicast, d->stats.rx_dropped,
			d->stats.tx_packets, d->stats.tx_dropped);
		is_ver(IS_TAZELE);
		return 0;
	case SYNAP_AG_DURUM:
		return copy_to_user(veri, &durum, sizeof(durum)) ? -EFAULT : 0;
	}
	return -EOPNOTSUPP;
}

static const struct net_device_ops ag_isleri = {
	.ndo_open = ag_ac,
	.ndo_stop = ag_kapat,
	.ndo_start_xmit = ag_gonder,
	.ndo_siocdevprivate = ag_ozel,
	.ndo_validate_addr = eth_validate_addr,
};

static int ip_geldi(struct notifier_block *n, unsigned long olay, void *v)
{
	struct in_ifaddr *ifa = v;

	if (ifa->ifa_dev->dev != ag)
		return NOTIFY_DONE;
	WRITE_ONCE(adresli, olay == NETDEV_UP);
	if (olay == NETDEV_UP)
		is_ver(IS_IP);
	return NOTIFY_DONE;
}
static struct notifier_block ip_bildirim = { .notifier_call = ip_geldi };

static int __init ag_kur(void)
{
	u8 mac[ETH_ALEN];
	int r;

	skb_queue_head_init(&giden);
	ag = alloc_netdev(0, "wlan%d", NET_NAME_ENUM, ether_setup);
	if (!ag)
		return -ENOMEM;
	ag->netdev_ops = &ag_isleri;
	ag->tx_queue_len = 16;
	if (synap_read_mac(mac, 0) || !is_valid_ether_addr(mac))
		eth_hw_addr_random(ag); /* empty eFuse in emulator */
	else
		eth_hw_addr_set(ag, mac);
	netif_carrier_off(ag);
	gorev = kthread_create(ag_gorevi, NULL, "synap_ag");
	if (IS_ERR(gorev)) {
		r = PTR_ERR(gorev);
		goto birak;
	}
	r = register_netdev(ag);
	if (r) {
		kthread_stop(gorev);
		goto birak;
	}
	register_inetaddr_notifier(&ip_bildirim);
	wake_up_process(gorev);
	if (oto && (ayar.ssid[0] || tara)) {
		acik = true;
		is_ver(IS_AYAR);
	}
	return 0;
birak:
	free_netdev(ag);
	return r;
}
late_initcall_sync(ag_kur);
