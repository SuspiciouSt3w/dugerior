/* SPDX-License-Identifier: GPL-2.0-only */
/* Replaces cedarphy/src/cedar_place.h: code that must not wait for the flash cache goes to SRAM0. */
#ifndef CEDAR_PLACE_H
#define CEDAR_PLACE_H
#define CEDAR_RAM_ALWAYS __attribute__((section(".wifi_iram.text")))
#define CEDAR_RAM_WAKE
#define CEDAR_INLINE static inline __attribute__((always_inline))
#endif
