// SPDX-License-Identifier: GPL-2.0
/* Operating system services for IDF WPA2 (wpa.o). */
#include <linux/bug.h>
#include <linux/delay.h>
#include <linux/ktime.h>
#include <linux/overflow.h>
#include <linux/random.h>
#include <linux/slab.h>
#include <linux/string.h>
#include "synap_osi.h"
#include "synap_osi_ic.h"

void *malloc(size_t n) { return synap_malloc(n); }
void *calloc(size_t a, size_t b)
{
	size_t n;
	void *p;

	if (check_mul_overflow(a, b, &n))
		return NULL;
	p = synap_malloc(n);
	return p ? memset(p, 0, n) : NULL;
}

struct os_time { u64 sn; s64 us; }; /* IDF port/include/os.h */
/* Use monotonic time since the code measures intervals and wall time can change. */
int os_get_time(struct os_time *t)
{
	u32 kalan;

	t->sn = div_u64_rem(ktime_to_us(ktime_get_boottime()), USEC_PER_SEC, &kalan);
	t->us = kalan;
	return 0;
}
int os_get_random(unsigned char *p, size_t n) { return synap_get_random(p, n); }
void os_sleep(u64 sn, u64 us) { fsleep(sn * USEC_PER_SEC + us); }
void vTaskDelay(u32 ms) { synap_task_delay(ms); }
void *wps_get_wps_sm_cb(void) { return NULL; } /* WPS disabled */
