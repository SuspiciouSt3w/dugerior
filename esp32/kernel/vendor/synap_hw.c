// SPDX-License-Identifier: GPL-2.0-only
/*
 * Hardware callbacks for the Espressif Wi-Fi library on Linux 6.11.
 * Built in for single-CPU Xtensa, NOMMU.
 *
 * C/ refers to ESP-IDF v6.1.1 components/. See chip headers for register addresses.
 *
 * Call synap_hw_baslat() once before esp_wifi_init_internal()
 * from a context that can sleep. Hardware writes default to off.
 * Use synap_hw.izin=1 on the kernel command line to enable them.
 */
#define pr_fmt(fmt) "synap_hw: " fmt

#include <linux/bits.h>
#include <linux/delay.h>
#include <linux/errno.h>
#include <linux/interrupt.h>
#include <linux/io.h>
#include <linux/irq.h>
#include <linux/irqdomain.h>
#include <linux/jiffies.h>
#include <linux/kernel.h>
#include <linux/moduleparam.h>
#include <linux/mutex.h>
#include <linux/of.h>
#include <linux/preempt.h>
#include <linux/slab.h>
#include <linux/spinlock.h>
#include <linux/string.h>
#include <linux/types.h>
#include <linux/workqueue.h>
#include <asm/timex.h>

#if defined(CONFIG_SYNAP_HW_ESP32S3)
#include "synap_hw_s3.h"
#elif defined(CONFIG_SYNAP_HW_ESP32)
#include "synap_hw_esp32.h"
#else
#error "select CONFIG_SYNAP_HW_ESP32S3 or CONFIG_SYNAP_HW_ESP32"
#endif

#ifndef __XTENSA_WINDOWED_ABI__
#error "Kernel must use the same windowed ABI as the libraries"
#endif
#if defined(CONFIG_MMU) || defined(CONFIG_SMP)
#error "Requires NOMMU and a single CPU"
#endif

/* Radio library in C/esp_phy/include/esp_private/phy.h and esp_phy_init.h */
extern int register_chipv7_phy(const void *veri, void *kalibrasyon, int kip);
extern void phy_init_param_set(uint8_t deger);
extern void phy_wifi_enable_set(uint8_t acik);
extern void phy_wakeup_init(void);
extern void phy_close_rf(void);
/* Absent on classic ESP32 and weak in IDF (phy_common.c:438) */
extern void phy_wait_freq_hw_hop_done(void) __weak;
#ifdef CONFIG_SYNAP_HW_ESP32S3
extern void phy_bbpll_en_usb(bool acik);
extern void phy_xpd_tsens(void);
extern void phy_param_track_tot(bool wifi, bool ble);
extern uint8_t phy_dig_reg_backup(bool sakla, uint32_t *bellek);
#else
extern void coex_bt_high_prio(void);
#endif

extern void *synap_dram_alloc(size_t n);	/* synap_dram.c */

/* Event receiver set by the Wi-Fi layer. May sleep. */
extern void synap_olay(const char *taban, int32_t kimlik, void *veri, size_t boy);

int synap_hw_baslat(void);
void synap_set_intr(int32_t cpu_no, uint32_t kaynak, uint32_t hat, int32_t oncelik);
void synap_clear_intr(uint32_t kaynak, uint32_t hat);
void synap_set_isr(int32_t hat, void *f, void *arg);
void synap_ints_on(uint32_t maske);
void synap_ints_off(uint32_t maske);
void synap_phy_enable(void);
void synap_phy_disable(void);
#ifdef CONFIG_SYNAP_HW_ESP32
void synap_phy_common_clock_enable(void);
void synap_phy_common_clock_disable(void);
void synap_dram_free(void *p);
size_t synap_dram_size(void *p);
#endif
int synap_phy_update_country_info(const char *ulke);
int synap_read_mac(uint8_t *mac, unsigned int tur);
void synap_wifi_reset_mac(void);
void synap_wifi_clock_enable(void);
void synap_wifi_clock_disable(void);
void synap_wifi_rtc_enable_iso(void);
void synap_wifi_rtc_disable_iso(void);
uint32_t synap_slowclk_cal_get(void);
void synap_wifi_pm_sleep_lock_acquire(void);
void synap_wifi_pm_sleep_lock_release(void);
int32_t synap_event_post(const char *taban, int32_t kimlik, void *veri,
			 size_t boy, uint32_t bekleme);

/* Fixed at boot. */
bool synap_hw_izin;
module_param_named(izin, synap_hw_izin, bool, 0444);
MODULE_PARM_DESC(izin, "Enable radio writes (default off)");

static bool hazir;	/* baslat() completed hardware setup */

/* Registers */

/*
 * On one CPU masking interrupts makes read-modify-write atomic
 * even against other drivers touching the same register.
 */
static DEFINE_RAW_SPINLOCK(yazmac_kilidi);

static u32 oku(u32 adres)
{
	return readl((void __iomem *)adres);
}

/* Clear sil bits then set ac bits. Caller holds lock. */
static void bit_yaz(u32 adres, u32 sil, u32 ac)
{
	lockdep_assert_held(&yazmac_kilidi);
	if (WARN_ON_ONCE(!synap_hw_izin))
		return;
	if (sil)
		writel(oku(adres) & ~sil, (void __iomem *)adres);
	if (ac)
		writel(oku(adres) | ac, (void __iomem *)adres);
}

/* Clocks in C/esp_hw_support/periph_ctrl.c and clk_gate_ll.h */

static unsigned int say_ortak, say_wifi, say_bt;

/* Enable clock and release reset as count rises from 0 to 1. */
static void saat_ac(unsigned int *say, u32 saat, u32 sifir)
{
	if ((*say)++ == 0) {
		bit_yaz(SYNAP_SAAT_REG, 0, saat);
		bit_yaz(SYNAP_SIFIR_REG, sifir, 0);
	}
}

/* Disable clock and assert reset as count falls from 1 to 0. */
static void saat_kapat(unsigned int *say, u32 saat, u32 sifir)
{
	if (WARN_ON_ONCE(*say == 0))
		return;
	if (--(*say) == 0) {
		bit_yaz(SYNAP_SAAT_REG, saat, 0);
		bit_yaz(SYNAP_SIFIR_REG, 0, sifir);
	}
}

static void ortak_saat(bool ac)
{
	unsigned long b;

	raw_spin_lock_irqsave(&yazmac_kilidi, b);
	if (ac)
		saat_ac(&say_ortak, SYNAP_SAAT_ORTAK, 0);
	else
		saat_kapat(&say_ortak, SYNAP_SAAT_ORTAK, 0);
	raw_spin_unlock_irqrestore(&yazmac_kilidi, b);
}

#ifdef CONFIG_SYNAP_HW_ESP32
/*
 * _phy_common_clock_enable/_disable in C/esp_phy/src/phy_init.c:243-251 calls
 * wifi_bt_common_module_* in C/esp_hw_support/periph_ctrl.c:98-131.
 * Shares a counter with synap_phy_enable(). May run in interrupt context.
 */
void synap_phy_common_clock_enable(void)
{
	if (hazir)
		ortak_saat(true);
}

void synap_phy_common_clock_disable(void)
{
	if (hazir)
		ortak_saat(false);
}

/*
 * With no PSRAM, kmalloc should always return DMA-capable SRAM1/SRAM2.
 * Catch SRAM0 (0x40070000...) accidentally added to the page pool.
 */
#ifndef SYNAP_DMA_ILK
#define SYNAP_DMA_ILK	0x3ffae000UL	/* C/soc/esp32/include/soc/soc.h:196 */
#define SYNAP_DMA_SON	0x40000000UL	/* C/soc/esp32/include/soc/soc.h:197 */
#endif

void *synap_dram_alloc(size_t boy)
{
	unsigned long a;
	void *p;

	if (!boy)
		return NULL;
	p = kmalloc(boy, in_interrupt() || irqs_disabled() || in_atomic() ?
			 GFP_ATOMIC : GFP_KERNEL);
	a = (unsigned long)p;
	if (p && WARN_ON_ONCE(a < SYNAP_DMA_ILK || a >= SYNAP_DMA_SON ||
			      boy > SYNAP_DMA_SON - a)) {
		kfree(p);
		return NULL;
	}
	return p;
}

void synap_dram_free(void *p)
{
	kfree(p);
}

size_t synap_dram_size(void *p)
{
	return ksize(p);
}
#endif

/* phy_module_enable follows periph_ctrl.c. baslat() enabled the RNG clock. */
static void phy_birimi_ac(void)
{
	unsigned long b;

	raw_spin_lock_irqsave(&yazmac_kilidi, b);
	bit_yaz(SYNAP_SAAT_REG, 0, SYNAP_SAAT_PHY);
	saat_ac(&say_wifi, SYNAP_SAAT_WIFI, 0);
	saat_ac(&say_bt, SYNAP_SAAT_BT, SYNAP_SIFIR_BT);
	raw_spin_unlock_irqrestore(&yazmac_kilidi, b);
}

/* phy_module_disable deliberately leaves PHY and RNG clocks running. */
static void phy_birimi_kapat(void)
{
	unsigned long b;

	raw_spin_lock_irqsave(&yazmac_kilidi, b);
	saat_kapat(&say_bt, SYNAP_SAAT_BT, SYNAP_SIFIR_BT);
	saat_kapat(&say_wifi, SYNAP_SAAT_WIFI, 0);
	raw_spin_unlock_irqrestore(&yazmac_kilidi, b);
}

/* _wifi_clock_enable only counts on S3, which has no separate Wi-Fi clock bit. */
void synap_wifi_clock_enable(void)
{
	unsigned long b;

	if (!hazir)
		return;
	raw_spin_lock_irqsave(&yazmac_kilidi, b);
	saat_ac(&say_wifi, SYNAP_SAAT_WIFI, 0);
	raw_spin_unlock_irqrestore(&yazmac_kilidi, b);
}

void synap_wifi_clock_disable(void)
{
	unsigned long b;

	if (!hazir)
		return;
	raw_spin_lock_irqsave(&yazmac_kilidi, b);
	saat_kapat(&say_wifi, SYNAP_SAAT_WIFI, 0);
	raw_spin_unlock_irqrestore(&yazmac_kilidi, b);
}

/* _wifi_reset_mac follows periph_ll_reset() with no delay. */
void synap_wifi_reset_mac(void)
{
	unsigned long b;

	if (!hazir)
		return;
	raw_spin_lock_irqsave(&yazmac_kilidi, b);
	bit_yaz(SYNAP_SIFIR_REG, 0, SYNAP_SIFIR_WIFIMAC);
	bit_yaz(SYNAP_SIFIR_REG, SYNAP_SIFIR_WIFIMAC, 0);
	raw_spin_unlock_irqrestore(&yazmac_kilidi, b);
}

/*
 * Radio subset of IDF boot clock setup in
 * C/esp_system/port/soc/<chip>/clk.c
 */
static void acilis_saatleri(void)
{
	unsigned long b;

	raw_spin_lock_irqsave(&yazmac_kilidi, b);
	bit_yaz(SYNAP_SAAT_REG, SYNAP_ACILIS_SIL, SYNAP_ACILIS_AC);
#ifdef CONFIG_SYNAP_HW_ESP32S3
	bit_yaz(SYNAP_LPCK_INT_REG, SYNAP_LPCK_INT_MASKE, 0);
	bit_yaz(SYNAP_LPCK_FRAC_REG,
		SYNAP_LPCK_XTAL32K | SYNAP_LPCK_XTAL | SYNAP_LPCK_8M |
		SYNAP_LPCK_RTC_YAVAS, SYNAP_LPCK_RTC_YAVAS);
#endif
	bit_yaz(SYNAP_SAAT_REG, 0, SYNAP_SAAT_RNG);
	raw_spin_unlock_irqrestore(&yazmac_kilidi, b);
}

/* esp_wifi_bt_power_domain_on: C/esp_phy/src/phy_init.c:426-454 */
static void guc_alani_ac(void)
{
	unsigned long b;

	raw_spin_lock_irqsave(&yazmac_kilidi, b);
	bit_yaz(SYNAP_GUC_REG, SYNAP_GUC_KAPALI, 0);
	raw_spin_unlock_irqrestore(&yazmac_kilidi, b);

	udelay(SYNAP_GUC_BEKLE_US);
	ortak_saat(true);

	raw_spin_lock_irqsave(&yazmac_kilidi, b);
	bit_yaz(SYNAP_SIFIR_REG, 0, SYNAP_SIFIR_GUC);
	bit_yaz(SYNAP_SIFIR_REG, SYNAP_SIFIR_GUC, 0);
	bit_yaz(SYNAP_YALITIM_REG, SYNAP_YALITIM_ACIK, 0);
	raw_spin_unlock_irqrestore(&yazmac_kilidi, b);

	ortak_saat(false);
}

/* Interrupts
 *
 * Library line 0 is a logical name. The CPU line is
 * SYNAP_CPU_HATTI. The irq-esp32-intc driver programs the matrix.
 *
 * Two pitfalls
 * 1) The driver stores mappings by CPU line, while irq_create_fwspec_mapping
 *       looks up by source. When a device uses CPU line 2, as in the S3
 *       device tree, a lookup for source 2 returns that device's interrupt.
 *       Use irq_domain_alloc_irqs() to avoid the lookup.
 * 2) Two sources mapped to the same line get different Linux numbers.
 *       Only the last receives interrupts, so attach the handler there.
 */
static const u32 kaynaklar[] = SYNAP_KAYNAKLAR;
static DEFINE_RAW_SPINLOCK(kesme_kilidi);
static void (*isr_islev)(void *arg);
static void *isr_arg;
static unsigned int isr_virq;
static bool isr_acik;

static irqreturn_t kesme_geldi(int irq, void *kimlik)
{
	void (*f)(void *) = READ_ONCE(isr_islev);

	if (!f)
		return IRQ_NONE;
	f(READ_ONCE(isr_arg));
	return IRQ_HANDLED;
}

static int __init kesme_kur(void)
{
	struct irq_domain *alan;
	struct device_node *dn;
	int virq = 0, i, hata;

	dn = of_find_compatible_node(NULL, NULL, "esp,esp32-intc");
	if (!dn) {
		pr_err("missing esp,esp32-intc in DT\n");
		return -ENODEV;
	}
	alan = irq_find_host(dn);
	of_node_put(dn);
	if (!alan) {
		pr_err("IRQ matrix missing, baslat() called too early\n");
		return -ENODEV;
	}

	if (irq_find_mapping(NULL, SYNAP_CPU_HATTI) ||
	    irq_find_mapping(alan, SYNAP_CPU_HATTI)) {
		pr_err("CPU IRQ %d busy\n", SYNAP_CPU_HATTI);
		return -EBUSY;
	}

	for (i = 0; i < ARRAY_SIZE(kaynaklar); i++) {
		struct irq_fwspec fw = {
			.fwnode = alan->fwnode,
			.param_count = 2,
			.param = { kaynaklar[i], SYNAP_CPU_HATTI },
		};

		virq = irq_domain_alloc_irqs(alan, 1, NUMA_NO_NODE, &fw);
		if (virq <= 0) {
			pr_err("map source %u: %d\n", kaynaklar[i], virq);
			return virq ? virq : -EINVAL;
		}
	}

	if (irq_find_mapping(NULL, SYNAP_CPU_HATTI) != virq) {
		pr_err("CPU line %d has wrong IRQ\n", SYNAP_CPU_HATTI);
		return -EINVAL;
	}

	/* let ints_off mask immediately before the first interrupt */
	irq_set_status_flags(virq, IRQ_DISABLE_UNLAZY);
	hata = request_irq(virq, kesme_geldi, IRQF_NO_AUTOEN, "synap-wifi",
			   &isr_virq);
	if (hata) {
		pr_err("request_irq: %d\n", hata);
		return hata;
	}
	isr_virq = virq;
	return 0;
}

/* Read the device tree only during boot before its memory is reused. */
static int kesme_sonuc = -ENODEV;
static int __init kesme_hazirla(void)
{
	if (synap_hw_izin)
		kesme_sonuc = kesme_kur();
	return 0;
}
late_initcall(kesme_hazirla);

/* Mapping was done at boot. Only check that the request matches. */
void synap_set_intr(int32_t cpu_no, uint32_t kaynak, uint32_t hat, int32_t oncelik)
{
	int i;

	if (!hazir)
		return;
	for (i = 0; i < ARRAY_SIZE(kaynaklar); i++)
		if (kaynaklar[i] == kaynak && hat == 0 && oncelik == 1)
			return;
	pr_err("bad IRQ request: cpu %d source %u line %u priority %d\n",
	       cpu_no, kaynak, hat, oncelik);
}

/* Also empty in IDF C/esp_wifi/esp32s3/esp_adapter.c:183-186 */
void synap_clear_intr(uint32_t kaynak, uint32_t hat)
{
}

void synap_set_isr(int32_t hat, void *f, void *arg)
{
	unsigned long b;

	if (hat != 0) {
		pr_err("bad IRQ line %d\n", hat);
		return;
	}
	raw_spin_lock_irqsave(&kesme_kilidi, b);
	WRITE_ONCE(isr_arg, arg);
	WRITE_ONCE(isr_islev, f);
	raw_spin_unlock_irqrestore(&kesme_kilidi, b);
}

/* isr_acik balances counted enable_irq/disable_irq against a simple library mask. */
void synap_ints_on(uint32_t maske)
{
	unsigned long b;

	if (!hazir || !(maske & BIT(0)))
		return;
	raw_spin_lock_irqsave(&kesme_kilidi, b);
	/* Enabling a level interrupt without a handler causes an endless loop */
	if (!isr_acik && !WARN_ON_ONCE(!isr_islev)) {
		isr_acik = true;
		enable_irq(isr_virq);
	}
	raw_spin_unlock_irqrestore(&kesme_kilidi, b);
}

void synap_ints_off(uint32_t maske)
{
	unsigned long b;

	if (!hazir || !(maske & BIT(0)))
		return;
	raw_spin_lock_irqsave(&kesme_kilidi, b);
	if (isr_acik) {
		isr_acik = false;
		disable_irq_nosync(isr_virq);
	}
	raw_spin_unlock_irqrestore(&kesme_kilidi, b);
}

/* Radio in C/esp_phy/src/phy_init.c:282-424, 897-990 */

static const uint8_t phy_verisi[128] __aligned(4) = SYNAP_PHY_VERISI;
static DEFINE_MUTEX(phy_kilidi);
static bool phy_acik;		/* Wi-Fi bit of the IDF modem flag */
static bool phy_kalibre;

#ifdef CONFIG_SYNAP_HW_ESP32S3
static uint32_t *sayisal;	/* backup of PHY digital registers */
static bool sayisal_dolu;
static unsigned long son_izleme;
static bool izlendi;

/* Correct frequency drift with temperature. Caller holds phy_kilidi. */
static void pll_izle(void)
{
	phy_param_track_tot(true, false);
	son_izleme = jiffies;
	izlendi = true;
}

static void pll_isi(struct work_struct *is);
static DECLARE_DELAYED_WORK(pll_is, pll_isi);

static void pll_isi(struct work_struct *is)
{
	mutex_lock(&phy_kilidi);
	if (phy_acik) {
		pll_izle();
		queue_delayed_work(system_long_wq, &pll_is,
				   msecs_to_jiffies(SYNAP_IZLEME_MS));
	}
	mutex_unlock(&phy_kilidi);
}

/* DMA writes the backup. Use on-chip memory and proceed without backup on failure, as IDF does. */
static void sayisal_ayir(void)
{
	sayisal = synap_dram_alloc(SYNAP_SAYISAL_BOY);
	if (sayisal)
		memset(sayisal, 0, SYNAP_SAYISAL_BOY);
	else
		pr_warn("no on-chip RAM for PHY register backup\n");
}
#endif

/* esp_phy_load_cal_and_init runs full calibration on every boot without saved data. */
static int phy_kalibre_et(void)
{
	void *kal;

	phy_init_param_set(1);	/* SOC_PHY_COMBO_MODULE is 1 on both chips */
	kal = kzalloc(SYNAP_KALIBRASYON_BOY, GFP_KERNEL);
	if (!kal)
		return -ENOMEM;
#ifdef CONFIG_SYNAP_HW_ESP32S3
	phy_bbpll_en_usb(true);	/* S3 default in C/esp_phy/Kconfig:128 */
#endif
	/* IDF ignores the return value in this mode (phy_init.c:973) */
	register_chipv7_phy(phy_verisi, kal, SYNAP_KALIBRASYON_TAM);
	kfree(kal);		/* the library keeps a copy */
	return 0;
}

/*
 * Use an IDF-style flag. Two enables followed by one disable turn off the radio.
 *
 * Keep the watchdog enabled. Internal library loops have no external timeout
 * (ram_chip_i2c_writeReg, ram_i2c_master_reset).
 */
void synap_phy_enable(void)
{
	u32 saat;

	if (!hazir) {
		pr_info_once("writes off or baslat() missing, radio off\n");
		return;
	}

	mutex_lock(&phy_kilidi);
	if (!phy_acik) {
		ortak_saat(true);
		phy_birimi_ac();

		saat = oku(SYNAP_SAAT_REG);
		if ((saat & SYNAP_SAAT_GEREKLI) != SYNAP_SAAT_GEREKLI) {
			pr_err("clock bits: 0x%08x, need 0x%08x\n",
			       saat, SYNAP_SAAT_GEREKLI);
			goto geri_al;
		}

		if (!phy_kalibre) {
			if (phy_kalibre_et()) {
				pr_err("no calibration RAM\n");
				goto geri_al;
			}
			phy_kalibre = true;
		} else {
			phy_wakeup_init();
#ifdef CONFIG_SYNAP_HW_ESP32S3
			if (sayisal && sayisal_dolu)
				phy_dig_reg_backup(false, sayisal);
#endif
		}
#ifdef CONFIG_SYNAP_HW_ESP32S3
		queue_delayed_work(system_long_wq, &pll_is,
				   msecs_to_jiffies(SYNAP_IZLEME_MS));
#else
		coex_bt_high_prio();
#endif
		phy_birimi_kapat();
	}
	phy_acik = true;
#ifdef CONFIG_SYNAP_HW_ESP32S3
	if (!izlendi || time_after(jiffies, son_izleme +
				   msecs_to_jiffies(SYNAP_IZLEME_MS)))
		pll_izle();
#endif
	phy_wifi_enable_set(1);	/* esp_adapter.c, esp_phy_enable_wrapper */
	mutex_unlock(&phy_kilidi);
	return;

geri_al:
	phy_birimi_kapat();
	ortak_saat(false);
	mutex_unlock(&phy_kilidi);
}

void synap_phy_disable(void)
{
	if (!hazir)
		return;

	mutex_lock(&phy_kilidi);
	if (!phy_acik)
		goto cik;

	phy_wifi_enable_set(0);
	phy_acik = false;
#ifdef CONFIG_SYNAP_HW_ESP32S3
	/* Cancel asynchronously. Running work waits for phy_kilidi and checks phy_acik. */
	cancel_delayed_work(&pll_is);
	if (sayisal) {
		phy_dig_reg_backup(true, sayisal);
		sayisal_dolu = true;
	}
#endif
	phy_close_rf();
#ifdef CONFIG_SYNAP_HW_ESP32S3
	phy_xpd_tsens();
#endif
	/*
	 * Classic ESP32 IDF saves time here to adjust the MAC clock
	 * (phy_init.c:225-241). Sleep support requires the missing callback.
	 */
	if (phy_wait_freq_hw_hop_done)
		phy_wait_freq_hw_hop_done();
	ortak_saat(false);
cik:
	mutex_unlock(&phy_kilidi);
}

/* With one PHY data set IDF also returns ESP_OK immediately. */
int synap_phy_update_country_info(const char *ulke)
{
	return SYNAP_ESP_OK;
}

/* MAC address in C/esp_hw_support/mac_addr.c */

#ifdef CONFIG_SYNAP_HW_ESP32
/* Compare the eFuse check byte with the ROM calculation (lines 277-298). */
static bool mac_saglam(const uint8_t *mac, u32 ust)
{
	uint8_t (*crc8)(const uint8_t *, uint32_t) = (void *)SYNAP_ROM_CRC8;
	u32 y = (mac[0] << 8) | mac[1];
	u32 a = ((u32)mac[2] << 24) | (mac[3] << 16) | (mac[4] << 8) | mac[5];

	if (crc8(mac, 6) == ((ust >> 16) & 0xff))
		return true;
	return y == SYNAP_MAC_OZEL_UST &&
	       a >= SYNAP_MAC_OZEL_ILK && a <= SYNAP_MAC_OZEL_SON;
}
#endif

/* Read only regardless of write permission. Type 0 station, 1 access point */
/*
 * If a stale phone association blocks traffic, retry with a different address.
 * The index lives in an RTC register cleared on power loss (IDF STORE0).
 */
#define KIMLIK_REG	0x3ff4804c
#define KIMLIK_IMZA	0x53594d00
#define KIMLIK_COK	2

static unsigned int kimlik(void)
{
	u32 v = readl((void __iomem *)KIMLIK_REG);

	return (v & ~0xffu) == KIMLIK_IMZA ? (v & 0xff) % KIMLIK_COK : 0;
}

int synap_kimlik_ilerlet(void)
{
	unsigned int n = (kimlik() + 1) % KIMLIK_COK;

	writel(KIMLIK_IMZA | n, (void __iomem *)KIMLIK_REG);
	return n;
}

int synap_read_mac(uint8_t *mac, unsigned int tur)
{
	uint8_t m[6];
	u32 alt, ust;

	if (!mac)
		return SYNAP_ESP_ERR_INVALID_ARG;
	if (tur > 1)
		return SYNAP_ESP_ERR_NOT_SUPPORTED;

	alt = oku(SYNAP_MAC_ALT_REG);
	ust = oku(SYNAP_MAC_UST_REG);
	m[0] = ust >> 8;
	m[1] = ust;
	m[2] = alt >> 24;
	m[3] = alt >> 16;
	m[4] = alt >> 8;
	m[5] = alt;
#ifdef CONFIG_SYNAP_HW_ESP32
	if (!mac_saglam(m, ust)) {
		pr_err("bad eFuse MAC checksum\n");
		return SYNAP_ESP_FAIL;	/* same return as esp_read_mac */
	}
#endif
	m[5] += tur;		/* IDF default of four universal addresses */
	if (kimlik()) {
		m[0] |= 2;	/* local address */
		m[4] += kimlik();
	}
	memcpy(mac, m, sizeof(m));
	return SYNAP_ESP_OK;
}

/* Power */

/* Empty in IDF with CONFIG_MAC_BB_PD off (S3 383-395, always empty on classic). */
void synap_wifi_rtc_enable_iso(void)
{
}

void synap_wifi_rtc_disable_iso(void)
{
}

/* Empty in IDF with CONFIG_PM_ENABLE off. Linux uses fixed CPU speed. */
void synap_wifi_pm_sleep_lock_acquire(void)
{
}

void synap_wifi_pm_sleep_lock_release(void)
{
}

#ifdef CONFIG_SYNAP_HW_ESP32S3
/* C/esp_coex/esp32s3/esp_coex_adapter.c:132-143. Absent from the classic table. */
uint32_t synap_slowclk_cal_get(void)
{
	const int kaydir = SYNAP_OLCUM_KESIR - SYNAP_WIFI_KESIR;
	u32 olcum;

	if (oku(SYNAP_LPCK_FRAC_REG) & SYNAP_LPCK_XTAL)
		return BIT(SYNAP_OLCUM_KESIR) >> kaydir;	/* 1 MHz */

	olcum = oku(SYNAP_YAVAS_OLCUM_REG);
	if (!olcum)
		pr_warn_once("slow clock unknown, keep Wi-Fi awake\n");
	return olcum >> kaydir;
}
#endif

/* Events */

struct olay_isi {
	struct work_struct is;
	const char *taban;	/* constant library string, no copy */
	int32_t kimlik;
	size_t boy;
	u8 veri[] __aligned(8);
};

static struct workqueue_struct *olay_wq;	/* keep event order */

static void olay_isle(struct work_struct *is)
{
	struct olay_isi *o = container_of(is, struct olay_isi, is);

	synap_olay(o->taban, o->kimlik, o->boy ? o->veri : NULL, o->boy);
	kfree(o);
}

/* May run anywhere without sleeping, so ignore the timeout. */
int32_t synap_event_post(const char *taban, int32_t kimlik, void *veri,
			 size_t boy, uint32_t bekleme)
{
	struct olay_isi *o;

	if (!olay_wq)
		return SYNAP_ESP_ERR_INVALID_STATE;
	if (!taban || (boy && !veri))
		return SYNAP_ESP_ERR_INVALID_ARG;

	o = kmalloc(struct_size(o, veri, boy), GFP_ATOMIC);
	if (!o)
		return SYNAP_ESP_ERR_NO_MEM;

	INIT_WORK(&o->is, olay_isle);
	o->taban = taban;
	o->kimlik = kimlik;
	o->boy = boy;
	if (boy)
		memcpy(o->veri, veri, boy);
	queue_work(olay_wq, &o->is);
	return SYNAP_ESP_OK;
}

/* Initialization */

/* Do not retry on failure because interrupt mapping may be incomplete. */
int synap_hw_baslat(void)
{
	int hata;

	if (olay_wq)
		return -EALREADY;
	olay_wq = alloc_ordered_workqueue("synap_olay", 0);
	if (!olay_wq)
		return -ENOMEM;

	if (!synap_hw_izin) {
		pr_info("writes off (enable with synap_hw.izin=1)\n");
		return 0;
	}

#ifdef CONFIG_SYNAP_HW_ESP32
	/* ROM ets_delay_us computes delays from this MHz value. */
	WRITE_ONCE(*(u32 *)SYNAP_ROM_MHZ, ccount_freq / 1000000);
#endif
	hata = kesme_sonuc;
	if (hata)
		return hata;
	acilis_saatleri();
	guc_alani_ac();
#ifdef CONFIG_SYNAP_HW_ESP32S3
	sayisal_ayir();
#endif
	hazir = true;
	return 0;
}
