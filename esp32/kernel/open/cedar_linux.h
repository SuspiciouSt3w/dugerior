/* SPDX-License-Identifier: GPL-2.0-only */
#pragma once
#include <linux/types.h>
struct net_device;
struct synap_ag_ayar;
struct sk_buff;
int cedar_irq_init(void);
void cedar_irq_release(void);
int synap_read_mac(u8 *mac, unsigned int tur);
int synap_kimlik_ilerlet(void);
int cedar_start(struct net_device *dev, struct synap_ag_ayar *cfg, bool partial);
void cedar_stop(void);
int cedar_poll(int *reason);
bool cedar_pending(void);
bool cedar_can_send(void);
int cedar_send(struct sk_buff *skb);
void cedar_deliver(u8 *data, unsigned int len);
void cedar_wake(void);
bool cedar_cancelled(void);
bool cedar_pmk_yield(void);
void cedar_forget(void);
void cedar_wait_scan(void);
void *cedar_alloc(size_t n);
void cedar_free(void *p);
int os_get_random(u8 *dst, size_t n);
void cedar_key_result(bool group, unsigned slot, bool ok);
int pbkdf2_sha1(const char *pass, const u8 *ssid, size_t n, int rounds, u8 *pmk, size_t size);
void cedar_diag_attempt_begin(void);
bool cedar_diag_verbose(void);
void cedar_diag_set_stage(const char *stage);
void cedar_diag_fail(const char *src, int err, int reason, unsigned int retry_s);
void cedar_diag_carrier_up(void);
unsigned cedar_deaf(void);
struct cedar_tx_stats { u32 retry; u16 deauth; u8 rate; };
void cedar_read_tx(struct cedar_tx_stats *out);
void cedar_track(int v[10]);
