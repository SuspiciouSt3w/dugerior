// SPDX-License-Identifier: GPL-2.0
/* Boot probe via the function table without touching the radio. */
#include <linux/kthread.h>
#include <linux/delay.h>
#include <linux/interrupt.h>
#include <linux/hrtimer.h>
#include <linux/jiffies.h>
#include <linux/delay.h>
#include <linux/sched/task.h>
#include "synap_osi.h"

extern wifi_osi_funcs_t synap_osi_real;
int wifi_osi_funcs_register(wifi_osi_funcs_t *osi);
#define O (&synap_osi_real)
static int gecti, kaldi, gec;	/* gec delays the traced probe by this many seconds after boot */
#define BAK(ad, k) do { if (k) { gecti++; if (gec) pr_info("synapwifi: pass: %s\n", ad); } else { kaldi++; pr_err("synapwifi: FAIL: %s\n", ad); } } while (0)

static void *q, *sem, *eg, *mut; static int zsay, zsay2; static u32 toplam; static int kesmede = -1; static void *sem_a, *sem_b;
static u32 zad[5], zad2[5]; static int bitti;

static void uretici(void *arg)
{
	u32 i;

	for (i = 1; i <= 200; i++)
		O->_queue_send(q, &i, OSI_FUNCS_TIME_BLOCKING);
	sem_b = O->_wifi_thread_semphr_get();
	O->_task_delete(NULL);
}
static void bitci(void *arg)
{
	O->_task_delay(30);
	O->_event_group_set_bits(eg, 1);
	O->_task_delay(30);
	O->_event_group_set_bits(eg, 2);
	O->_mutex_lock(mut);
	O->_semphr_give(sem);
	O->_mutex_unlock(mut);
}
static void tutucu(void *arg) { O->_mutex_lock(mut); O->_task_delay(100); O->_mutex_unlock(mut); }
static void sonsuz(void *arg) { u32 v; bitti = 1; if (arg) O->_event_group_wait_bits(eg, 8, 0, 0, OSI_FUNCS_TIME_BLOCKING); else O->_queue_recv(q, &v, OSI_FUNCS_TIME_BLOCKING); bitti = 2; }
static void zis(void *arg)
{
	if (in_interrupt())
		zsay = -1000;
	if (++zsay == 3)
		O->_timer_disarm(zad);
}
static void zis2(void *arg) { zsay2++; }
static enum hrtimer_restart kesme(struct hrtimer *h)
{
	u32 v = 77, uyandi = 0;

	kesmede = O->_queue_send_from_isr(q, &v, &uyandi) && uyandi && O->_is_from_isr() &&
		  O->_queue_recv(q, &v, OSI_FUNCS_TIME_BLOCKING) == 1 && v == 77 && /* without sleeping */
		  O->_queue_recv(q, &v, OSI_FUNCS_TIME_BLOCKING) == 0 &&
		  O->_queue_send_from_isr(q, &v, &uyandi);
	return HRTIMER_NORESTART;
}

/* The library uses floating point. Preserve f0 across task switches. */
static void f0_yaz(int x) { asm volatile("float.s f0, %0, 0" : : "r"(x)); }
static int f0_iki_kati(void) { int x; asm volatile("add.s f1, f0, f0\n\ttrunc.s %0, f1, 0" : "=r"(x)); return x; }
static int fpu_oteki;
static void fpucu(void *a) { f0_yaz(9); O->_task_delay(20); fpu_oteki = f0_iki_kati(); O->_task_delete(NULL); }

/* IEEE 802.11 Annex J.4.2 public example. */
int pbkdf2_sha1(const char *sifre, const u8 *ssid, size_t boy, int tur, u8 *cikti, size_t n);
static void __init sina_wpa(void)
{
	static const u8 beklenen[32] __initconst = {
		0xf4, 0x2c, 0x6f, 0xc5, 0x2d, 0xf0, 0xeb, 0xef, 0x9e, 0xbb, 0x4b, 0x90, 0xb3, 0x8a, 0x5f, 0x90,
		0x2e, 0x83, 0xfe, 0x1b, 0x13, 0x5a, 0x70, 0xe2, 0x3a, 0xed, 0x76, 0x2e, 0x97, 0x10, 0xa1, 0x2e };
	u8 pmk[32];
	ktime_t t = ktime_get();

	pbkdf2_sha1("password", "IEEE", 4, 4096, pmk, 32);
	BAK("WPA2 key", !memcmp(pmk, beklenen, 32));
	pr_info("synapwifi: WPA2 key took %lld ms\n", ktime_ms_delta(ktime_get(), t));
}

static int __init synap_sina(void)
{
	unsigned long t; u32 v, i, a, b; void *p, *t1; struct hrtimer h; u8 *c;

	BAK("table ok", wifi_osi_funcs_register(O) == 0);
	sem_a = O->_wifi_thread_semphr_get(); /* save first since a finished task address may be reused */
	sem = O->_semphr_create(1, 0);
	t = jiffies; BAK("semaphore timeout", O->_semphr_take(sem, 100) == 0 && time_after_eq(jiffies, t + msecs_to_jiffies(90)));
	BAK("sem give/take", O->_semphr_give(sem) == 1 && O->_semphr_give(sem) == 0 && O->_semphr_take(sem, 0) == 1);
	q = O->_queue_create(8, 4);
	BAK("task", O->_task_create_pinned_to_core(uretici, "sina1", 6656, NULL, 23, &t1, 0) == 1);
	for (i = 0; i < 200 && O->_queue_recv(q, &v, 2000); i++) { if (v != i + 1) break; toplam += v; }
	BAK("200 items in order", toplam == 20100);
	v = 1; O->_queue_send_to_back(q, &v, 0); v = 2; O->_queue_send_to_front(q, &v, 0);
	O->_queue_recv(q, &a, 0); O->_queue_recv(q, &b, 0); BAK("queue front/back", a == 2 && b == 1);
	for (i = 0; O->_queue_send(q, &i, 0); i++) ;
	BAK("full queue", i == 8 && O->_queue_msg_waiting(q) == 8);
	t = jiffies; BAK("full queue timeout", !O->_queue_send(q, &i, 50) && time_after_eq(jiffies, t + 4));
	while (O->_queue_recv(q, &v, 0)) ;
	hrtimer_init_on_stack(&h, CLOCK_MONOTONIC, HRTIMER_MODE_REL_HARD); h.function = kesme;
	hrtimer_start(&h, ms_to_ktime(20), HRTIMER_MODE_REL_HARD);
	BAK("IRQ enqueue", O->_queue_recv(q, &v, 1000) == 1 && v == 77); hrtimer_cancel(&h); BAK("no IRQ sleep", kesmede == 1);
	eg = O->_event_group_create(); mut = O->_recursive_mutex_create();
	BAK("nested mutex", O->_mutex_lock(mut) && O->_mutex_lock(mut));
	O->_task_create(bitci, "sina2", 2048, NULL, 5, &p);
	BAK("all events", (O->_event_group_wait_bits(eg, 3, 1, 1, 1000) & 3) == 3);
	BAK("cleared event timeout", O->_event_group_wait_bits(eg, 3, 1, 0, 30) == 0);
	BAK("mutex blocks peer", O->_semphr_take(sem, 50) == 0); O->_mutex_unlock(mut); O->_mutex_unlock(mut);
	BAK("mutex released", O->_semphr_take(sem, 1000) == 1);
	O->_task_create(tutucu, "sina3", 2048, NULL, 5, &p); O->_task_delay(30);
	a = O->_wifi_int_disable(NULL); i = O->_mutex_lock(mut); O->_wifi_int_restore(NULL, a);
	BAK("busy mutex, IRQs off, 0 without sleep", i == 0); O->_task_delay(150);
	BAK("can acquire later", O->_mutex_lock(mut) == 1); O->_mutex_unlock(mut);
	O->_timer_setfn(zad, zis, NULL); O->_timer_arm(zad, 10, true);
	O->_timer_setfn(zad2, zis2, NULL); O->_timer_arm_us(zad2, 50000, false); O->_timer_disarm(zad2);
	O->_task_delay(200); BAK("timer x3, self-cancel", zsay == 3); BAK("cancelled, silent", zsay2 == 0);
	zsay2 = 0; memset(zad, 0, sizeof(zad)); /* memory freed and reused without done */
	O->_timer_setfn(zad, zis2, NULL); O->_timer_arm(zad, 10, false); O->_task_delay(50);
	BAK("new timer at same address", zsay2 == 1 && zsay == 3);
	O->_timer_done(zad); O->_timer_done(zad2);
	a = O->_wifi_int_disable(NULL); b = O->_wifi_int_disable(NULL); O->_wifi_int_restore(NULL, b);
	i = irqs_disabled(); O->_wifi_int_restore(NULL, a); BAK("nested IRQ masking", i && !irqs_disabled());
	c = O->_zalloc_internal(1600); BAK("on-chip RAM", c && (u32)c >= 0x3ffae000 && (u32)c < 0x40000000 && !c[0] && !c[1599]);
	if (c) { memset(c, 0x5a, 1600); c = O->_realloc_internal(c, 3200); BAK("on-chip growth", c && c[1599] == 0x5a); O->_free(c); }
	c = O->_wifi_zalloc(5000); BAK("general RAM", c && !c[4999]); O->_free(c);
	BAK("per-task semaphore", sem_a && sem_b && sem_a != sem_b && sem_a == O->_wifi_thread_semphr_get());
	while (O->_queue_recv(q, &v, 0)) ;
	for (i = 0; i < 2; i++) {
		struct task_struct *g;

		bitti = 0; O->_task_create(sonsuz, "sina4", 2048, i ? &v : NULL, 5, &g); get_task_struct(g);
		O->_task_delay(30); O->_task_delete(g); O->_task_delay(50);
		BAK(i ? "delete event waiter" : "delete queue waiter", bitti == 1 && READ_ONCE(g->exit_state)); put_task_struct(g);
	}
	v = 5; O->_queue_send(q, &v, 0); O->_event_group_set_bits(eg, 8); BAK("intact after deletion", O->_queue_recv(q, &a, 0) && a == 5);
	f0_yaz(3); O->_task_create(fpucu, "sina5", 2048, NULL, 5, &p); O->_task_delay(10);
	BAK("FP across tasks", f0_iki_kati() == 6); O->_task_delay(50); BAK("also in peer", fpu_oteki == 18);
	{
		static u32 yer[2] = { 0x40e00000, 0 };	/* 7.0 with kernel .data in SRAM0 */

		asm volatile("lsi f3, %0, 0\n\tadd.s f3, f3, f3\n\tssi f3, %0, 4" :: "a"(yer) : "memory");
		BAK("FP in SRAM0", READ_ONCE(yer[1]) == 0x41600000);
	}
	sina_wpa();
	BAK("NVS off", O->_nvs_get_u8(0, "x", (u8 *)&v) == 0x1102);
	pr_info("synapwifi: adapter: %d passed, %d failed (no radio)\n", gecti, kaldi);
	return 0;
}

static int __init gec_oku(char *c) { return kstrtoint(c, 0, &gec); }
early_param("sina_gec", gec_oku);
static int __ref sina_gorevi(void *a) { ssleep(gec); return synap_sina(); }
static int __init sina_basla(void)
{
	if (!gec)
		return synap_sina();
	if (gec > 0)
		kthread_run(sina_gorevi, NULL, "sina");
	return 0;
}

late_initcall_sync(sina_basla);
