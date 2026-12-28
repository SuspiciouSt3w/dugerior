/* SPDX-License-Identifier: GPL-2.0-only */
#pragma once
#include <linux/ktime.h>
static inline s64 esp_timer_get_time(void)
{
	return ktime_to_us(ktime_get());
}
