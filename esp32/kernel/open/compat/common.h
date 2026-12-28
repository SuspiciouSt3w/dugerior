/* SPDX-License-Identifier: GPL-2.0-only */
#pragma once
#include "includes.h"
typedef uint8_t u8;
typedef uint16_t u16;
typedef uint32_t u32;
typedef uint64_t u64;
#ifndef __must_check
#define __must_check __attribute__((warn_unused_result))
#endif
#define TEST_FAIL() 0
#define os_memcpy memcpy
#define os_memset memset
#define os_strlen strlen
#define os_malloc malloc
#define os_free free
#define ARRAY_SIZE(a) (sizeof(a)/sizeof((a)[0]))
int os_get_random(unsigned char *dst, size_t len);
static inline void forced_memzero(void *ptr, size_t n)
{
	volatile u8 *p = ptr;
	while (n--)
		*p++ = 0;
}
#ifdef __KERNEL__
bool cedar_pmk_yield(void);
#endif
