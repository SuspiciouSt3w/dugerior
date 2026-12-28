/* SPDX-License-Identifier: GPL-2.0-only */
#pragma once
#include <stdint.h>
/* Single-state entry points in cedarphy/target/esp32/cedar_link_esp32.c. */
int register_chipv7_phy(const uint8_t *init, uint8_t *cal, int mode);
void phy_init_param_set(uint8_t param);
void phy_wifi_enable_set(uint8_t enable);
void phy_close_rf(void);
void phy_disable_low_rate(void);
void chip_v7_set_chan_nomac(uint8_t channel, uint8_t side);
void disable_wifi_agc(void);
void enable_wifi_agc(void);
void noise_check_loop(int unused, int update);
void tx_pwctrl_background(int apply, int print);
void bb_wdt_int_enable(uint8_t enable);
void bb_wdt_timeout_clear(void);
