/* SPDX-License-Identifier: GPL-2.0 */
/*
 * PBKDF2-HMAC-SHA1 (RFC 8018, RFC 2104, FIPS 180-4) replaces the wpa_supplicant implementation.
 * Byte access on the SRAM0 stack traps and took 12 s on the board. The loop uses words
 * and precomputes both key hashes to use two compressions per round instead of four.
 */
#include <stddef.h>
#include <stdint.h>
#include <string.h>

static uint32_t don(uint32_t x, int n) { return x << n | x >> (32 - n); }

static void sikistir(uint32_t h[5], uint32_t w[16])	/* overwrites w */
{
	uint32_t a = h[0], b = h[1], c = h[2], d = h[3], e = h[4], t;
	int i;

	for (i = 0; i < 80; i++) {
		if (i >= 16)
			w[i & 15] = don(w[(i + 13) & 15] ^ w[(i + 8) & 15] ^ w[(i + 2) & 15] ^ w[i & 15], 1);
		t = don(a, 5) + e + w[i & 15];
		if (i < 20)
			t += ((b & c) | (~b & d)) + 0x5a827999;
		else if (i < 40)
			t += (b ^ c ^ d) + 0x6ed9eba1;
		else if (i < 60)
			t += ((b & c) | (b & d) | (c & d)) + 0x8f1bbcdc;
		else
			t += (b ^ c ^ d) + 0xca62c1d6;
		e = d; d = c; c = don(b, 30); b = a; a = t;
	}
	h[0] += a; h[1] += b; h[2] += c; h[3] += d; h[4] += e;
}

static void bas(uint32_t h[5])
{
	h[0] = 0x67452301; h[1] = 0xefcdab89; h[2] = 0x98badcfe; h[3] = 0x10325476; h[4] = 0xc3d2e1f0;
}

static void koy(uint32_t w[16], size_t i, uint8_t b) { w[i / 4] |= (uint32_t)b << (24 - 8 * (i & 3)); }

/* h holds state after 64 bytes of padding. The 20-byte input digest fits in one block. */
static void ozet20(const uint32_t bas_durum[5], uint32_t m[5])
{
	uint32_t w[16], h[5];
	int i;

	for (i = 0; i < 5; i++) { w[i] = m[i]; h[i] = bas_durum[i]; }
	w[5] = 0x80000000;
	for (i = 6; i < 15; i++) w[i] = 0;
	w[15] = (64 + 20) * 8;
	sikistir(h, w);
	for (i = 0; i < 5; i++) m[i] = h[i];
}

/* WPA2 passphrase of at most 63 characters and network name of at most 32 bytes each fit in one block. */
int pbkdf2_sha1(const char *parola, const uint8_t *tuz, size_t tuz_boy, int tur, uint8_t *cikti, size_t boy)
{
	uint32_t k[16] = { 0 }, w[16], ic[5], dis[5], u[5], t[5];
	size_t n = strlen(parola), i, y;
	uint32_t blok;
	int j;

	if (n > 64 || tuz_boy > 51)
		return -1;
	for (i = 0; i < n; i++) koy(k, i, parola[i]);
	bas(ic); for (i = 0; i < 16; i++) w[i] = k[i] ^ 0x36363636; sikistir(ic, w);
	bas(dis); for (i = 0; i < 16; i++) w[i] = k[i] ^ 0x5c5c5c5c; sikistir(dis, w);
	for (blok = 1, y = 0; y < boy; blok++) {
		for (i = 0; i < 16; i++) w[i] = 0;
		for (i = 0; i < tuz_boy; i++) koy(w, i, tuz[i]);
		koy(w, tuz_boy + 3, blok);
		koy(w, tuz_boy + 4, 0x80);
		w[15] = (64 + tuz_boy + 4) * 8;
		for (i = 0; i < 5; i++) u[i] = ic[i];
		sikistir(u, w);
		ozet20(dis, u);
		for (i = 0; i < 5; i++) t[i] = u[i];
		for (j = 1; j < tur; j++) {
			ozet20(ic, u);
			ozet20(dis, u);
			for (i = 0; i < 5; i++) t[i] ^= u[i];
		}
		for (i = 0; i < 20 && y < boy; i++, y++) cikti[y] = t[i / 4] >> (24 - 8 * (i & 3));
	}
	memset(k, 0, sizeof k);
	return 0;
}
