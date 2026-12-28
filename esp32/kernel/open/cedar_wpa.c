// SPDX-License-Identifier: GPL-2.0-only
/* CedarMAC personal.h for a single station using RSN PSK and CCMP-128 only. */
#include "common.h"
#include "personal.h"
#include "wmac.h"
#include "ie.h"
#include "data_header.h"
#include "sha1.h"
#include "aes_wrap.h"
#include "cedar_keys.h"

enum { EAPOL_FIXED = 99, MIC_OFFSET = 81, MAX_WRAP = 512 };
enum { M1 = 0x008a, M2 = 0x010a, M3 = 0x13ca, M4 = 0x030a,
       GROUP1 = 0x1382, GROUP2 = 0x0302 };
static const u8 station_rsn[] = {
	48,20,1,0, 0,15,172,4, 1,0,0,15,172,4, 1,0,0,15,172,2, 0,0
};

struct traffic_key {
	u64 rx[17];
	u8 tk[16];
	bool installed;
};

struct personal {
	u8 pmk[32];
	bool have_pmk;
	personal_send_t send;
	void *ctx;
	struct {
		u8 mac[6], ap[6], offer[257];
		u8 anonce[32], snonce[32], pending[48], ptk[48];
		u8 replay[8], first_m1[8], gtk[18], rsc[6];
		bool awaiting_ack, clear_reply, rekeyed;
		bool started, waiting, ready, failed;
		struct traffic_key pair, group[4];
		u64 tx;
	} link;
};

/* This profile runs a single station in one task. */
static personal_t session_store;

static unsigned big16(const u8 *v) { return v[0] * 256u + v[1]; }
static unsigned little16(const u8 *v) { return v[1] * 256u + v[0]; }
static void put16(u8 *v, unsigned n) { v[0] = n >> 8; v[1] = n; }

static bool equal_secret(const u8 *a, const u8 *b, unsigned n)
{
	volatile u8 diff = 0;
	while (n--)
		diff |= *a++ ^ *b++;
	return diff == 0;
}

static enum cedar_rule suites(const u8 **pos, const u8 *end, const u8 *wanted,
			      enum cedar_rule missing)
{
	const u8 *v = *pos;
	bool found = false;
	if (end - v < 2)
		return BAD_ELEMENT;
	unsigned n = little16(v);
	v += 2;
	if (n > (end - v) / 4)
		return BAD_ELEMENT;
	for (; n; n--, v += 4)
		found |= !memcmp(v, wanted, 4);
	*pos = v;
	return found ? CEDAR_OK : missing;
}

enum cedar_rule cedar_rsn_rule(const personal_ies_t *ies)
{
	const u8 *r = ies ? ies->rsn : NULL;
	if (!r)
		return NO_RSN;
	if (r[0] != 48 || r[1] < 18)
		return BAD_ELEMENT;
	if (memcmp(r+2, station_rsn+2, 2))
		return BAD_VERSION;
	if (memcmp(r+4, station_rsn+4, 4))
		return GROUP_CIPHER;
	const u8 *v = r+8, *end = r+2+r[1];
	enum cedar_rule rule = suites(&v, end, station_rsn+10, PAIR_CIPHER);
	if (!rule)
		rule = suites(&v, end, station_rsn+16, KEY_MGMT);
	if (rule || v == end)
		return rule;
	/* Reject profiles requiring MFPR or No Pairwise. */
	if (end-v < 2)
		return BAD_ELEMENT;
	if (little16(v) & 0x42)
		return RSN_CAPS;
	v += 2;
	if (v == end)
		return CEDAR_OK;
	if (end-v < 2 || little16(v) > (end-v-2)/16)
		return BAD_ELEMENT;
	v += 2 + 16 * little16(v);
	return (v == end || end-v == 4) ? CEDAR_OK : BAD_ELEMENT;
}

unsigned cedar_rsn_rank(const personal_ies_t *ies)
{
	return cedar_rsn_rule(ies) == CEDAR_OK ? 3 : 0;
}

unsigned personal_rank(const personal_t *p, const personal_ies_t *ies)
{
	return p && p->have_pmk ? cedar_rsn_rank(ies) : 0;
}

personal_t *personal_create(personal_mode_t mode, const u8 pmk[32], bool ft,
			    personal_send_t send, void *ctx)
{
	if (mode != PERSONAL_WPA2 || !pmk || !send || ft)
		return NULL;
	personal_t *p = &session_store;
	if (p->send)
		return NULL;
	memcpy(p->pmk, pmk, 32);
	p->have_pmk = true;
	p->send = send;
	p->ctx = ctx;
	return p;
}

void personal_reset(personal_t *p)
{
	if (!p)
		return;
	if (p->link.started)
		wmac_clear_keys(ESP32_WMAC);
	forced_memzero(&p->link, sizeof(p->link));
}

/* A failed second install can leave a live pairwise key. Revoke both
 * hardware and software state before returning to the station task. */
static void fail_link(personal_t *p)
{
	personal_reset(p);
	p->link.failed = true;
}

void personal_destroy(personal_t *p)
{
	if (p) {
		personal_reset(p);
		forced_memzero(p, sizeof(*p));
	}
}

bool personal_prepare(personal_t *p, const personal_ies_t *ies, const u8 mac[6],
		      const u8 ap[6], const u8 *ssid, size_t n)
{
	if (!mac || !ap || !ssid || !n || n > 32 || !personal_rank(p, ies))
		return false;
	personal_reset(p);
	memcpy(p->link.offer, ies->rsn, 2 + ies->rsn[1]);
	memcpy(p->link.mac, mac, 6);
	memcpy(p->link.ap, ap, 6);
	return true;
}

size_t personal_assoc_ie(const personal_t *p, u8 *dst, size_t size)
{
	if (!p || !dst || !p->link.offer[0] || size < sizeof(station_rsn))
		return 0;
	memcpy(dst, station_rsn, sizeof(station_rsn));
	return sizeof(station_rsn);
}

bool personal_associated(personal_t *p, const u8 *ies, size_t n)
{
	if (!p || !p->link.offer[0] || p->link.started)
		return false;
	p->link.started = true;
	return true;
}

static void ordered(u8 *dst, const u8 *a, const u8 *b, size_t n)
{
	bool first = memcmp(a,b,n) < 0;
	memcpy(dst, first ? a : b, n);
	memcpy(dst+n, first ? b : a, n);
}

/* Compute HMAC without modifying the MIC field in RX DMA. */
static bool mic(const u8 *key, const u8 *frame, size_t n, u8 out[16])
{
	static const u8 zeros[16];
	const u8 *v[] = { frame, zeros, frame+MIC_OFFSET+16 };
	const size_t lens[] = { MIC_OFFSET, 16, n-MIC_OFFSET-16 };
	u8 hash[20];
	int err = hmac_sha1_vector(key, 16, 3, v, lens, hash);
	if (!err)
		memcpy(out, hash, 16);
	forced_memzero(hash, sizeof(hash));
	return !err;
}

static bool reply(personal_t *p, const u8 *rx, unsigned type, const u8 *key)
{
	u8 buf[EAPOL_FIXED+sizeof(station_rsn)] = { 0 };
	unsigned n = type == M2 ? sizeof(buf) : EAPOL_FIXED;
	buf[0] = rx[0] > 2 ? 2 : rx[0];
	buf[1] = 3;
	put16(buf+2, n-4);
	buf[4] = 2;
	put16(buf+5, type == M2 ? type | (big16(rx+5) & 0x200) : type);
	memcpy(buf+9, rx+9, 8);
	if (type == M2) {
		memcpy(buf+17, p->link.snonce, 32);
		put16(buf+97, sizeof(station_rsn));
		memcpy(buf+99, station_rsn, sizeof(station_rsn));
	}
	bool ok = mic(key, buf, n, buf+MIC_OFFSET) && p->send(p->ctx, buf, n);
	forced_memzero(buf, sizeof(buf));
	cedar_eapol_log(type == M2 ? 2 : type == M4 ? 4 : 6, ok);
	return ok;
}

static void first(personal_t *p, const u8 *f)
{
	typeof(p->link) *l = &p->link;
	u8 data[76];
	cedar_eapol_log(1, true);
	if (!l->waiting || memcmp(l->anonce, f+17, 32)) {
		if (os_get_random(l->snonce, 32)) {
			fail_link(p);
			return;
		}
		memcpy(l->anonce, f+17, 32);
		memcpy(l->first_m1, f+9, 8);
		ordered(data, l->mac, l->ap, 6);
		ordered(data+12, l->snonce, l->anonce, 32);
		int err = sha1_prf(p->pmk, 32, "Pairwise key expansion", data,
				   sizeof(data), l->pending, 48);
		forced_memzero(data, sizeof(data));
		if (err) {
			fail_link(p);
			return;
		}
	}
	/* Keep the earliest M1 for this ANonce. Unauthenticated retries
	 * cannot raise the M3 lower bound or change the signed replay field. */
	if (memcmp(f+9, l->first_m1, 8) < 0)
		memcpy(l->first_m1, f+9, 8);
	l->waiting = true;
	reply(p, f, M2, l->pending);
}

/* GTK KDE and RSN element from the initial handshake. */
static const u8 *parse_kde(personal_t *p, u8 *data, size_t len, bool pair)
{
	ie_reader_t r = {data, len};
	const u8 *gtk = NULL;
	bool rsn = false;
	while (r.left) {
		if (*r.data == 221 && (r.left == 1 || r.data[1] == 0)) {
			for (size_t i=1; i<r.left; i++)
				if (r.data[i])
					return NULL;
			break;
		}
		const u8 *ie = ie_next(&r);
		if (!ie)
			return NULL;
		if (*ie == 48) {
			if (rsn || ie[1] != p->link.offer[1] ||
			    memcmp(ie, p->link.offer, 2+ie[1]))
				return NULL;
			rsn = true;
		}
		if (*ie == 221 && ie[1] >= 4 && !memcmp(ie+2, "\x00\x0f\xac\x01", 4)) {
			if (gtk || ie[1] != 22 || (ie[6] & ~7) || ie[7])
				return NULL;
			gtk = ie+6;
		}
	}
	return pair && !rsn ? NULL : gtk;
}

static bool install(personal_t *p, unsigned slot, const u8 *tk, const u8 *rsc)
{
	bool group = slot != WMAC_PAIRWISE_SLOT;
	struct traffic_key *k = group ? &p->link.group[slot] : &p->link.pair;
	u64 floor = 0;
	if (group) {
		for (int i=5; i>=0; i--)
			floor = (floor << 8) | rsc[i];
		for (unsigned i=0; i<4; i++)
			if (i != slot && p->link.group[i].installed &&
			    equal_secret(p->link.group[i].tk, tk, 16))
				return false;
	}
	bool same = k->installed && equal_secret(k->tk, tk, 16);
	bool ok = (same || wmac_set_key(ESP32_WMAC, slot, p->link.ap, WMAC_CCMP, tk, NULL))
		  && (WMAC_REG(ESP32_WMAC, 0x814) & (1u << slot));
	cedar_key_result(group, slot, ok);
	if (!ok)
		return false;
	if (!same) {
		memcpy(k->tk, tk, 16);
		k->installed = true;
		if (!group)
			p->link.tx = 0;
	}
	for (unsigned i=0; i<17; i++)
		if (!same || k->rx[i] < floor)
			k->rx[i] = floor;
	return true;
}

static void commit_pair(personal_t *p, const u8 *gtk, const u8 *rsc)
{
	typeof(p->link) *l = &p->link;

	if (!install(p, WMAC_PAIRWISE_SLOT, l->pending+32, NULL) ||
	    !install(p, gtk[0]&3, gtk+2, rsc)) {
		fail_link(p);
		return;
	}
	memcpy(l->ptk, l->pending, 48);
	forced_memzero(l->pending, 48);
	l->waiting = false;
	l->rekeyed = l->ready;
	l->ready = true;
}

bool cedar_rekey_pending(const personal_t *p)
{
	return p && p->link.awaiting_ack;
}

/* Called after the last M4 attempt under the old key. */
void cedar_rekey_complete(personal_t *p, bool acked)
{
	if (!cedar_rekey_pending(p))
		return;
	p->link.awaiting_ack = false;
	if (acked)
		commit_pair(p, p->link.gtk, p->link.rsc);
	forced_memzero(p->link.gtk, sizeof(p->link.gtk));
	forced_memzero(p->link.rsc, sizeof(p->link.rsc));
}

void personal_eapol(personal_t *p, const u8 *f, size_t len, bool encrypted)
{
	if (!p || !p->link.started || p->link.failed || !f || len < EAPOL_FIXED ||
	    cedar_rekey_pending(p) || f[0] < 1 || f[0] > 3 || f[1] != 3 || f[4] != 2)
		return;
	typeof(p->link) *l = &p->link;
	unsigned type = big16(f+5), n = big16(f+97);
	if (n > MAX_WRAP || n+EAPOL_FIXED > len || big16(f+2) != n+EAPOL_FIXED-4 ||
	    (l->ready && memcmp(f+9, l->replay, 8) <= 0))
		return;
	if ((type == M1 || (l->ready && type == (M1 | 0x0200))) && big16(f+7) == 16) {
		if (!l->ready || encrypted)
			first(p, f);
		return;
	}
	bool pair = type == M3;
	if (pair) {
		if ((!l->waiting && !l->ready) || big16(f+7) != 16 ||
		    (l->waiting && memcmp(f+9, l->first_m1, 8) <= 0) ||
		    memcmp(l->anonce, f+17, 32) ||
		    (l->ready && (l->waiting || l->rekeyed) && !encrypted))
			return;
	} else if ((type & ~0x0030u) != GROUP1 || !l->ready || !encrypted ||
		   (big16(f+7) != 0 && big16(f+7) != 16)) {
		return;
	}
	cedar_eapol_log(pair ? 3 : 5, false);
	const u8 *key = pair && l->waiting ? l->pending : l->ptk;
	u8 tag[16];
	if (n < 32 || n % 8 || !mic(key, f, n+EAPOL_FIXED, tag) ||
	    !equal_secret(tag, f+MIC_OFFSET, 16))
		return;
	u8 *plain = malloc(n-8);
	if (!plain)
		return;
	if (aes_unwrap(key+16, 16, n/8-1, f+99, plain))
		goto out;
	const u8 *gtk = parse_kde(p, plain, n-8, pair);
	if (!gtk)
		goto out;
	cedar_eapol_log(pair ? 3 : 5, true);

	if (pair) {
		/* If the first M4 was lost, respond in clear to a clear M3 retry.
		 * Repeating a completed handshake cannot roll back the GTK either. */
		l->clear_reply = !encrypted && !l->waiting;
		bool sent = reply(p, f, M4, key);
		l->clear_reply = false;
		if (!sent)
			goto out;
		if (l->waiting && l->ready) {
			memcpy(l->gtk, gtk, sizeof(l->gtk));
			memcpy(l->rsc, f+65, sizeof(l->rsc));
			l->awaiting_ack = true;
		} else if (l->waiting) {
			commit_pair(p, gtk, f+65);
			if (l->failed)
				goto out;
		}
	} else {
		if (!install(p, gtk[0]&3, gtk+2, f+65)) {
			fail_link(p);
			goto out;
		}
		/* Allow G1 retry with a new counter on a busy queue. */
		reply(p, f, GROUP2, key);
	}
	memcpy(l->replay, f+9, 8);
out:
	forced_memzero(plain, n-8);
	free(plain);
}

bool personal_ready(const personal_t *p) { return p && p->link.ready && !p->link.failed; }
bool personal_failed(const personal_t *p) { return p && p->link.failed; }
bool personal_has_ptk(const personal_t *p)
{
	return personal_ready(p) && p->link.pair.installed && !p->link.clear_reply;
}

size_t personal_encrypt(personal_t *p, u8 *f, size_t len, size_t capacity)
{
	if (!personal_has_ptk(p) || !f || len < 24 || len > capacity || capacity-len < 16 ||
	    p->link.tx >= 0xffffffffffffULL || (f[1]&0x40))
		return 0;
	size_t h = data_header_size(f);
	if (len < h+8)
		return 0;
	u64 pn = ++p->link.tx;
	u8 *iv = f+h;
	memmove(iv+8, iv, len-h);
	f[1] |= 0x40;
	iv[0] = pn;
	iv[1] = pn >> 8;
	iv[2] = 0;
	iv[3] = 0x20;
	for (unsigned i=0; i<4; i++)
		iv[4+i] = pn >> (16+i*8);
	memset(f+len+8, 0, 8);
	return len+16;
}

/* rx_unpack reports exactly 8 bytes removed for a verified CCMP MIC. */
const u8 *personal_decrypt(personal_t *p, const u8 *f, size_t h, size_t *len,
			   int64_t now, size_t stripped)
{
	if (!personal_ready(p) || !f || !len || stripped != 8 || *len < 24 || h != data_header_size(f) ||
	    *len < h+16 || *len > h+1516 || !(f[1]&0x40))
		return NULL;
	const u8 *iv = f+h;
	unsigned id = iv[3] >> 6;
	bool group = f[4]&1, qos = f[0] == 0x88;
	if (iv[2] || (iv[3]&63) != 0x20 || (!group && id) || (qos && (f[h-2]&0x80)))
		return NULL;
	struct traffic_key *k = group ? &p->link.group[id] : &p->link.pair;
	unsigned stream = qos ? f[h-2]&15 : 16;
	u64 pn = 0;
	for (int i=7; i>=4; i--)
		pn = (pn << 8) | iv[i];
	pn = (pn << 16) | little16(iv);
	if (!k->installed || pn <= k->rx[stream])
		return NULL;
	k->rx[stream] = pn;
	*len -= h+8;
	return iv+8;
}

/* Optional station paths are disabled in this profile. */
void personal_poll(void) {}
int64_t personal_blocked_until(const personal_t *p) { return 0; }
bool personal_allows_ht(const personal_t *p) { return false; }
bool personal_check_qos(personal_t *p,const u8 *f,size_t n,size_t s) { return false; }
size_t personal_encrypt_amsdu(personal_t *p,u8 *f,size_t n,size_t c) { return 0; }
bool personal_uses_pmf(const personal_t *p) { return false; }
bool personal_negotiated_pmf(const personal_t *p) { return false; }
size_t personal_protect_mgmt(personal_t *p,u8 *f,size_t n,size_t c) { return 0; }
const u8 *personal_open_mgmt(personal_t *p,const u8 *f,size_t *n,size_t s) { return NULL; }
bool personal_uses_ft(const personal_t *p) { return false; }
bool personal_ft_start(personal_t *p,const personal_ies_t *ies,const u8 ap[6]) { return false; }
bool personal_ft_authenticated(personal_t *p,const u8 *ies,size_t n) { return false; }
unsigned personal_sae_sequence(const personal_t *p) { return 0; }
size_t personal_sae_request(const personal_t *p,u8 *b,size_t n) { return 0; }
bool personal_sae_response(personal_t *p,unsigned st,const u8 *b,size_t n) { return false; }
void personal_save_sae(personal_t *p,const u8 m[6],const u8 *s,size_t n) {}
bool personal_retry_sae(personal_t *p,const u8 m[6],const u8 *s,size_t n) { return false; }
void personal_select(personal_t *p, personal_mode_t mode, const u8 key[32])
{
	if (!p)
		return;
	personal_reset(p);
	p->have_pmk = mode == PERSONAL_WPA2 && key;
	if (p->have_pmk) {
		memcpy(p->pmk, key, 32);
	} else {
		forced_memzero(p->pmk, sizeof(p->pmk));
		p->link.failed = true;
	}
}
