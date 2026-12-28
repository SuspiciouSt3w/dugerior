/* SPDX-License-Identifier: GPL-2.0-only */
#pragma once
#include <stddef.h>
void *cedar_alloc(size_t);
void cedar_free(void *);
#define malloc cedar_alloc
#define free cedar_free
