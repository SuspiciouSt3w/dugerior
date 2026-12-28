// SPDX-License-Identifier: GPL-2.0-only
/* Host checks using the pinned station headers and an in-memory key table. */
#include <assert.h>
#include <stdio.h>
#include <openssl/evp.h>
#include "wmac.h"
static wmac_t regs;
#undef ESP32_WMAC
#define ESP32_WMAC (&regs)
#include "../kernel/open/cedar_wpa.c"

static int reject_slot = -1, writes;
static bool rng_error;
static unsigned replies, expected_reply;

bool wmac_set_key(wmac_t *r, unsigned slot, const u8 peer[6], wmac_cipher_t cipher,
		  const u8 tk[16], u8 *next)
{
	assert(cipher == WMAC_CCMP && slot <= WMAC_PAIRWISE_SLOT);
	writes++;
	if ((int)slot == reject_slot)
		return false;
	WMAC_REG(r, 0x814) |= 1u << slot;
	return true;
}

void wmac_clear_keys(wmac_t *r) { WMAC_REG(r, 0x814) = 0; }
void cedar_key_result(bool group, unsigned slot, bool ok) {}
int os_get_random(u8 *dst, size_t n)
{
	memset(dst, 0x5a, n);
	return rng_error ? -1 : 0;
}

static bool send_reply(void *ctx, const u8 *reply, size_t n)
{
	assert(n >= EAPOL_FIXED && big16(reply+5) == expected_reply);
	replies++;
	return true;
}

/* In-memory test peer, using only the fixed dummy station and test keys. */
static size_t key_message(u8 *frame, const personal_t *p, unsigned type, u8 counter)
{
	const u8 *key = p->link.waiting ? p->link.pending : p->link.ptk;
	u8 plain[48] = {0};
	const u8 kde[] = {221,22,0,15,172,1,1,0,2};
	unsigned n = type == M3 ? 48 : 24;
	memset(frame, 0, EAPOL_FIXED+56);
	frame[0] = 2;
	frame[1] = 3;
	frame[4] = 2;
	put16(frame+2, EAPOL_FIXED+n+8-4);
	put16(frame+5, type);
	put16(frame+7, 16);
	frame[16] = counter;
	frame[65] = 8;
	put16(frame+97, n+8);
	if (type == M3) {
		memcpy(frame+17, p->link.anonce, 32);
		memcpy(plain, station_rsn, sizeof(station_rsn));
		memcpy(plain+sizeof(station_rsn), kde, sizeof(kde));
		plain[46] = 221;
	} else {
		memcpy(plain, kde, sizeof(kde));
	}
	int written, tail;
	EVP_CIPHER_CTX *ctx = EVP_CIPHER_CTX_new();
	assert(ctx);
	EVP_CIPHER_CTX_set_flags(ctx, EVP_CIPHER_CTX_FLAG_WRAP_ALLOW);
	assert(EVP_EncryptInit_ex(ctx, EVP_aes_128_wrap(), NULL, key+16, NULL));
	assert(EVP_EncryptUpdate(ctx, frame+EAPOL_FIXED, &written, plain, n));
	assert(EVP_EncryptFinal_ex(ctx, frame+EAPOL_FIXED+written, &tail));
	assert(written+tail == n+8);
	EVP_CIPHER_CTX_free(ctx);
	assert(mic(key, frame, EAPOL_FIXED+n+8, frame+MIC_OFFSET));
	return EAPOL_FIXED+n+8;
}

static bool cleared(const void *data, size_t n)
{
	const u8 *b = data;
	while (n--)
		if (*b++)
			return false;
	return true;
}

#include "join.h"
#define put16 dot11_put16
#include "dot11.h"
#undef put16
#include "../kernel/open/cedar_reject.h"

static void test_rules(void)
{
	u8 r[sizeof(station_rsn)];
	personal_ies_t ies = { .rsn = r };
	assert(cedar_rsn_rule(NULL) == NO_RSN);
	const struct { unsigned pos, val; enum cedar_rule rule; } cases[] = {
		{1, 18, CEDAR_OK}, {1, 19, BAD_ELEMENT}, {2, 2, BAD_VERSION},
		{7, 2, GROUP_CIPHER}, {8, 255, BAD_ELEMENT}, {13, 2, PAIR_CIPHER},
		{19, 8, KEY_MGMT}, {20, 2, RSN_CAPS}, {20, 64, RSN_CAPS},
		{20, 128, CEDAR_OK}
	};
	for (unsigned i=0; i<sizeof(cases)/sizeof(*cases); i++) {
		memcpy(r, station_rsn, sizeof(r));
		r[cases[i].pos] = cases[i].val;
		assert(cedar_rsn_rule(&ies) == cases[i].rule);
		assert(cedar_rsn_rank(&ies) == (cases[i].rule ? 0 : 3));
	}
	u16 seen[2] = {0};
	assert(first_reject(seen, 1, NO_NAME));
	assert(!first_reject(seen, 1, NO_NAME));
	assert(first_reject(seen+1, 1, NO_NAME));
	assert(first_reject(seen, 3, HIDDEN_NAME));
	assert(!first_reject(seen, 4, BAD_FRAME));
	u8 f[46] = { [37]=4, 'T','e','s','t' };
	join_offer_t ap = {0};
#define RULE(part, n) beacon_rule(f, n, part, NULL, 0, 1, NULL, &ap, CEDAR_OK)
	assert(RULE("ES", 46) == NO_PRIVACY);
	assert(RULE("other", 46) == CEDAR_OK);
	assert(RULE("ES", 45) == BAD_ELEMENT);
	assert(RULE("ES", 40) == NO_NAME);
	f[38] = 0;
	assert(RULE("ES", 46) == HIDDEN_NAME);
#undef RULE
}

int main(void)
{
	test_rules();
	const u8 mac[6] = {2}, ap[6] = {4}, pmk[32] = {1}, gtk[18] = {1,0,2};
	personal_ies_t ies = {.rsn = station_rsn};
	personal_t *p = personal_create(PERSONAL_WPA2, pmk, false, send_reply, NULL);
	assert(p && personal_prepare(p, &ies, mac, ap, (const u8 *)"test", 4));
	assert(personal_associated(p, NULL, 0));

	u8 m1[EAPOL_FIXED] = {2,3,0,EAPOL_FIXED-4,2,0,M1,0,16};
	m1[16] = 1;
	m1[17] = 2;
	expected_reply = M2;
	personal_eapol(p, m1, sizeof(m1), false);
	assert(p->link.waiting && !personal_ready(p));
	u8 frame[EAPOL_FIXED+56];
	size_t n = key_message(frame, p, M3, 2);
	expected_reply = M4;
	personal_eapol(p, frame, n-1, false);
	frame[MIC_OFFSET] ^= 1;
	personal_eapol(p, frame, n, false);
	assert(!writes && replies == 1);
	frame[MIC_OFFSET] ^= 1;
	reject_slot = 1;
	personal_eapol(p, frame, n, false);
	assert(writes == 2 && !WMAC_REG(&regs, 0x814));
	assert(personal_failed(p) && !personal_has_ptk(p));
	assert(cleared(p->link.pending, 48) && cleared(&p->link.pair, sizeof(p->link.pair)));

	reject_slot = -1;
	assert(personal_prepare(p, &ies, mac, ap, (const u8 *)"test", 4));
	assert(personal_associated(p, NULL, 0));
	expected_reply = M2;
	personal_eapol(p, m1, sizeof(m1), false);
	expected_reply = M4;
	n = key_message(frame, p, M3, 2);
	personal_eapol(p, frame, n, false);
	assert(personal_ready(p) && personal_has_ptk(p));
	assert(cleared(p->link.pending, 48));
	assert(replies == 4 && !memcmp(p->link.group[1].tk, gtk+2, 16));
	personal_eapol(p, frame, n, false);
	assert(replies == 4 && writes == 4);
	n = key_message(frame, p, M3, 3);
	personal_eapol(p, frame, n, false);
	assert(replies == 5 && writes == 4);
	n = key_message(frame, p, GROUP1, 4);
	expected_reply = GROUP2;
	personal_eapol(p, frame, n, false);
	assert(replies == 5);
	personal_eapol(p, frame, n, true);
	assert(replies == 6 && writes == 4);
	u8 buf[48] = {8};
	assert(!personal_encrypt(p, buf, SIZE_MAX, sizeof(buf)));
	assert(!personal_encrypt(p, buf, 32, 47));
	assert(personal_encrypt(p, buf, 32, sizeof(buf)) == 48);
	assert(p->link.tx == 1);
	assert(install(p, WMAC_PAIRWISE_SLOT, p->link.ptk+32, NULL));
	assert(p->link.tx == 1 && writes == 4);
	u8 lower[6] = {4};
	assert(install(p, 1, gtk+2, lower));
	assert(p->link.group[1].rx[16] == 8 && writes == 4);
	assert(!install(p, 2, gtk+2, lower));

	/* A rekey commits only after successful transmit completion. */
	memset(p->link.pending, 3, 48);
	p->link.waiting = p->link.awaiting_ack = true;
	memcpy(p->link.gtk, gtk, sizeof(gtk));
	cedar_rekey_complete(p, false);
	assert(!cedar_rekey_pending(p) && p->link.waiting && p->link.tx == 1);
	assert(cleared(p->link.gtk, sizeof(gtk)) && writes == 4);
	p->link.awaiting_ack = true;
	memcpy(p->link.gtk, gtk, sizeof(gtk));
	cedar_rekey_complete(p, true);
	assert(!p->link.waiting && p->link.tx == 0 && writes == 5);
	assert(p->link.group[1].rx[16] == 8);

	m1[16] = 5;
	rng_error = true;
	personal_eapol(p, m1, sizeof(m1), true);
	assert(personal_failed(p) && !personal_ready(p) && !WMAC_REG(&regs, 0x814));
	assert(cleared(p->link.ptk, 48) && cleared(p->link.snonce, 32));
	personal_select(p, PERSONAL_WPA2, NULL);
	personal_reset(p);
	assert(!personal_rank(p, &ies) && cleared(p->pmk, sizeof(p->pmk)));
	personal_select(p, PERSONAL_WPA2, pmk);
	assert(personal_rank(p, &ies));
	personal_destroy(p);
	assert(cleared(p, sizeof(*p)));
	puts("WPA state checks passed");
}
