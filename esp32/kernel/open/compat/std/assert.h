/* SPDX-License-Identifier: GPL-2.0-only */
#pragma once
#define assert(x) do { if (!(x)) __builtin_trap(); } while (0)
