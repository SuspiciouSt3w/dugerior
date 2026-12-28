/* SPDX-License-Identifier: GPL-2.0-only */
#pragma once
#define memory_order_release __ATOMIC_RELEASE
#define memory_order_acquire __ATOMIC_ACQUIRE
#define atomic_thread_fence(m) __atomic_thread_fence(m)
