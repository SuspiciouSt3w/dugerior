/* SPDX-License-Identifier: GPL-2.0-only */
#pragma once
/* Variadic arguments are never evaluated. */
static inline void cedar_silent(const char *fmt, ...) {}
#define ESP_LOGW(tag, ...) do { if (0) cedar_silent(__VA_ARGS__); } while (0)
#define ESP_LOGI(tag, ...) ((void)0)
#define ESP_LOGE(tag, ...) ((void)0)
