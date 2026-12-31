// SPDX-License-Identifier: GPL-2.0
/* wlan0, CedarMAC WPA2-PSK. Only the radio thread accesses the device. */
#include <linux/mm.h>
#include <linux/completion.h>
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
#include <net/arp.h>
#include <net/ip.h>
#include "cedar_linux.h"
#include "synap_ag.h"

enum { IS_AYAR, IS_TAZELE, IS_GONDER, ARDIL_COK = 2 };
static DEFINE_SPINLOCK(durum_kilit);
static struct net_device *ag;
static struct task_struct *gorev;
static DECLARE_WAIT_QUEUE_HEAD(wq);
static unsigned long isler;
static struct sk_buff_head giden;
static struct synap_ag_ayar ayar;	/* durum_kilit */
static DECLARE_COMPLETION(kapandi);
static struct synap_ag_durum durum;
#ifdef ISIK
/* The radio thread keeps running while synap waits for a command. durum_kilit held. */
static unsigned long isik_son;
static void isik_ayarla(unsigned int sec)
{
	isik_son = sec ? ((jiffies + sec * HZ) ?: 1) : 0;
	writel(BIT(2), (void __iomem *)(sec ? 0x3ff44008 : 0x3ff4400c));
}
#endif
static bool acik;
static bool adresli;	/* wlan0 has an IP address */
static struct { s16 sira, sonuc; } anahtar[2];	/* latest install, 0 pairwise, 1 group */

#undef MODULE_PARAM_PREFIX
#define MODULE_PARAM_PREFIX "synap_ag."

/* Boot probe connects without userspace. */
static bool oto;
/* Rescan after 15 seconds if no SAG1 match exists. */
static bool tara;
module_param(tara, bool, 0);
/* Delay radio startup this many seconds after boot. */
static unsigned int gec;
module_param(gec, uint, 0);
module_param(oto, bool, 0);
module_param_string(ssid, ayar.ssid, sizeof(ayar.ssid), 0);
module_param_string(sifre, ayar.sifre, sizeof(ayar.sifre), 0);

void cedar_wake(void)
{
	wake_up(&wq);
}

bool cedar_cancelled(void)
{
	return !READ_ONCE(acik) || test_bit(IS_AYAR, &isler) ||
	       test_bit(IS_TAZELE, &isler) || kthread_should_stop();
}

void cedar_wait_scan(void)
{
	wait_event_idle_timeout(wq, cedar_pending() || cedar_cancelled(), 1);
	cond_resched();
}

bool cedar_pmk_yield(void)
{
	cond_resched();
	return cedar_cancelled();
}

static void is_ver(int is)
{
	set_bit(is, &isler);
	wake_up(&wq);
}


void cedar_key_result(bool group, unsigned slot, bool ok)
{
	spin_lock_bh(&durum_kilit);
	anahtar[group].sira = slot;
	anahtar[group].sonuc = ok ? 0 : -EIO;
	spin_unlock_bh(&durum_kilit);
	if (cedar_diag_verbose())
		pr_info("cedar: key %s slot=%u ok=%d slots=0x%x\n",
			group ? "grp" : "pair", slot, ok,
			readl((void __iomem *)0x3ff73814));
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


void cedar_deliver(u8 *tampon, unsigned int boy)
{
	struct sk_buff *skb;
	if (!READ_ONCE(acik) || !netif_running(ag) || boy < ETH_HLEN || boy > ETH_FRAME_LEN) {
		ag->stats.rx_dropped++;
		cedar_free(tampon);
		return;
	}
	skb = netdev_alloc_skb_ip_align(ag, boy);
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

	cedar_free(tampon);
	if (skb)
		netif_rx(skb);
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
	/* A 64-digit PMK fits without a terminator. */
	return k->imza == KAYIT_IMZA && k->ad[0];
}


static int baglan(void)
{
	struct synap_ag_ayar y;
	struct kayit k = {};
	int r = -ENOENT;
	bool parcali;
	spin_lock_bh(&durum_kilit);
	y = ayar;
	spin_unlock_bh(&durum_kilit);
	parcali = tara && !y.ssid[0];
	if (parcali) {
		if (!kayit_oku(&k)) {
			cedar_diag_set_stage("sag1");
			goto out;
		}
		strscpy(y.ssid, k.ad, sizeof(y.ssid));
		memcpy(y.sifre, k.sifre, 64);
		y.sifre[64] = 0;
	}
	r = cedar_start(ag, &y, parcali);
out:
	memzero_explicit(&k, sizeof(k));
	memzero_explicit(&y, sizeof(y));
	return r;
}

static void durum_yaz(bool up, int reason, int err)
{
	spin_lock_bh(&durum_kilit);
#ifdef ISIK
	if (!up && isik_son)
		isik_ayarla(0);
#endif
	durum = (struct synap_ag_durum){ up, reason, err };
	spin_unlock_bh(&durum_kilit);
	if (up)
		netif_carrier_on(ag);
	else
		netif_carrier_off(ag);
}

static void kapat(int reason, int err)
{
	durum_yaz(false, reason, err);
	cedar_stop();
	ag->stats.tx_dropped += skb_queue_len(&giden);
	skb_queue_purge(&giden);
}

static void gonder(void)
{
	struct sk_buff *skb;
	if (!cedar_can_send())
		return;
	skb = skb_dequeue(&giden);
	if (skb) {
		if (cedar_send(skb))
			ag->stats.tx_dropped++;
		dev_kfree_skb(skb);
	}
	if (READ_ONCE(acik) && netif_running(ag) && netif_queue_stopped(ag))
		netif_wake_queue(ag);
}

/* Some access points lose the broadcast that asks for our address, so neighbours stop finding the board.
 * Announce the address instead of waiting to be asked. */
#define DUYURU (10*HZ)
static void duyur(void)
{
	static unsigned long son;
	__be32 ip;

	if (time_before(jiffies, son + DUYURU))
		return;
	son = jiffies;
	ip = inet_select_addr(ag, 0, RT_SCOPE_UNIVERSE);
	if (ip)
		arp_send(ARPOP_REQUEST, ETH_P_ARP, ip, ag, ip, NULL, ag->dev_addr, NULL);
}

static int ag_gorevi(void *unused)
{
	unsigned int bekle = 0;
	unsigned long tekrar = 0;
	bool etkin = false;
	if (gec)
		wait_event_idle_timeout(wq, kthread_should_stop() ||
					(!READ_ONCE(acik) && test_bit(IS_AYAR, &isler)),
					(unsigned long)gec * HZ);
	while (!kthread_should_stop()) {
		long timeout = etkin ? 1 : MAX_SCHEDULE_TIMEOUT;
		int r = 0, reason = 0;
		if (tekrar)
			timeout = time_after_eq(jiffies, tekrar) ? 0 : tekrar - jiffies;
		cond_resched();
		if (timeout)
			wait_event_idle_timeout(wq, READ_ONCE(isler) || cedar_pending() ||
						(!skb_queue_empty(&giden) && cedar_can_send()) ||
						kthread_should_stop(), timeout);
		if (kthread_should_stop())
			break;
		test_and_clear_bit(IS_GONDER, &isler);
		if (test_and_clear_bit(IS_AYAR, &isler)) {
			clear_bit(IS_TAZELE, &isler);
			if (etkin)
				kapat(8, 0);
			etkin = false;
			bekle = 0;
			if (!READ_ONCE(acik)) {
				cedar_forget();
				complete(&kapandi);
				tekrar = 0;
				continue;
			}
			tekrar = jiffies ?: 1;
		}
		if (test_and_clear_bit(IS_TAZELE, &isler) && etkin) {
			kapat(8, 0);
			etkin = false;
			tekrar = (jiffies + 3*HZ) ?: 1;
		}
		if (!READ_ONCE(acik)) {
			tekrar = 0;
			continue;
		}
		const char *err_src = NULL;
		if (tekrar && time_after_eq(jiffies, tekrar)) {
			tekrar = 0;
			cedar_diag_attempt_begin();
			r = baglan();
			etkin = !r;
			if (r < 0)
				err_src = "start";
		}
		if (test_bit(IS_AYAR, &isler) || !READ_ONCE(acik)) {
			if (r < 0)
				cedar_diag_fail("start", r, 0, 0);
			continue;
		}
		if (etkin) {
#ifdef ISIK
			spin_lock_bh(&durum_kilit);
			if (isik_son && time_after_eq(jiffies, isik_son))
				isik_ayarla(0);
			spin_unlock_bh(&durum_kilit);
#endif
			r = cedar_poll(&reason);
			if (r < 0)
				err_src = "poll";
		}
		if (r < 0) {
			kapat(reason, r);
			etkin = false;
			bekle = r == -ENOENT ? 15 : bekle ? min(bekle*2, 30u) : 1;
			tekrar = (jiffies + bekle*HZ) ?: 1;
			cedar_diag_fail(err_src ?: "poll", r, reason, bekle);
		} else if (r > 0 && READ_ONCE(acik) && !test_bit(IS_AYAR, &isler)) {
			if (!durum.bagli) {
				bekle = 0;
				durum_yaz(true, 0, 0);
				cedar_diag_carrier_up();
			}
			duyur();
			gonder();
		}
	}
	kapat(8, 0);
	cedar_forget();
	return 0;
}

static int ag_ac(struct net_device *d)
{
	bool zaten_acik = READ_ONCE(acik);
	WRITE_ONCE(acik, true);
	netif_start_queue(d);
	if (!zaten_acik && (ayar.ssid[0] || tara))
		is_ver(IS_AYAR);
	return 0;
}

static int ag_kapat(struct net_device *d)
{
	netif_stop_queue(d);
	reinit_completion(&kapandi);
	WRITE_ONCE(acik, false);
	durum_yaz(false, 8, 0);
	skb_queue_purge(&giden);
	is_ver(IS_AYAR);
	/* The task does not wait for RTNL. */
	wait_for_completion(&kapandi);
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

		if (copy_from_user(&y, veri, sizeof(y))) {
			memzero_explicit(&y, sizeof(y));
			return -EFAULT;
		}
		if (!y.ssid[0] || y.ssid[32] || y.sifre[64] || strlen(y.sifre) < 8 ||
		    (strlen(y.sifre) == 64 && strspn(y.sifre, "0123456789abcdefABCDEF") != 64)) {
			memzero_explicit(&y, sizeof(y));
			return -EINVAL;
		}
		spin_lock_bh(&durum_kilit);
		ayar = y;
		spin_unlock_bh(&durum_kilit);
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
#ifdef ISIK
	case SYNAP_AG_ISIK: {
		unsigned int sec;

		if (!capable(CAP_NET_ADMIN))
			return -EPERM;
		if (copy_from_user(&sec, veri, sizeof(sec)))
			return -EFAULT;
		if (sec > 13)
			return -EINVAL;
		spin_lock_bh(&durum_kilit);
		isik_ayarla(durum.bagli ? sec : 0);
		spin_unlock_bh(&durum_kilit);
		return 0;
	}
#endif
	case SYNAP_AG_KAYIT: {
		char s[SYNAP_AG_KAYIT_BOY];
		struct cedar_tx_stats tx;
		int n, v[10];

		if (!capable(CAP_NET_ADMIN))
			return -EPERM;

		spin_lock_bh(&durum_kilit);
		cedar_read_tx(&tx);
		cedar_track(v);
		n = scnprintf(s, sizeof(s), "g%d/%d p%d s%x rx %lu bcast %lu drop %lu tx %lu drop %lu rate %u retry %u deauth %u deaf %u pw %d/%d/%d/%d t%d/%d pa%x b%d a%d v%d\n",
			      anahtar[1].sira, anahtar[1].sonuc, anahtar[0].sonuc, readl((void __iomem *)0x3ff73814),
			      d->stats.rx_packets, d->stats.multicast, d->stats.rx_dropped, d->stats.tx_packets, d->stats.tx_dropped,
			      tx.rate, tx.retry, tx.deauth, cedar_deaf(),
			      v[0], v[1], v[2], v[3], v[4], v[5], v[6], v[7], v[8], v[9]);
		spin_unlock_bh(&durum_kilit);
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

	case SYNAP_AG_DURUM: {
		struct synap_ag_durum d;
		spin_lock_bh(&durum_kilit);
		d = durum;
		spin_unlock_bh(&durum_kilit);
		return copy_to_user(veri, &d, sizeof(d)) ? -EFAULT : 0;
	}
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
	if (cedar_diag_verbose() && (olay == NETDEV_UP || olay == NETDEV_DOWN))
		pr_info("cedar: addr %s\n", olay == NETDEV_UP ? "up" : "down");
	return NOTIFY_DONE;
}
static struct notifier_block ip_bildirim = { .notifier_call = ip_geldi };

/* Written by _startup after unpacking .init.data. */
u32 cedar_bss_dirty __initdata;

static int __init ag_kur(void)
{
	u8 mac[ETH_ALEN];
	bool efuse_mac;
	int r;

	pr_info("cedar: wifi_bss nonzero_words=%u\n", cedar_bss_dirty);
	skb_queue_head_init(&giden);
	ag = alloc_netdev(0, "wlan%d", NET_NAME_ENUM, ether_setup);
	if (!ag)
		return -ENOMEM;
	ag->netdev_ops = &ag_isleri;
	ag->tx_queue_len = 2;
	efuse_mac = !synap_read_mac(mac, 0) && is_valid_ether_addr(mac);
	if (!efuse_mac)
		eth_hw_addr_random(ag); /* empty eFuse in emulator */
	else
		eth_hw_addr_set(ag, mac);
	netif_carrier_off(ag);

	r = cedar_irq_init();
	if (r)
		goto birak;
	gorev = kthread_create_on_node(ag_gorevi, NULL, SYNAP_DMA_STACK, "synap_ag") /* 8 KB stack in ordinary RAM */;
	if (IS_ERR(gorev)) {
		r = PTR_ERR(gorev);
		goto birak;
	}
	wake_up_process(gorev);
	r = register_netdev(ag);
	if (r) {
		kthread_stop(gorev);
		goto birak;
	}
	r = register_inetaddr_notifier(&ip_bildirim);
	if (r) {
		unregister_netdev(ag);
		kthread_stop(gorev);
		goto birak;
	}
	pr_info("cedar: init oto=%d tara=%d gec=%u cfg=%d efuse=%d rc=0\n",
		oto, tara, gec, ayar.ssid[0] != 0, efuse_mac);
	rtnl_lock();
	if (oto && (ayar.ssid[0] || tara)) {
		WRITE_ONCE(acik, true);
		is_ver(IS_AYAR);
	}
	rtnl_unlock();
	return 0;
birak:
	pr_info("cedar: init oto=%d tara=%d gec=%u cfg=%d efuse=%d rc=%d\n",
		oto, tara, gec, ayar.ssid[0] != 0, efuse_mac, r);
	cedar_irq_release();
	free_netdev(ag);
	return r;
}
late_initcall_sync(ag_kur);

/* After a power-on, EN or brownout reset (codes 1 and 15) about one radio start in six came up with a transmitter
 * nobody heard, whatever its calibration said. A digital system reset always cured it, so do that once, first thing.
 * It reports code 3, which cannot loop. */
static int __init synap_temiz_acilis(void)
{
	u32 kod = readl((void __iomem *)0x3ff48034) & 63;

	if (kod == 1 || kod == 15) {
		pr_info("synap_ag: reset %u, restarting once for the radio\n", kod);
		writel(readl((void __iomem *)0x3ff48000) | BIT(31), (void __iomem *)0x3ff48000);
		for (;;)
			;
	}
	return 0;
}
early_initcall(synap_temiz_acilis);
