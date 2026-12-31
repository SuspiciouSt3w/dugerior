// SPDX-License-Identifier: GPL-2.0-only
/* ESP32 D0WD. The interrupt handler acknowledges the source and wakes the radio task. */
#include <linux/delay.h>
#include <linux/etherdevice.h>
#include <linux/hw_random.h>
#include <linux/interrupt.h>
#include <linux/irq.h>
#include <linux/irqdomain.h>
#include <linux/moduleparam.h>
#include <linux/of.h>
#include <linux/printk.h>
#include <linux/slab.h>
#include <asm/timex.h>
#include "synap_ag.h"
#include "cedar_linux.h"
#include "esp32.h"
#include "esp_timer.h"
#include "esp_random.h"

#if defined(CONFIG_MMU) || defined(CONFIG_SMP) || !defined(__XTENSA_WINDOWED_ABI__)
#error "need D0WD NOMMU UP windowed ABI"
#endif
#define CEDAR_GLUE
#pragma push_macro("current")
#undef current
#include "esp32_radio.h"
#include "station.h"
#include "join.h"
#include "dot11.h"
#include "cedar_link.h"
#include "tx_dma.h"
#include "cedar_phy.h"
#include "cedar_div.h"
#include "cedar_keys.h"
#include "cedar_reject.h"
#include "cedar_tx.h"
#pragma pop_macro("current")

static_assert(sizeof(mac_desc_t) == 12 && RX_POOL == 4 && TXQ_COUNT == 2);
static_assert(RX_BUFFER_SIZE >= RX_PREFIX + STA_MAX_TX);
enum { TX_BYTES = STA_MAX_TX + TX_TAILROOM };

struct radio_dma {
	rx_queue_t rx;
	tx_dma_t tx;
};
static_assert(sizeof(struct radio_dma) <= 2048 && sizeof(station_t) <= 2048);
static_assert(RX_BUFFER_SIZE <= 2048 && TX_BYTES <= 2048 && CAL_BYTES <= 2048);
static_assert(CEDAR_NUM_LEVELS == 6 && CEDAR_NUM_CLASSES == 17);

static struct radio_dma *radio;
static station_t *sta;
static tx_rates_t data_rates;
static sta_ethernet_t incoming;
static bool more_rx, initial_ack;
static struct net_device *net;
static struct {
	tx_frame_t frame;
	unsigned int epoch;
	unsigned long deadline;
	u16 eth_len;
	u8 attempt;
	bool initial_m4:1, critical:1;
} queue[2];
static_assert(TX_RETRY_LIMIT + 3 < 255 && STA_MAX_TX <= 65535);
static struct cedar_tx_stats tx_stats;
/* Previous ILP32 queue used five words per frame beyond tx_frame_t.
 * Include the optional GPIO deadline in the budget. */
static_assert(sizeof(queue) + sizeof(tx_stats) + sizeof(unsigned long) <=
	      2 * (sizeof(tx_frame_t) + 20));

void cedar_read_tx(struct cedar_tx_stats *out)
{
	out->rate = READ_ONCE(tx_stats.rate);
	out->retry = READ_ONCE(tx_stats.retry);
	out->deauth = READ_ONCE(tx_stats.deauth);
}

static struct {
	struct synap_ag_ayar input;
	char name[33];
	u8 pmk[32], channel;
	bool valid, partial;
} cache;

void cedar_forget(void)
{
	memzero_explicit(&cache, sizeof(cache));
}

static int irq_no, fault;
static u32 causes, irq_hits;
static bool powered, running, joined;
static unsigned long noise_due, scan_limit;
static unsigned int power_count;
static bool izin;
#undef MODULE_PARAM_PREFIX
#define MODULE_PARAM_PREFIX "synap_hw."
module_param(izin, bool, 0444);

struct diag_counts {
	u32 rx, bcn, rx_err, irq_cnt, irq_mask;
};

static struct {
	unsigned int attempt, ch_num, last_ch;
	u16 rejected[STA_MAX_CHANNEL+1];
	struct diag_counts ch, total;
	u32 eapol[6];
	const char *stage;
	int last_rssi;
	bool ch_active, found;
} diag;

bool cedar_diag_verbose(void)
{
	return diag.attempt <= 3;
}

#define diag_log(fmt, ...) do { \
	if (cedar_diag_verbose()) \
		pr_info("cedar: " fmt, ##__VA_ARGS__); \
} while (0)

void cedar_diag_set_stage(const char *stage)
{
	if (!diag.stage)
		diag.stage = stage;
}

static unsigned deaf;
static bool unheard;	/* a join frame of this attempt was never acknowledged */
void cedar_diag_attempt_begin(void)
{
	diag.attempt++;
	unheard = false;
	memset(diag.rejected, 0, sizeof(diag.rejected));
	diag.ch_num = 0;
	diag.last_ch = 0;
	memset(&diag.ch, 0, sizeof(diag.ch));
	memset(&diag.total, 0, sizeof(diag.total));
	memset(diag.eapol, 0, sizeof(diag.eapol));
	diag.stage = NULL;
	diag.last_rssi = 0;
	diag.ch_active = false;
	diag.found = false;
	diag_log("try=%u start\n", diag.attempt);
}

void cedar_diag_fail(const char *src, int err, int reason, unsigned int retry_s)
{
	const char *st = diag.stage ?: "unknown";

	if (diag.found && unheard)
		WRITE_ONCE(deaf, deaf + 1);
	if (cedar_diag_verbose()) {
		pr_info("cedar: %s err=%d stage=%s reason=%d retry=%us\n",
			src, err, st, reason, retry_s);
	} else {
		pr_info("cedar: try=%u fail src=%s stage=%s err=%d reason=%d retry=%us ch=%u rx=%u bcn=%u rxerr=%u irq=%u causes=0x%x\n",
			diag.attempt, src, st, err, reason, retry_s, diag.last_ch,
			diag.total.rx, diag.total.bcn, diag.total.rx_err,
			diag.total.irq_cnt, diag.total.irq_mask);
	}
}

void cedar_diag_carrier_up(void)
{
	WRITE_ONCE(deaf, 0);
	if (cedar_diag_verbose()) {
		pr_info("cedar: carrier up try=%u ch=%u\n", diag.attempt, diag.last_ch);
	} else {
		pr_info("cedar: try=%u up ch=%u rx=%u bcn=%u rxerr=%u irq=%u causes=0x%x\n",
			diag.attempt, diag.last_ch, diag.total.rx, diag.total.bcn,
			diag.total.rx_err, diag.total.irq_cnt, diag.total.irq_mask);
	}
}

void cedar_eapol_log(unsigned msg, bool ok)
{
	static const char *const names[] = { "", "m1", "m2", "m3", "m4", "g1", "g2" };

	if (msg < 1 || msg > 6)
		return;
	if (msg == 1) {
		diag.eapol[0]++;
		diag_log("eapol m1 n=%u\n", diag.eapol[0]);
	} else if (msg == 3 || msg == 5) {
		unsigned idx = msg == 3 ? 2 : 4;
		if (!ok) {
			diag.eapol[idx]++;
			diag_log("eapol %s rx n=%u\n", names[msg], diag.eapol[idx]);
		} else {
			diag_log("eapol %s ok\n", names[msg]);
		}
	} else {
		unsigned idx = msg == 2 ? 1 : msg == 4 ? 3 : 5;
		diag.eapol[idx]++;
		diag_log("eapol %s tx=%d n=%u\n", names[msg], ok, diag.eapol[idx]);
	}
}

static void diag_rx_count(const u8 *f, size_t n)
{
	diag.ch.rx++;
	diag.total.rx++;
	if (n >= 2 && f[0] == FC_BEACON) {
		diag.ch.bcn++;
		diag.total.bcn++;
	}
}

static void ch_flush(bool stop)
{
	if (diag.ch_active) {
		diag_log("ch=%u rx=%u bcn=%u rxerr=%u irq=%u causes=0x%x\n",
			 diag.ch_num, diag.ch.rx, diag.ch.bcn, diag.ch.rx_err,
			 diag.ch.irq_cnt, diag.ch.irq_mask);
	}
	memset(&diag.ch, 0, sizeof(diag.ch));
	if (stop)
		diag.ch_active = false;
}

static inline s64 now_ms(void) { return ktime_to_ms(ktime_get()); }

void *cedar_alloc(size_t n)
{
	return n <= 2048 ? kmalloc(n, GFP_KERNEL) : NULL;
}

void cedar_free(void *p)
{
	kfree_sensitive(p);
}

int os_get_random(u8 *dst, size_t n)
{
	return get_random_bytes_wait(dst, n);
}

static void seed(void)
{
	u32 pool[16];
	for (unsigned i=0; i<ARRAY_SIZE(pool); i++) {
		pool[i] = readl((void __iomem *)0x3ff75144);
		udelay(20);
	}
	add_hwgenerator_randomness(pool, sizeof(pool), 256, false);
	memzero_explicit(pool, sizeof(pool));
}

static void *dma_block(size_t n)
{
	void *p = kzalloc(n, GFP_KERNEL);
	unsigned long a = (unsigned long)p;
	if (!IS_ALIGNED(a, 4) || a < 0x3ffae000UL || a >= 0x40000000UL ||
	    n > 0x40000000UL - a) {
		kfree(p);
		return NULL;
	}
	return p;
}

static u32 reg(u32 addr)
{
	return readl((void __iomem *)(unsigned long)addr);
}

static DEFINE_RAW_SPINLOCK(reg_lock);
static void bits(u32 addr, u32 clear, u32 set)
{
	unsigned long flags;
	raw_spin_lock_irqsave(&reg_lock, flags);
	writel((reg(addr) & ~clear) | set, (void __iomem *)(unsigned long)addr);
	raw_spin_unlock_irqrestore(&reg_lock, flags);
}

static unsigned int identity(void)
{
	u32 v = reg(0x3ff4804c);
	return (v & ~255u) == 0x53594d00 ? v & 1 : 0;
}

int synap_kimlik_ilerlet(void)
{
	unsigned int next = identity() ^ 1;
	writel(0x53594d00 | next, (void __iomem *)0x3ff4804c);
	return next;
}

int synap_read_mac(u8 *mac, unsigned int tur)
{
	u8 (*crc8)(const u8 *, u32) = (void *)0x4005d144;
	u32 hi = reg(EFUSE_HI), lo = reg(EFUSE_LO);
	if (tur || !mac)
		return -EINVAL;
	mac[0] = hi >> 8;
	mac[1] = hi;
	for (int i=0; i<4; i++)
		mac[2+i] = lo >> (24-8*i);
	if (crc8(mac, 6) != ((hi >> 16) & 255) &&
	    !((hi & 65535) == 0x18fe && lo >= 0x346a85c7 && lo <= 0x346a85f8))
		return -EINVAL;
	if (identity()) {
		mac[0] |= 2;
		mac[4]++;
	}
	return 0;
}

/* Normal Linux interrupt like kesme_geldi. Mask the source until the task runs. */
static irqreturn_t notrace cedar_irq(int irq, void *arg)
{
	u32 status = WMAC_REG(ESP32_WMAC, WMAC_IRQ_STATUS);
	if (!status)
		return IRQ_NONE;
	WMAC_REG(ESP32_WMAC, WMAC_IRQ_ENABLE) = 0;
	WMAC_REG(ESP32_WMAC, WMAC_IRQ_CLEAR) = status;
	WRITE_ONCE(causes, READ_ONCE(causes) | status);
	WRITE_ONCE(irq_hits, READ_ONCE(irq_hits) + 1);
	cedar_wake();
	return IRQ_HANDLED;
}

bool cedar_pending(void)
{
	return more_rx || READ_ONCE(causes) != 0;
}

int __init cedar_irq_init(void)
{
	struct device_node *node;
	struct irq_domain *domain;
	struct irq_fwspec spec = { .param_count = 2, .param = { WIFI_SOURCE, CPU_LINE } };
	const char *step = "ok";
	int r = 0;
	if (!izin) {
		step = "disabled";
		goto out;
	}
	node = of_find_compatible_node(NULL, NULL, "esp,esp32-intc");
	if (!node) {
		step = "intc_node";
		r = -ENODEV;
		goto out;
	}
	domain = irq_find_host(node);
	of_node_put(node);
	if (!domain) {
		step = "intc_host";
		r = -ENODEV;
		goto out;
	}
	if (irq_find_mapping(NULL, CPU_LINE) || irq_find_mapping(domain, CPU_LINE)) {
		step = "line_busy";
		r = -EBUSY;
		goto out;
	}
	spec.fwnode = domain->fwnode;
	r = irq_domain_alloc_irqs(domain, 1, NUMA_NO_NODE, &spec);
	if (r <= 0) {
		step = "alloc";
		r = r ?: -EINVAL;
		goto out;
	}
	irq_no = r;
	r = -EINVAL;
	if (irq_find_mapping(NULL, CPU_LINE) == irq_no) {
		irq_set_status_flags(irq_no, IRQ_DISABLE_UNLAZY);
		r = request_irq(irq_no, cedar_irq, IRQF_NO_AUTOEN, "cedar", &irq_no);
		if (r)
			step = "request";
	} else {
		step = "map";
	}
	if (r) {
		irq_domain_free_irqs(irq_no, 1);
		irq_no = 0;
	}
out:
	pr_info("cedar: irq izin=%d src=%d line=%d irq=%d step=%s rc=%d\n",
		izin, WIFI_SOURCE, CPU_LINE, irq_no, step, r);
	return r;
}

void cedar_irq_release(void)
{
	if (irq_no) {
		free_irq(irq_no, &irq_no);
		irq_domain_free_irqs(irq_no, 1);
		irq_no = 0;
	}
}

bool esp32_radio_wait(unsigned offset, u32 mask, u32 expected)
{
	s64 until = esp_timer_get_time()+10000;
	do {
		if ((WMAC_REG(ESP32_WMAC, offset) & mask) == expected)
			return true;
		udelay(2);
	} while (esp_timer_get_time() < until);
	return false;
}

bool esp32_radio_pause(void)
{
	WMAC_REG(ESP32_WMAC, WMAC_CONTROL) |= WMAC_QUIESCE;
	udelay(32);
	return esp32_radio_wait(WMAC_CONTROL, WMAC_BUSY, 0);
}

void esp32_radio_resume(void)
{
	WMAC_REG(ESP32_WMAC, WMAC_CONTROL) &= ~WMAC_QUIESCE;
}

static void reset_mac(void)
{
	bits(RESET_REG, 0, RESET_MAC);
	bits(RESET_REG, RESET_MAC, 0);
	coex_bt_high_prio();
}

static void power_down(void)
{
	if (!powered)
		return;
	phy_wifi_enable_set(0);
	phy_close_rf();
	bits(CLOCK_REG, CLOCK_COMMON | CLOCK_WLAN, 0);
	powered = false;
}

/* Some power-ons leave the transmitter too weak: beacons arrive, but our join frames go unacknowledged after every retry.
 * Six of 40 measured boots. Another full calibration never cured it, a chip reset always did. Count such attempts for user space. */
unsigned cedar_deaf(void) { return READ_ONCE(deaf); }

/* cedarphy init_data fields with automatic crystal selection and a 15 dBm ceiling. */
static int power_up(void)
{
	u8 board[CEDAR_INIT_DATA_LEN] __aligned(4) = {
		[0] = 3, [1] = 3, [32] = -4, -4, -2, [35 ... 37] = -16,
		[44] = 60, 58, 56, 54, 52, 50, [50] = 0, 1, 1, 2, 2, 3, 4, 5
	};
	static bool initialized;
	u8 *cal = initialized ? NULL : kzalloc(CAL_BYTES, GFP_KERNEL);
	u32 clk, rdy;
	int phy_rc;
	bool first_init = !initialized, ready;

	if (!initialized && !cal) {
		cedar_diag_set_stage("pwr_cal");
		diag_log("pwr stage=cal rc=%d\n", -ENOMEM);
		return -ENOMEM;
	}
#ifdef SYNAP_ROM_MHZ
	WRITE_ONCE(*(u32 *)SYNAP_ROM_MHZ, ccount_freq / 1000000);
#endif
	bits(CLOCK_REG, 0x30c06, CLOCK_RNG);
	bits(POWER_REG, BIT(17), 0);
	udelay(10);
	bits(CLOCK_REG, 0, CLOCK_COMMON);
	bits(RESET_REG, 0, 0x21d);
	bits(RESET_REG, 0x21d, 0);
	bits(ISO_REG, BIT(28), 0);
	bits(CLOCK_REG, 0, CLOCK_WLAN | CLOCK_RF);
	bits(RESET_REG, RESET_RF, 0);
	clk = reg(CLOCK_REG);
	if ((clk & 0x8f8f) != 0x8f8f) {
		kfree(cal);
		bits(CLOCK_REG, CLOCK_COMMON | CLOCK_WLAN | CLOCK_RF, 0);
		cedar_diag_set_stage("pwr_clk");
		diag_log("pwr stage=clk val=0x%x rc=%d\n", clk, -EIO);
		return -EIO;
	}
	diag_log("pwr stage=clk val=0x%x rc=0\n", clk);
	if (first_init) {
		phy_init_param_set(1);
		phy_rc = register_chipv7_phy(board, cal, 2);
		initialized = true;
	} else {
		/* cedar_init.c skips calibration data on reentry. */
		phy_rc = register_chipv7_phy(NULL, NULL, 0);
	}
#ifdef SYNAP_OLCUM
	if (cal && first_init) {	/* OLCUM: calibration results, synthesiser records then saved block and RX DC */
		for (int i = 12; i < 180; i += 56) pr_info("KAL %d %*phN\n", i, 56, cal + i);
		for (int i = 1036; i < 1388; i += 44) pr_info("KAL %d %*phN\n", i, 44, cal + i);
	}
#endif
	kfree_sensitive(cal);
	diag_log("pwr stage=phy init=%d rc=%d\n", first_init, phy_rc);
	coex_bt_high_prio();
	bits(CLOCK_REG, CLOCK_RF, 0);
	bits(RESET_REG, 0, RESET_RF);
	phy_wifi_enable_set(1);
	powered = true;
	reset_mac();
	WMAC_REG(ESP32_WMAC, WMAC_IRQ_ENABLE) = 0;
	WMAC_REG(ESP32_WMAC, WMAC_RX_CONTROL) &= ~WMAC_RX_ENABLE;
	esp32_radio_resume();
	WMAC_REG(ESP32_WMAC, WMAC_READY) |= 2;
	ready = esp32_radio_wait(WMAC_READY, 1, 1);
	rdy = WMAC_REG(ESP32_WMAC, WMAC_READY);
	diag_log("pwr stage=mac_rdy val=0x%x bit=%u rc=%d\n",
		 rdy, rdy & 1u, ready ? 0 : -ETIMEDOUT);
	if (!ready) {
		cedar_diag_set_stage("pwr_mac_rdy");
		return -ETIMEDOUT;
	}
	wmac_configure(ESP32_WMAC);
	phy_disable_low_rate();
	seed();
	diag_log("pwr stage=wmac rc=0\n");
	return 0;
}

#ifdef SYNAP_OLCUM
/* OLCUM: every radio register once per boot, at the moment the network is found */
u8 cedar_hal_i2c_read(u8 block, u8 host, u8 reg);
static void dokum(void)
{
	static const u32 r[][2] = { { 0x3ff45000, 64 }, { 0x3ff46000, 64 }, { 0x3ff4e000, 128 }, { 0x3ff5c000, 64 },
		{ 0x3ff5c400, 64 }, { 0x3ff5c800, 64 }, { 0x3ff5cc00, 128 }, { 0x3ff5d000, 64 }, { 0x3ff48000, 56 },
		{ 0x3ff66000, 8 }, { 0x3ff000c0, 8 }, { 0x3ff5a000, 24 } };
	static const u8 b[][2] = { { 0x62, 1 }, { 0x63, 0 }, { 0x64, 0 }, { 0x66, 4 }, { 0x67, 1 }, { 0x68, 3 }, { 0x6a, 2 }, { 0x6b, 2 } };
	static bool oldu;

	if (oldu)
		return;
	oldu = true;
	for (int i = 0; i < ARRAY_SIZE(b); i++) {
		u8 v[16];

		for (int k = 0; k < 16; k++)
			v[k] = cedar_hal_i2c_read(b[i][0], b[i][1], k);
		pr_info("I2C %x %*phN\n", b[i][0], 16, v);
	}
	for (int i = 0; i < ARRAY_SIZE(r); i++)
		for (u32 a = r[i][0]; a < r[i][0] + 4 * r[i][1]; a += 32) {
			u32 v[8];

			for (int k = 0; k < 8; k++)
				v[k] = reg(a + 4 * k);
			pr_info("YAZ %x %*phN\n", a, 32, v);
		}
}
#else
static void dokum(void) { }
#endif

static int tune(unsigned channel)
{
	int rc = 0;

	ch_flush(true);
	if (!channel || channel > 13 || !esp32_radio_pause()) {
		esp32_radio_resume();
		rc = -ETIMEDOUT;
	} else {
		chip_v7_set_chan_nomac(channel, 0);
		disable_wifi_agc();
		esp32_radio_resume();
		enable_wifi_agc();
		diag.ch_num = channel;
		diag.last_ch = channel;
		diag.ch_active = true;
	}
	diag_log("tune ch=%u rc=%d\n", channel, rc);
	return rc;
}

static bool launch(unsigned q)
{
	tx_frame_t *f = &queue[q].frame;
	unsigned attempt = queue[q].attempt;

	f->rate = cedar_basic(q == TXQ_CTRL, queue[q].critical, attempt) ?
		sta->rate : tx_attempt_rate(data_rates, attempt, f->len);
	if (f->rate >= TX_HT)
		return false;
	/* Retransmit this MPDU only. Preserve sequence and CCMP PN. */
	cedar_mark_retry(f->payload, attempt);
	queue[q].deadline = jiffies + HZ;
	if (!tx_dma_start(ESP32_WMAC, &radio->tx, q, f,
			  &sta->ht, attempt, esp_random()))
		return false;
	if (q == TXQ_DATA) {
		WRITE_ONCE(tx_stats.rate, f->rate);
		if (attempt)
			WRITE_ONCE(tx_stats.retry, tx_stats.retry + 1);
	}
	return true;
}

static bool submit(unsigned q, size_t n)
{
	if (n < 2 || n > STA_MAX_TX || sta_tx_paused(sta, now_ms()))
		return false;
	const u8 *f = queue[q].frame.payload;
	queue[q].initial_m4 = q == TXQ_CTRL && n >= 39 && tx_clear_key_reply(f, n) &&
			      f[37] == 3 && f[38] == 10;
	queue[q].frame.len = n;
	queue[q].attempt = 0;
	queue[q].epoch = sta->tx_epoch;
	return launch(q);
}

static void finish(void);

static bool protocol(const u8 *frame, size_t n)
{
	finish();
	if (fault || radio->tx.busy[TXQ_CTRL] || n < 2 || n > STA_MAX_TX ||
	    ((frame[1] & PROTECTED) && radio->tx.busy[TXQ_DATA]))
		return false;
	memcpy(queue[TXQ_CTRL].frame.payload, frame, n);
	return submit(TXQ_CTRL, n);
}

static void finish(void)
{
	tx_events_t events = tx_dma_events(ESP32_WMAC);
	if (events.done && ++power_count == 5) {
		static int logged;
		int v[10];

		/* Measure and follow the synthesiser, but never change the gain. On this board the detector reads
		 * 17.5-18 dBm whatever the gain is, so the loop lowered the power without end (11 dB in two minutes)
		 * until the access point stopped hearing us. The calibrated 15 dBm from power_up stays. */
		tx_pwctrl_background(0, 0);
		power_count = 0;
		cedar_track(v);
		if (abs(v[0] - logged) >= 4) {
			logged = v[0];
			pr_info("cedar: power corr=%d meas=%d err=%d n=%d b=%d g=%d pa=%x back=%d att=%d vdd=%d\n",
				v[0], v[1], v[2], v[3], v[4], v[5], v[6], v[7], v[8], v[9]);
		}
	}
	for (int q=0; q<2; q++) {
		tx_completion_t c;
		if (!tx_dma_finish(ESP32_WMAC, &radio->tx, q, events, &c)) {
			if (radio->tx.busy[q] && time_after_eq(jiffies, queue[q].deadline)) {
				cedar_diag_set_stage(q == TXQ_CTRL ? "tx_ctrl_tmo" : "tx_data_tmo");
				fault = -ETIMEDOUT;
			}
			continue;
		}
		tx_result_t result = tx_result(c.pmd, c.collision || c.timeout,
					       queue[q].attempt,
					       cedar_limit(TX_RETRY_LIMIT, queue[q].frame.payload[0]),
					       queue[q].epoch, sta->tx_epoch);
		if (result == TX_RETRY && !sta_tx_paused(sta, now_ms())) {
			queue[q].attempt++;
			if (launch(q))
				continue;
		}
		if (q == TXQ_CTRL) {
			u8 fc = queue[q].frame.len >= 24 ? queue[q].frame.payload[0] : 0xff;
			if ((fc == 0xb0 || fc == 0x00 || fc == 0x20) && result != TX_ACKED)
				unheard = true;
			if (fc == 0xb0)
				diag_log("auth tx_done ack=%d tries=%u\n",
					 result == TX_ACKED, queue[q].attempt + 1);
			else if (fc == 0x00 || fc == 0x20)
				diag_log("assoc tx_done ack=%d tries=%u\n",
					 result == TX_ACKED, queue[q].attempt + 1);
			else if (queue[q].initial_m4)
				diag_log("eapol m4 ack=%d tries=%u\n",
					 result == TX_ACKED, queue[q].attempt + 1);
			if (queue[q].initial_m4 && result == TX_ACKED)
				initial_ack = true;
			cedar_rekey_complete(sta->security, result == TX_ACKED);
		}
		if (q == TXQ_DATA) {
			if (result == TX_ACKED) {
				net->stats.tx_packets++;
				net->stats.tx_bytes += queue[q].eth_len;
			} else {
				net->stats.tx_dropped++;
			}
		}
	}
}

bool cedar_can_send(void)
{
	return running && joined && initial_ack && !cedar_rekey_pending(sta->security) &&
	       !radio->tx.busy[TXQ_DATA] && !radio->tx.busy[TXQ_CTRL] &&
	       !sta_tx_paused(sta, now_ms());
}

int cedar_send(struct sk_buff *skb)
{
	if (!cedar_can_send() || skb_linearize(skb))
		return -EBUSY;
	queue[TXQ_DATA].critical = cedar_critical(skb->data, skb->len);
	queue[TXQ_DATA].eth_len = skb->len;
	size_t n = sta_encapsulate(sta, skb->data, skb->len,
				   queue[TXQ_DATA].frame.payload);
	return submit(TXQ_DATA, n) ? 0 : -EIO;
}

static void event(sta_event_t ev)
{
	station_t *s = sta;
	switch (ev) {
	case STA_TUNE:
		wmac_filter(ESP32_WMAC, s->mac, NULL);
		fault = tune(s->channel);
		if (fault)
			cedar_diag_set_stage("tune");
		else
			sta_probe(s, now_ms());
		break;
	case STA_SWITCH_CHANNEL:
		if (!radio->tx.busy[0] && !radio->tx.busy[1]) {
			bool tuned = tune(s->csa.target) == 0;
			diag_log("csa ch=%u ok=%d\n", s->csa.target, tuned);
			event(sta_switched(s, tuned, now_ms()));
			data_rates = tx_select_rates(s->supported_rates, s->rate);
		}
		break;
	case STA_FOUND:
		ch_flush(false);
		diag.ch_num = s->channel;
		diag.last_ch = s->channel;
		diag.ch_active = true;
		diag.found = true;
		diag_log("found ch=%u rssi=%d\n", s->channel, diag.last_rssi);
		dokum();
		wmac_filter(ESP32_WMAC, s->mac, s->bssid);
		break;
	case STA_SEND_REQUEST:
		if (!radio->tx.busy[TXQ_CTRL]) {
			size_t n = sta_request(s, queue[TXQ_CTRL].frame.payload);
			bool ok = submit(TXQ_CTRL, n);
			if (n >= 24) {
				u8 fc = queue[TXQ_CTRL].frame.payload[0];
				if (fc == 0xb0)
					diag_log("auth tx ok=%d\n", ok);
				else if (fc == 0x00 || fc == 0x20)
					diag_log("assoc tx ok=%d\n", ok);
			}
		}
		break;
	case STA_CONNECTED:
		data_rates = tx_select_rates(s->supported_rates, s->rate);
		joined = personal_ready(s->security) && wmac_has_pairwise_key(ESP32_WMAC);
		diag.last_ch = s->channel;
		diag_log("connected ch=%u ok=%d\n", s->channel, joined);
		if (!joined) {
			cedar_diag_set_stage("conn_nokey");
			fault = -EKEYREJECTED;
		} else {
			cache.channel = s->channel;
		}
		break;
	case STA_KEY_FAILED:
		cedar_diag_set_stage("key_fail");
		fault = -EKEYREJECTED;
		break;
	case STA_DISCONNECTED:
		cedar_diag_set_stage("disconn");
		fault = -ENOLINK;
		break;
	case STA_REJECTED:
		cedar_diag_set_stage("rejected");
		fault = -ENOLINK;
		break;
	case STA_NO_RESPONSE:
		cedar_diag_set_stage("no_resp");
		fault = -ENOLINK;
		break;
	case STA_RETRY_JOIN:
		cedar_diag_set_stage("retry_join");
		fault = -ENOLINK;
		break;
	default:
		break;
	}
}

static void deliver(sta_ethernet_t eth)
{
	if (joined && !fault && !incoming.bytes)
		incoming = eth;
	else
		cedar_free(eth.bytes);
}

static void log_mgmt_rx(const u8 *f, size_t n)
{
	u8 fc;

	if (!diag.found || n < 26 || (f[1] & PROTECTED))
		return;
	fc = f[0];
	if (memcmp(f + 10, sta->bssid, 6))
		return;
	if (memcmp(f + 4, sta->mac, 6) &&
	    !((fc == 0xa0 || fc == 0xc0) && is_broadcast_ether_addr(f + 4)))
		return;
	if (fc == 0xb0 && n >= 30) {
		unsigned int seq = f[26] | ((unsigned int)f[27] << 8);
		unsigned int status = f[28] | ((unsigned int)f[29] << 8);
		diag_log("auth rx seq=%u status=%u\n", seq, status);
	} else if ((fc == 0x10 || fc == 0x30) && n >= 30) {
		unsigned int status = f[26] | ((unsigned int)f[27] << 8);
		diag_log("assoc rx status=%u\n", status);
	} else if (fc == 0xa0 || fc == 0xc0) {
		unsigned int reason = f[24] | ((unsigned int)f[25] << 8);
		if (fc == 0xc0)
			WRITE_ONCE(tx_stats.deauth, reason);
		diag_log("%s rx reason=%u\n", fc == 0xa0 ? "disassoc" : "deauth", reason);
	}
}

static void rejected(const u8 *f, size_t len, const char *part, enum cedar_rule early)
{
	static const char *const label[] = {
		[BAD_ELEMENT] = "malformed_element", [NO_RSN] = "no_rsn",
		[BAD_VERSION] = "rsn_version", [GROUP_CIPHER] = "group_cipher",
		[PAIR_CIPHER] = "pairwise_cipher", [KEY_MGMT] = "key_management",
		[RSN_CAPS] = "rsn_caps", [HIDDEN_NAME] = "hidden_name",
		[NO_PRIVACY] = "no_privacy", [BAD_HEADER] = "header",
		[BSS_CAPS] = "bss_caps", [WRONG_CHANNEL] = "channel",
		[WEAKER] = "weaker_or_equal", [BAD_FRAME] = "frame", [NO_NAME] = "no_name"
	};
	unsigned ch = sta->channel;
	join_offer_t offer;
	bool parsed;
	enum cedar_rule rule;

	if (!cedar_diag_verbose() || !ch || ch > STA_MAX_CHANNEL || !len || f[0] != FC_BEACON)
		return;
	parsed = !early && len >= 40 && join_announcement(sta, f, len-4, &offer);
	rule = beacon_rule(f, len, part, sta->ssid, sta->ssid_len, ch, sta->mac,
			   parsed ? &offer : NULL, early);
	if (first_reject(&diag.rejected[ch], diag.attempt, rule))
		pr_info("cedar: ch=%u reject=%s\n", ch, label[rule]);
}

static void receive(rx_phy_t info, const u8 *f, size_t n, size_t stripped)
{
	diag_rx_count(f, n);
	if (!fault && !info.aggregate) {
		diag.last_rssi = info.rssi;
		log_mgmt_rx(f, n);
		/* Handle a pending M4 result before the first packet under the new key. */
		if (cedar_rekey_pending(sta->security))
			finish();
		if (!fault) {
			bool scanning = sta->phase == STA_SCANNING;
			sta_event_t ev = sta_receive_hw(sta, f, n, now_ms(), stripped, info);
			if (scanning && ev != STA_FOUND)
				rejected(f, n, NULL, stripped ? BAD_FRAME : CEDAR_OK);
			event(ev);
		}
	}
}

static void drain(rx_member_t member)
{
	more_rx = false;
	for (int i=0; i<RX_POOL && !fault; i++) {
		u8 *buf;
		size_t n;
		unsigned int count = rx_collect(&radio->rx, &buf, &n);
		if (!count) {
			if (esp32_radio_check_stall(&radio->rx)) {
				diag.ch.rx_err++;
				diag.total.rx_err++;
				cedar_diag_set_stage("rx_stall");
				fault = -EIO;
			}
			return;
		}
		if (!buf || !rx_unpack(buf, n, member)) {
			net->stats.rx_dropped++;
			diag.ch.rx_err++;
			diag.total.rx_err++;
		}
		if (esp32_radio_recycle(&radio->rx, count)) {
			diag.ch.rx_err++;
			diag.total.rx_err++;
			cedar_diag_set_stage("rx_recycle");
			fault = -EIO;
		}
		if (incoming.bytes)
			break;
	}
	more_rx = !fault;
}

static void irq_work_poll(void)
{
	unsigned long flags;
	u32 irq, hits;
	local_irq_save(flags);
	irq = causes;
	hits = irq_hits;
	causes = 0;
	irq_hits = 0;
	if (irq) {
		u32 latched = WMAC_REG(ESP32_WMAC, WMAC_IRQ_STATUS);
		WMAC_REG(ESP32_WMAC, WMAC_IRQ_CLEAR) = latched;
		irq |= latched;
		WMAC_REG(ESP32_WMAC, WMAC_IRQ_ENABLE) = WMAC_IRQ_MASK;
	}
	local_irq_restore(flags);
	diag.ch.irq_cnt += hits;
	diag.ch.irq_mask |= irq;
	diag.total.irq_cnt += hits;
	diag.total.irq_mask |= irq;
	if (irq & WMAC_IRQ_BB_WATCHDOG)
		bb_wdt_timeout_clear();
	if (irq & WMAC_IRQ_DMA_FAULT) {
		net->stats.rx_fifo_errors++;
		diag.ch.rx_err++;
		diag.total.rx_err++;
	}
}

int cedar_poll(int *reason)
{
	if (!running) {
		cedar_diag_set_stage("not_running");
		return -ENETDOWN;
	}
	irq_work_poll();
	if (!initial_ack && time_after_eq(jiffies, scan_limit)) {
		cedar_diag_set_stage(joined ? "m4_ack_tmo" :
				     sta->phase == STA_AUTHENTICATING ? "auth_tmo" :
				     sta->phase == STA_ASSOCIATING ? "assoc_tmo" :
				     sta->phase == STA_ASSOCIATED ? "eapol_tmo" : "scan_tmo");
		fault = -ETIMEDOUT;
	}
	if (joined && !wmac_has_pairwise_key(ESP32_WMAC)) {
		cedar_diag_set_stage("key_lost");
		fault = -EKEYREJECTED;
	}
	if (!fault)
		finish();
	drain(receive);
	/* Keep the first attempt available if the control slot is busy. */
	if (!fault && !(radio->tx.busy[TXQ_CTRL] &&
	    (sta->phase == STA_AUTHENTICATING || sta->phase == STA_ASSOCIATING)))
		event(sta_tick(sta, now_ms()));
	if (!fault && time_after_eq(jiffies, noise_due)) {
		noise_check_loop(1, 1);
		noise_due = jiffies + HZ;
	}
	if (fault && !joined)
		cache.channel = 0;
	if (fault)
		*reason = sta->reason ?: (fault == -EKEYREJECTED ? 15 : 0);
	/* Delay carrier until initial M4 attempts finish. */
	if (incoming.bytes) {
		if (!fault && !cedar_cancelled())
			cedar_deliver(incoming.bytes, incoming.len);
		else
			cedar_free(incoming.bytes);
		incoming = (sta_ethernet_t){};
	}
	return fault ?: (int)(joined && initial_ack && !radio->tx.busy[TXQ_CTRL]);
}

/* Allow 20 ms for a single leave request. Keep memory until DMA finishes. */
static void leave_ap(void)
{
	s64 end = esp_timer_get_time() + 20000;
	u8 *f = queue[TXQ_CTRL].frame.payload;
	bool sent = false;

	if (!joined || sta->phase != STA_ASSOCIATED || sta_tx_paused(sta, now_ms()))
		return;
	sta->tx_epoch++;
	do {
		finish();
		if (!radio->tx.busy[TXQ_CTRL] && !radio->tx.busy[TXQ_DATA]) {
			if (sent)
				return;
			u8 *body = dot11_start(sta, f, FC_DISASSOC, 0, sta->bssid);
			put16(body, 8);
			if (!submit(TXQ_CTRL, dot11_end(f, body + 2)))
				return;
			sent = true;
			sta->tx_epoch++; /* Single transmission. */
		}
		udelay(10);
	} while (esp_timer_get_time() < end);
}

static void rx_off(void)
{
	WMAC_REG(ESP32_WMAC, WMAC_IRQ_ENABLE) = 0;
	bb_wdt_int_enable(0);
	disable_irq(irq_no);
	WMAC_REG(ESP32_WMAC, WMAC_RX_CONTROL) &= ~WMAC_RX_ENABLE;
	if (!esp32_radio_pause()) {
		cedar_diag_set_stage("rxoff_pause");
		fault = -ETIMEDOUT;
	}
	WMAC_REG(ESP32_WMAC, WMAC_RX_BASE) = 0;
	WMAC_REG(ESP32_WMAC, WMAC_IRQ_CLEAR) = ~0u;
	diag.ch.irq_cnt += irq_hits;
	diag.ch.irq_mask |= causes;
	diag.total.irq_cnt += irq_hits;
	diag.total.irq_mask |= causes;
	causes = 0;
	irq_hits = 0;
	ch_flush(true);
	more_rx = running = false;
}

static void rx_on(void)
{
	rx_queue_init(&radio->rx);
	dma_wmb();
	WMAC_REG(ESP32_WMAC, WMAC_RX_BASE) = (uintptr_t)radio->rx.head;
	wmac_filter(ESP32_WMAC, net->dev_addr, NULL);
	WMAC_REG(ESP32_WMAC, WMAC_IRQ_CLEAR) = ~0u;
	causes = 0;
	irq_hits = 0;
	enable_irq(irq_no);
	running = true;
	WMAC_REG(ESP32_WMAC, WMAC_IRQ_ENABLE) = WMAC_IRQ_MASK;
	bb_wdt_int_enable(1);
	esp32_radio_resume();
	WMAC_REG(ESP32_WMAC, WMAC_RX_CONTROL) |= WMAC_RX_ENABLE;
}

void cedar_stop(void)
{
	if (running) {
		leave_ap();
		rx_off();
		if (radio->tx.busy[TXQ_DATA])
			net->stats.tx_dropped++;
	}
	if (powered)
		reset_mac();
	if (sta && sta->security)
		sta_deinit(sta);
	power_down();
	for (int q=0; q<2; q++)
		kfree_sensitive(queue[q].frame.payload);
	memset(queue, 0, sizeof(queue));
	if (radio)
		for (int i=0; i<RX_POOL; i++)
			kfree_sensitive(radio->rx.data[i]);
	kfree_sensitive(sta);
	sta = NULL;
	kfree_sensitive(radio);
	radio = NULL;
	joined = initial_ack = false;
}

static struct {
	const char *part;
	char name[33];
	int rssi, channel;
} scan;

static void match(rx_phy_t info, const u8 *f, size_t len, size_t stripped)
{
	join_offer_t offer;
	diag_rx_count(f, len);
	if (len < 40 || f[0] != FC_BEACON || stripped || info.aggregate || info.rssi <= scan.rssi ||
	    !join_announcement(sta, f, len-4, &offer) || !offer.privacy ||
	    !cedar_rsn_rank(&offer.security) || memchr(offer.name+2, 0, offer.name[1])) {
		rejected(f, len, scan.part, stripped || info.aggregate ? BAD_FRAME :
			 info.rssi <= scan.rssi ? WEAKER : CEDAR_OK);
		return;
	}
	if (!offer.name[1])
		rejected(f, len, scan.part, CEDAR_OK);
	size_t n = strlen(scan.part);
	for (size_t i=0; i+n<=offer.name[1]; i++) {
		if (!strncasecmp((const char *)offer.name+2+i, scan.part, n)) {
			memcpy(scan.name, offer.name+2, offer.name[1]);
			scan.name[offer.name[1]] = 0;
			scan.rssi = info.rssi;
			scan.channel = sta->channel;
			return;
		}
	}
}

/* Legacy SAG1 records can contain partial names. */
static int find_name(struct synap_ag_ayar *cfg)
{
	scan.part = cfg->ssid;
	scan.rssi = -256;
	scan.name[0] = 0;
	for (int ch=1; ch<=STA_MAX_CHANNEL; ch++) {
		sta->channel = ch;
		if (tune(ch)) {
			cedar_diag_set_stage("scan_tune");
			return -ETIMEDOUT;
		}
		unsigned long until = jiffies + msecs_to_jiffies(STA_PASSIVE_DWELL_MS);
		do {
			cedar_wait_scan();
			if (cedar_cancelled()) {
				ch_flush(true);
				cedar_diag_set_stage("scan_cancel");
				return -ECANCELED;
			}
			irq_work_poll();
			drain(match);
			if (fault) {
				ch_flush(true);
				return fault;
			}
		} while (time_before(jiffies, until));
		ch_flush(true);
	}
	if (!scan.name[0]) {
		diag_log("match=0\n");
		cedar_diag_set_stage("scan_nomatch");
		return -ENOENT;
	}
	diag_log("match=1 ch=%d rssi=%d\n", scan.channel, scan.rssi);
	strscpy(cfg->ssid, scan.name, sizeof(cfg->ssid));
	return 0;
}

static int make_pmk(const struct synap_ag_ayar *cfg, u8 pmk[32])
{
	if (strlen(cfg->sifre) == 64)
		return hex2bin(pmk, cfg->sifre, 32) ? -EINVAL : 0;
	return pbkdf2_sha1(cfg->sifre, (const u8 *)cfg->ssid, strlen(cfg->ssid),
			   4096, pmk, 32) ? -EIO : 0;
}

static int prepare_key(struct synap_ag_ayar *cfg, bool partial, bool match_input)
{
	int err;

	if (partial && !cache.channel) {
		memcpy(sta->mac, net->dev_addr, 6);
		rx_on();
		err = find_name(cfg);
		scan.part = NULL;
		rx_off();
		if (err || fault) {
			cedar_diag_set_stage("scan");
			return err ?: fault;
		}
		cache.channel = scan.channel;
	} else if (partial) {
		diag_log("match=cached ch=%u\n", cache.channel);
		strscpy(cfg->ssid, cache.name, sizeof(cfg->ssid));
	}
	if (match_input && !strcmp(cache.name, cfg->ssid))
		return 0;
	/* Both paths disable RX and interrupts. The task has sole ownership. */
	memzero_explicit(cache.pmk, sizeof(cache.pmk));
	cache.valid = false;
	err = make_pmk(cfg, cache.pmk);
	if (err) {
		cedar_diag_set_stage("pmk");
		cedar_forget();
		return err;
	}
	strscpy(cache.name, cfg->ssid, sizeof(cache.name));
	cache.valid = true;
	return 0;
}

int cedar_start(struct net_device *dev, struct synap_ag_ayar *cfg, bool partial)
{
	int err = -ENOMEM;
	size_t n = strlen(cfg->sifre);
	bool hit = cache.valid && cache.partial == partial &&
		   !strcmp(cache.input.ssid, cfg->ssid) && !strcmp(cache.input.sifre, cfg->sifre);

	if (!hit)
		cedar_forget();
	if (!izin || !irq_no) {
		cedar_diag_set_stage(!izin ? "izin" : "irq");
		return -EPERM;
	}
	if (n < 8 || n > 64 || !cfg->ssid[0]) {
		cedar_diag_set_stage("cfg");
		return -EINVAL;
	}
	net = dev;
	fault = 0;
	radio = dma_block(sizeof(*radio));
	sta = kzalloc(sizeof(*sta), GFP_KERNEL);
	if (!radio || !sta) {
		cedar_diag_set_stage("alloc_dev");
		goto out;
	}
	for (int i=0; i<RX_POOL; i++) {
		radio->rx.data[i] = dma_block(RX_BUFFER_SIZE);
		if (!radio->rx.data[i]) {
			cedar_diag_set_stage("alloc_rx");
			goto out;
		}
	}
	for (int q=0; q<2; q++) {
		queue[q].frame.payload = dma_block(TX_BYTES);
		if (!queue[q].frame.payload) {
			cedar_diag_set_stage("alloc_tx");
			goto out;
		}
	}
	err = power_up();
	if (err)
		goto out;
	if (!hit) {
		cache.input = *cfg;
		cache.partial = partial;
	}
	err = prepare_key(cfg, partial, hit);
	if (err)
		goto out;
	err = -ECANCELED;
	if (cedar_cancelled()) {
		cedar_diag_set_stage("cancel");
		goto out;
	}
	err = -EINVAL;
	if (!sta_init(sta, dev->dev_addr, cfg->ssid, cache.channel)) {
		cedar_diag_set_stage("sta_init");
		goto out;
	}
	err = -ENOMEM;
	if (!sta_secure(sta, PERSONAL_WPA2, cache.pmk, protocol)) {
		cedar_diag_set_stage("sta_sec");
		goto out;
	}
	sta->channels = (1u << (STA_MAX_CHANNEL + 1)) - 2u;
	sta->probe_channels = STA_DEFAULT_CHANNELS;
	sta->scan_fallback = true;
	sta->scan_mode = STA_SCAN_DIRECTED;
	sta->deliver = deliver;
	noise_due = jiffies + HZ;
	power_count = 0;
	scan_limit = jiffies + 30*HZ;
	diag.stage = NULL;
	rx_on();
	return 0;
out:
	if (!cache.valid)
		cedar_forget();
	cedar_stop();
	return err;
}

u32 cedar_mod(u64 tsf, u32 interval)
{
	u32 rem;
	div_u64_rem(tsf, interval, &rem);
	return rem;
}
