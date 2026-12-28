// SPDX-License-Identifier: GPL-2.0
/*
 * Dugerior operating system callbacks for the vendor ESP32 Wi-Fi library.
 * Shortened implementation for Linux 6.11, !SMP, NOMMU.
 * uret.py generates NVS, coexistence and the function table in synap_osi_tablo.c.
 */
#include <linux/hrtimer.h>
#include <linux/interrupt.h>
#include <linux/kthread.h>
#include <linux/mm.h>
#include <linux/overflow.h>
#include <linux/random.h>
#include <linux/sched/task.h>
#include <linux/slab.h>
#include <linux/timekeeping.h>
#include <linux/wait.h>
#include <linux/workqueue.h>
#include "synap_osi.h"
#include "synap_osi_ic.h"

#define SONSUZ OSI_FUNCS_TIME_BLOCKING

static bool uyuyamaz(void) { return in_interrupt() || irqs_disabled() || in_atomic(); }
static gfp_t gfp(void) { return uyuyamaz() ? GFP_ATOMIC : GFP_KERNEL; }

/* Memory */
#ifdef CONFIG_SYNAP_HW_ESP32
/*
 * The only large non-DMA allocation (4732-byte NVS table) costs 8 KB via kmalloc.
 * Use spare RTC FAST memory with byte access, no DMA and PRO core visibility only.
 */
#define RTC_FAST	((void *)0x3ff80000)
#define RTC_FAST_BOY	0x2000
static size_t rtc_boy;

static void *rtc_al(size_t n)
{
	if (n <= PAGE_SIZE || n > RTC_FAST_BOY || rtc_boy)
		return NULL;
	rtc_boy = n;
	pr_info("synapwifi: %zu B in RTC FAST\n", n);
	return RTC_FAST;
}
#else
#define RTC_FAST	NULL
static size_t rtc_boy;
static void *rtc_al(size_t n) { return NULL; }
#endif

void *synap_malloc(size_t n) { return n ? rtc_al(n) ?: kmalloc(n, gfp()) : NULL; }

void synap_free(void *p)
{
	if (p && p == RTC_FAST)
		rtc_boy = 0;
	else if (synap_dram_mi(p))
		synap_dram_free(p);
	else
		kfree(p);
}
/* The library calls this symbol directly too. */
void free(void *p) { synap_free(p); }

static void *sifirla(void *p, size_t n) { return p ? memset(p, 0, n) : NULL; }
static size_t boy(void *p) { return p == RTC_FAST ? rtc_boy : synap_dram_mi(p) ? synap_dram_size(p) : ksize(p); }

static void *tasi(void *eski, size_t n, void *(*al)(size_t))
{
	void *yeni;

	if (!eski)
		return al(n);
	if (!n) {
		synap_free(eski);
		return NULL;
	}
	yeni = al(n);
	if (yeni) {
		memcpy(yeni, eski, min(boy(eski), n));
		synap_free(eski);
	}
	return yeni;
}

void *synap_malloc_internal(size_t n) { return n ? rtc_al(n) ?: synap_dram_alloc(n) : NULL; }
void *synap_zalloc_internal(size_t n) { return sifirla(synap_malloc_internal(n), n); }
void *synap_calloc_internal(size_t a, size_t b)
{
	size_t n;

	return check_mul_overflow(a, b, &n) ? NULL : synap_zalloc_internal(n);
}
void *synap_realloc_internal(void *p, size_t n) { return tasi(p, n, synap_malloc_internal); }

/* Try general memory (PSRAM) then on-chip memory. */
void *synap_wifi_malloc(size_t n)
{
	void *p = n ? rtc_al(n) ?: kmalloc(n, gfp() | __GFP_NOWARN) : NULL;

	return p ? p : synap_malloc_internal(n);
}
void *synap_wifi_zalloc(size_t n) { return sifirla(synap_wifi_malloc(n), n); }
void *synap_wifi_calloc(size_t a, size_t b)
{
	size_t n;

	return check_mul_overflow(a, b, &n) ? NULL : synap_wifi_zalloc(n);
}
void *synap_wifi_realloc(void *p, size_t n) { return tasi(p, n, synap_wifi_malloc); }

uint32_t synap_get_free_heap_size(void)
{
	struct sysinfo si;

	si_meminfo(&si); /* Unclear whether the library expects free on-chip memory only. */
	return si.freeram * si.mem_unit;
}

/* Interrupts and locks */
bool synap_env_is_chip(void) { return true; }
bool synap_is_from_isr(void) { return in_interrupt() || irqs_disabled(); }
void *synap_spin_lock_create(void) { return kzalloc(sizeof(u32), gfp()); }
void synap_spin_lock_delete(void *l) { kfree(l); }

/* Mask interrupts only to allow nesting on a single CPU. */
uint32_t synap_wifi_int_disable(void *mux)
{
	unsigned long f;

	local_irq_save(f);
	return f;
}
void synap_wifi_int_restore(void *mux, uint32_t f)
{
	local_irq_restore((unsigned long)f);
	if (!irqs_disabled())
		preempt_check_resched(); /* let tasks woken while masked run promptly */
}
void synap_task_yield_from_isr(void) { set_tsk_need_resched(current); }
void synap_dport_access_stall_other_cpu_start_wrap(void) { }
void synap_dport_access_stall_other_cpu_end_wrap(void) { }

/* Queue under lock, unlock, sleep */
struct sure { unsigned long bitis; bool sonsuz, bekleme; };

static struct sure sure_baslat(uint32_t ms)
{
	struct sure s = { .sonsuz = ms == SONSUZ };

	s.bekleme = ms && !uyuyamaz();
	if (!s.sonsuz)
		s.bitis = jiffies + msecs_to_jiffies(ms);
	return s;
}
static bool sure_doldu(struct sure *s)
{
	return !s->bekleme || (!s->sonsuz && time_after_eq(jiffies, s->bitis));
}
/* deletion requested by kthread_stop */
static bool silinecek(void) { return (current->flags & PF_KTHREAD) && kthread_should_stop(); }
static void silinecekse_cik(void)
{
	if (silinecek())
		kthread_exit(0);
}
static void uyu(struct sure *s)
{
	long kalan = s->bitis - jiffies;

	if (s->sonsuz)
		schedule();
	else if (kalan > 0)
		schedule_timeout(kalan);
}

/* When true, do the work and return 1. Timeout returns 0. */
#define BEKLE_YAP(kilit, wq, ms, kosul, is) ({				\
	struct sure s_ = sure_baslat(ms); unsigned long f_; int r_ = 0;	\
	DEFINE_WAIT(w_);						\
	for (;;) {							\
		spin_lock_irqsave(kilit, f_);				\
		if (kosul) { is; r_ = 1; }				\
		if (r_ || sure_doldu(&s_)) {				\
			spin_unlock_irqrestore(kilit, f_);		\
			break;						\
		}							\
		prepare_to_wait(wq, &w_, TASK_IDLE);			\
		spin_unlock_irqrestore(kilit, f_);			\
		if (!silinecek()) /* check after enqueue to avoid lost wakeups */ \
			uyu(&s_);					\
		finish_wait(wq, &w_);					\
		silinecekse_cik();					\
	}								\
	r_; })

/* Semaphores */
struct semafor { spinlock_t k; wait_queue_head_t wq; u32 say, ust; };

void *synap_semphr_create(uint32_t ust, uint32_t ilk)
{
	struct semafor *s = ust && ilk <= ust ? kmalloc(sizeof(*s), gfp()) : NULL;

	if (s) {
		spin_lock_init(&s->k);
		init_waitqueue_head(&s->wq);
		s->say = ilk;
		s->ust = ust;
	}
	return s;
}
void synap_semphr_delete(void *s) { kfree(s); }
int32_t synap_semphr_take(void *v, uint32_t ms)
{
	struct semafor *s = v;

	return s ? BEKLE_YAP(&s->k, &s->wq, ms, s->say > 0, s->say--) : 0;
}
int32_t synap_semphr_give(void *v)
{
	struct semafor *s = v;
	unsigned long f;
	int r = 0;

	if (!s)
		return 0;
	spin_lock_irqsave(&s->k, f);
	if (s->say < s->ust) {
		s->say++;
		wake_up(&s->wq);
		r = 1;
	}
	spin_unlock_irqrestore(&s->k, f);
	return r;
}

/* Task registry with per-task semaphore and _task_delete checks */
#define GOREV_COK 32
static struct gorev { struct task_struct *t; void *sem; bool bizim; } gorevler[GOREV_COK];
static DEFINE_SPINLOCK(gorev_k);

/* Find or create a record and reclaim finished slots. */
static struct gorev *gorev_bul(struct task_struct *t, bool ac)
{
	struct gorev *g, *bos = NULL;

	lockdep_assert_held(&gorev_k);
	for (g = gorevler; g < gorevler + GOREV_COK; g++) {
		if (g->t == t)
			return g;
		if (g->t && READ_ONCE(g->t->exit_state)) {
			put_task_struct(g->t);
			kfree(g->sem);
			memset(g, 0, sizeof(*g));
		}
		if (!g->t && !bos)
			bos = g;
	}
	if (!ac || !bos)
		return NULL;
	get_task_struct(t);
	bos->t = t;
	return bos;
}

void *synap_wifi_thread_semphr_get(void)
{
	void *yeni = synap_semphr_create(1, 0), *sem = NULL;
	struct gorev *g;
	unsigned long f;

	spin_lock_irqsave(&gorev_k, f);
	g = gorev_bul(current, true);
	if (g) {
		if (!g->sem) {
			g->sem = yeni;
			yeni = NULL;
		}
		sem = g->sem;
	}
	spin_unlock_irqrestore(&gorev_k, f);
	kfree(yeni);
	return sem;
}

struct gorev_ilk { void (*is)(void *); void *arg; };

static int gorev_govde(void *v)
{
	struct gorev_ilk i = *(struct gorev_ilk *)v;

	kfree(v);
	i.is(i.arg);
	return 0;
}

int32_t synap_task_create_pinned_to_core(void *is, const char *ad, uint32_t yigin,
					 void *arg, uint32_t oncelik, void *tutamac, uint32_t cpu)
{
	struct gorev_ilk *i = is ? kmalloc(sizeof(*i), gfp()) : NULL;
	struct task_struct *t;
	struct gorev *g;
	unsigned long f;

	if (!i)
		return 0;
	i->is = is;
	i->arg = arg;
#ifdef SYNAP_DMA_STACK
	t = kthread_create_on_node(gorev_govde, i, SYNAP_DMA_STACK, "%s", ad ? ad : "synapwifi");
#else
	if (yigin > THREAD_SIZE - 1024)
		pr_warn("synapwifi: %s needs %u B stack, kernel %lu\n",
			ad, yigin, (unsigned long)THREAD_SIZE);
	t = kthread_create(gorev_govde, i, "%s", ad ? ad : "synapwifi");
#endif
	if (IS_ERR(t)) {
		kfree(i);
		return 0;
	}
	spin_lock_irqsave(&gorev_k, f);
	g = gorev_bul(t, true);
	if (g)
		g->bizim = true;
	spin_unlock_irqrestore(&gorev_k, f);
	if (!g) {
		kthread_stop(t);
		kfree(i);
		return 0;
	}
	/* Run the library task (FreeRTOS priority 23/25) ahead of ordinary programs. */
	if (oncelik >= 20)
		sched_set_fifo_low(t);
	if (tutamac)
		*(void **)tutamac = t;
	wake_up_process(t);
	return 1;
}
int32_t synap_task_create(void *is, const char *ad, uint32_t yigin, void *arg, uint32_t oncelik, void *tutamac)
{
	return synap_task_create_pinned_to_core(is, ad, yigin, arg, oncelik, tutamac, 0);
}

/* A task deleted by another exits without locks on wakeup. */
/* Another task exits at its first wait. Observe exit before returning
 * because the library may then free its queue. */
void synap_task_delete(void *v)
{
	struct task_struct *t = v ? v : current;
	struct gorev *g;
	unsigned long f;
	bool bizim;

	spin_lock_irqsave(&gorev_k, f);
	g = gorev_bul(t, false);
	bizim = g && g->bizim;
	if (bizim)
		get_task_struct(t);
	spin_unlock_irqrestore(&gorev_k, f);
	if (!bizim) {
		pr_warn("synapwifi: foreign or dead task, kept\n");
		return;
	}
	if (t == current) {
		put_task_struct(t);
		kthread_exit(0); /* gorev_bul reclaims the record and semaphore */
	}
	kthread_stop(t);
	put_task_struct(t);
}
void synap_task_delay(uint32_t ms)
{
	if (ms)
		schedule_timeout_idle(msecs_to_jiffies(ms));
	else
		cond_resched();
	silinecekse_cik();
}
int32_t synap_task_ms_to_tick(uint32_t ms) { return ms; }
void *synap_task_get_current_task(void) { return current; }
int32_t synap_task_get_max_priority(void) { return 25; }

/* Recursive mutex */
struct mut { spinlock_t k; wait_queue_head_t wq; struct task_struct *sahip; u32 kat; };

void *synap_recursive_mutex_create(void)
{
	struct mut *m = kzalloc(sizeof(*m), gfp());

	if (m) {
		spin_lock_init(&m->k);
		init_waitqueue_head(&m->wq);
	}
	return m;
}
void *synap_mutex_create(void) { return synap_recursive_mutex_create(); }
void synap_mutex_delete(void *m) { kfree(m); }
int32_t synap_mutex_lock(void *v)
{
	struct mut *m = v;
	int r = m ? BEKLE_YAP(&m->k, &m->wq, SONSUZ, !m->sahip || m->sahip == current,
			      (m->sahip = current, m->kat++)) : 0;

	WARN_ONCE(!r, "synapwifi: mutex failed in atomic context\n");
	return r;
}
int32_t synap_mutex_unlock(void *v)
{
	struct mut *m = v;
	unsigned long f;
	int r = 0;

	if (!m)
		return 0;
	spin_lock_irqsave(&m->k, f);
	if (m->sahip == current) {
		if (!--m->kat) {
			m->sahip = NULL;
			wake_up(&m->wq);
		}
		r = 1;
	}
	spin_unlock_irqrestore(&m->k, f);
	return r;
}

/* Queue */
struct kuyruk { spinlock_t k; wait_queue_head_t dolu, bos; u32 uz, oge, bas, say; u8 veri[]; };

void *synap_queue_create(uint32_t uz, uint32_t oge)
{
	struct kuyruk *q;
	size_t n;

	if (!uz || check_mul_overflow((size_t)uz, (size_t)oge, &n))
		return NULL;
	q = kzalloc(struct_size(q, veri, n), gfp());
	if (q) {
		spin_lock_init(&q->k);
		init_waitqueue_head(&q->dolu);
		init_waitqueue_head(&q->bos);
		q->uz = uz;
		q->oge = oge;
	}
	return q;
}
void synap_queue_delete(void *q) { kfree(q); }

static void koy(struct kuyruk *q, const void *oge, bool one)
{
	u32 yer = one ? (q->bas = (q->bas + q->uz - 1) % q->uz) : (q->bas + q->say) % q->uz;

	memcpy(q->veri + yer * q->oge, oge, q->oge);
	q->say++;
	wake_up(&q->bos);
}
static void cek(struct kuyruk *q, void *oge)
{
	memcpy(oge, q->veri + q->bas * q->oge, q->oge);
	q->bas = (q->bas + 1) % q->uz;
	q->say--;
	wake_up(&q->dolu);
}
static int32_t gonder(struct kuyruk *q, void *oge, uint32_t ms, bool one)
{
	return q && oge ? BEKLE_YAP(&q->k, &q->dolu, ms, q->say < q->uz, koy(q, oge, one)) : 0;
}
int32_t synap_queue_send(void *q, void *oge, uint32_t ms) { return gonder(q, oge, ms, false); }
int32_t synap_queue_send_to_back(void *q, void *oge, uint32_t ms) { return gonder(q, oge, ms, false); }
int32_t synap_queue_send_to_front(void *q, void *oge, uint32_t ms) { return gonder(q, oge, ms, true); }
int32_t synap_queue_send_from_isr(void *q, void *oge, void *hptw)
{
	int32_t r = gonder(q, oge, 0, false);

	if (r && hptw)
		*(int32_t *)hptw = 1;
	return r;
}
int32_t synap_queue_recv(void *v, void *oge, uint32_t ms)
{
	struct kuyruk *q = v;

	return q && oge ? BEKLE_YAP(&q->k, &q->bos, ms, q->say, cek(q, oge)) : 0;
}
uint32_t synap_queue_msg_waiting(void *q) { return q ? READ_ONCE(((struct kuyruk *)q)->say) : 0; }

struct sabit_kuyruk { void *tutamac, *depo; }; /* IDF wifi_static_queue_t layout */
void *synap_wifi_create_queue(int uz, int oge)
{
	struct sabit_kuyruk *s = uz > 0 && oge >= 0 ? kzalloc(sizeof(*s), gfp()) : NULL;

	if (s && !(s->tutamac = synap_queue_create(uz, oge))) {
		kfree(s);
		return NULL;
	}
	return s;
}
void synap_wifi_delete_queue(void *v)
{
	struct sabit_kuyruk *s = v;

	if (s)
		synap_queue_delete(s->tutamac);
	kfree(s);
}

/* Event group */
struct bekleyen { struct list_head d; struct task_struct *t; u32 iste, sonuc; bool hepsi, sil, bitti; };
struct olay { spinlock_t k; struct list_head liste; u32 bit; };

static bool uyar(u32 bit, u32 iste, bool hepsi) { return hepsi ? (bit & iste) == iste : bit & iste; }

void *synap_event_group_create(void)
{
	struct olay *o = kzalloc(sizeof(*o), gfp());

	if (o) {
		spin_lock_init(&o->k);
		INIT_LIST_HEAD(&o->liste);
	}
	return o;
}
void synap_event_group_delete(void *o) { kfree(o); }
uint32_t synap_event_group_set_bits(void *v, uint32_t bit)
{
	struct olay *o = v;
	struct bekleyen *b, *s;
	unsigned long f;
	u32 sil = 0, r;

	spin_lock_irqsave(&o->k, f);
	o->bit |= bit;
	list_for_each_entry_safe(b, s, &o->liste, d) {
		if (!uyar(o->bit, b->iste, b->hepsi))
			continue;
		b->sonuc = o->bit;
		if (b->sil)
			sil |= b->iste;
		list_del(&b->d);
		b->bitti = true;
		wake_up_process(b->t);
	}
	r = o->bit &= ~sil;
	spin_unlock_irqrestore(&o->k, f);
	return r;
}
uint32_t synap_event_group_clear_bits(void *v, uint32_t bit)
{
	struct olay *o = v;
	unsigned long f;
	u32 r;

	spin_lock_irqsave(&o->k, f);
	r = o->bit;
	o->bit &= ~bit;
	spin_unlock_irqrestore(&o->k, f);
	return r;
}
uint32_t synap_event_group_wait_bits(void *v, uint32_t iste, int sil, int hepsi, uint32_t ms)
{
	struct bekleyen b = { .t = current, .iste = iste, .hepsi = hepsi, .sil = sil };
	struct sure s = sure_baslat(ms);
	struct olay *o = v;
	unsigned long f;

	spin_lock_irqsave(&o->k, f);
	b.sonuc = o->bit;
	if (uyar(o->bit, iste, hepsi)) {
		if (sil)
			o->bit &= ~iste;
		b.bitti = true;
	} else if (s.bekleme) {
		list_add_tail(&b.d, &o->liste);
		while (!b.bitti) {
			if (sure_doldu(&s)) {
				list_del(&b.d);
				b.sonuc = o->bit;
				break;
			}
			set_current_state(TASK_IDLE);
			spin_unlock_irqrestore(&o->k, f);
			if (!silinecek())
				uyu(&s);
			spin_lock_irqsave(&o->k, f);
			if (!b.bitti && silinecek()) {
				list_del(&b.d);
				break;
			}
		}
		__set_current_state(TASK_RUNNING);
	}
	spin_unlock_irqrestore(&o->k, f);
	if (s.bekleme)
		silinecekse_cik();
	return b.sonuc;
}

/* Map ETSTimer addresses to hrtimer, run callbacks on an ordered workqueue */
#define ZAMAN_COK 64
static struct zaman {
	void *ad, *arg;
	void (*is)(void *);
	struct hrtimer hr;
	struct work_struct w;
	ktime_t ara;
	bool hazir, kurulu, tekrar;
	u32 nesil, w_nesil; /* invalidate work queued before cancellation */
} zamanlar[ZAMAN_COK];
static DEFINE_SPINLOCK(zaman_k);
/* The second word of the 20-byte library ETSTimer marks initialization. */
#define ETS_IMZA 0x12121212
#define ETS_BOY 20
static struct workqueue_struct *zaman_wq;

static enum hrtimer_restart zaman_doldu(struct hrtimer *hr)
{
	struct zaman *z = container_of(hr, struct zaman, hr);
	enum hrtimer_restart r = HRTIMER_NORESTART;
	unsigned long f;

	spin_lock_irqsave(&zaman_k, f);
	if (z->ad && z->kurulu) {
		z->w_nesil = z->nesil;
		queue_work(zaman_wq, &z->w);
		z->kurulu = z->tekrar;
		if (z->tekrar) {
			hrtimer_forward_now(hr, z->ara);
			r = HRTIMER_RESTART;
		}
	}
	spin_unlock_irqrestore(&zaman_k, f);
	return r;
}
static void zaman_is(struct work_struct *w)
{
	struct zaman *z = container_of(w, struct zaman, w);
	void (*is)(void *) = NULL;
	void *arg;

	spin_lock_irq(&zaman_k);
	if (z->ad && z->w_nesil == z->nesil)
		is = z->is;
	arg = z->arg;
	spin_unlock_irq(&zaman_k);
	if (is)
		is(arg);
}
static struct zaman *zaman_bul(void *ad)
{
	struct zaman *z;

	for (z = zamanlar; z < zamanlar + ZAMAN_COK; z++)
		if (z->ad == ad)
			return z;
	return NULL;
}
void synap_timer_setfn(void *ad, void *is, void *arg)
{
	struct zaman *z;
	unsigned long f;
	bool yeni;

	spin_lock_irqsave(&zaman_k, f);
	z = ad ? zaman_bul(ad) : NULL;
	yeni = ad && ((u32 *)ad)[1] != ETS_IMZA;
	if (yeni) {
		memset(ad, 0, ETS_BOY);
		((u32 *)ad)[1] = ETS_IMZA;
	}
	if (z) {
		/* Addresses may be reused after freeing without _timer_done. */
		if (yeni) {
			hrtimer_try_to_cancel(&z->hr);
			z->kurulu = false;
			z->nesil++;
			z->is = is;
			z->arg = arg;
		}
	} else if (ad) {
		for (z = zamanlar; z < zamanlar + ZAMAN_COK; z++)
			if (!z->ad && !(z->hazir && (work_pending(&z->w) || hrtimer_active(&z->hr))))
				break;
		if (z == zamanlar + ZAMAN_COK) {
			pr_err("synapwifi: timer table full\n");
			goto cik;
		}
		if (!z->hazir) {
			hrtimer_init(&z->hr, CLOCK_MONOTONIC, HRTIMER_MODE_REL);
			z->hr.function = zaman_doldu;
			INIT_WORK(&z->w, zaman_is);
			z->hazir = true;
		}
		z->ad = ad;
		z->is = is;
		z->arg = arg;
		z->kurulu = false;
		z->nesil++;
	}
cik:
	spin_unlock_irqrestore(&zaman_k, f);
}
static void zaman_kur(void *ad, u64 ns, bool tekrar)
{
	struct zaman *z;
	unsigned long f;

	spin_lock_irqsave(&zaman_k, f);
	z = ad && zaman_wq ? zaman_bul(ad) : NULL;
	if (z) {
		z->nesil++;
		z->ara = ns_to_ktime(ns);
		z->tekrar = tekrar && ns;
		z->kurulu = true;
		hrtimer_start(&z->hr, z->ara, HRTIMER_MODE_REL);
	}
	spin_unlock_irqrestore(&zaman_k, f);
}
void synap_timer_arm(void *ad, uint32_t ms, bool tekrar) { zaman_kur(ad, (u64)ms * NSEC_PER_MSEC, tekrar); }
void synap_timer_arm_us(void *ad, uint32_t us, bool tekrar) { zaman_kur(ad, (u64)us * NSEC_PER_USEC, tekrar); }
/* May be called from the callback itself, cancel asynchronously. */
static void zaman_iptal(void *ad, bool birak)
{
	struct zaman *z;
	unsigned long f;

	spin_lock_irqsave(&zaman_k, f);
	z = ad ? zaman_bul(ad) : NULL;
	if (z) {
		z->kurulu = false;
		z->nesil++;
		hrtimer_try_to_cancel(&z->hr);
		if (birak) {
			z->ad = NULL;
			((u32 *)ad)[1] = 0;
		}
	}
	spin_unlock_irqrestore(&zaman_k, f);
}
void synap_timer_disarm(void *ad) { zaman_iptal(ad, false); }
void synap_timer_done(void *ad) { zaman_iptal(ad, true); }

static int __init synap_osi_kur(void)
{
	zaman_wq = alloc_ordered_workqueue("synapwifi", WQ_HIGHPRI | WQ_MEM_RECLAIM);
	return zaman_wq ? 0 : -ENOMEM;
}
subsys_initcall(synap_osi_kur);

/* Clock, randomness and logging */
int64_t synap_esp_timer_get_time(void) { return ktime_to_us(ktime_get_boottime()); }
uint32_t synap_log_timestamp(void) { return ktime_to_ms(ktime_get_boottime()); }
int synap_get_time(void *v)
{
	struct { s64 sn; long us; } *o = v;
	struct timespec64 ts;

	ktime_get_real_ts64(&ts);
	o->sn = ts.tv_sec;
	o->us = ts.tv_nsec / 1000;
	return 0;
}
uint32_t synap_rand(void) { return get_random_u32(); }
unsigned long synap_random(void) { return get_random_u32(); }
int synap_get_random(uint8_t *p, size_t n)
{
	get_random_bytes(p, n);
	return 0;
}
void synap_log_writev(unsigned int d, const char *ad, const char *bicim, va_list a)
{
	struct va_format vf = { .fmt = bicim };
	va_list k;

	va_copy(k, a);
	vf.va = &k;
	if (d <= 1)
		pr_err("%s: %pV", ad, &vf);
	else if (d == 2)
		pr_warn("%s: %pV", ad, &vf);
	else
		pr_info("%s: %pV", ad, &vf);
	va_end(k);
}
void synap_log_write(unsigned int d, const char *ad, const char *bicim, ...)
{
	va_list a;

	va_start(a, bicim);
	synap_log_writev(d, ad, bicim, a);
	va_end(a);
}
