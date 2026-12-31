/* SPDX-License-Identifier: Apache-2.0 */
/* The board connects out to the relay without opening a port on the local router.
 * Set /notlar/aktarma.txt to "HOST PORT ID" to enable WebSocket over HTTP (RFC 6455).
 * The relay carries the same Noise stream as port 7777. Each message has a type (1 start, 0 data, 2 end), session number to reject late messages, and payload.
 * A separate process cost 30 KB. On session start sifreli_istek(SANAL) uses this transport for reads and writes. */
#include <arpa/inet.h>
#include <sys/random.h>
#include <sys/time.h>
#include "nabiz.h"
#define SANAL -7
/* -DISIK=2 drives the on-board light: on only while the relay answers probes. */
#ifdef ISIK
#if ISIK != 2
#error "only GPIO2 has its IO_MUX address here"
#endif
static void isik_baslat(void)
{
	volatile unsigned *mux = (void *)0x3ff49040;
	*(volatile unsigned *)0x3ff4400c = 1u << ISIK;
	*mux = (*mux & ~0x7000u) | 0x2a00;
	*(volatile unsigned *)(0x3ff44530 + 4 * ISIK) = 0x100;
	*(volatile unsigned *)0x3ff44024 = 1u << ISIK;
}
static void isik(unsigned sure)
{
	struct ifreq r = { .ifr_name = AG_ADI };
	r.ifr_data = (void *)&sure;
	ioctl(D.ag, SIOCDEVPRIVATE + 7, &r);
}
#else
#define isik_baslat() ((void)0)
#define isik(sure) ((void)(sure))
#endif
static struct { int ws, bas, son, yeni, no, yeni_no; long an, duydu, yokla, ilk, canli; int kademe, kurulu; unsigned char b[1032], g[600]; } A = { .ws = -1 };
static void aktar_kapat(const char *s) { if (A.ws >= 0) { close(A.ws); A.ws = -1; } isik(0); A.yeni = 0; A.an = simdi() + 15; yaz(1, "TRACE relay: "); yaz(1, s); yaz(1, "\n"); }
static int ws_oku(void *v, int n) { char *p = v; int r; while (n) { if (A.ws < 0) return -1; if ((r = read(A.ws, p, n)) <= 0) { aktar_kapat("disconnected"); return -1; } p += r; n -= r; } return 0; }
static int ws_yaz(const void *v, int n) { const char *p = v; int r; while (n) { if (A.ws < 0) return -1; if ((r = write(A.ws, p, n)) <= 0) { aktar_kapat("disconnected"); return -1; } p += r; n -= r; } return 0; }
static unsigned coz(const char *ad)	/* DNS (RFC 1035), A records only */
{
	struct in_addr v; struct sockaddr_in s = { .sin_family = AF_INET, .sin_port = htons(53), .sin_addr.s_addr = htonl(0x01010101) };
	int f, n, i, k, dene; unsigned char *p, *b = A.b; struct timeval t = { 3 };
	if (inet_aton(ad, &v)) return v.s_addr;
	f = socket(AF_INET, SOCK_DGRAM, 0); setsockopt(f, SOL_SOCKET, SO_RCVTIMEO, &t, sizeof t); if (connect(f, (void *)&s, sizeof s)) { close(f); return 0; };
	for (dene = 0; dene < 3; dene++) {
		unsigned char no[2]; if (getrandom(no, 2, 0) != 2) break;
		memset(b, 0, 12); b[0] = no[0]; b[1] = no[1]; b[2] = 1; b[5] = 1; p = b + 12;
		for (const char *a = ad; *a;) { k = strcspn(a, "."); if (!k || k > 63) { close(f); return 0; }; *p++ = k; memcpy(p, a, k); p += k; a += k; if (*a) a++; }
		memcpy(p, "\0\0\1\0\1", 5); p += 5; k = p - b; if (write(f, b, k) != k) continue;
		if ((n = read(f, b, 512)) < k || b[0] != no[0] || b[1] != no[1]) continue;
		for (i = b[6] << 8 | b[7], p = b + k; i-- && p < b + n;) {
			while (p < b + n && *p && *p < 192) p += *p + 1;
			p += p < b + n && *p ? 2 : 1; if (p + 10 > b + n) break;
			k = p[8] << 8 | p[9]; if (p[1] == 1 && k == 4 && p + 14 <= b + n) { memcpy(&v, p + 10, 4); close(f); return v.s_addr; }
			p += 10 + k;
		}
	}
	close(f); return 0;
}
/* Payload at A.g + 8 (592 bytes max). Mandatory client frame masking provides no privacy. */
static int cerceve(int is, int n)
{
	unsigned char *p = A.g + 8, m[4]; int i, u = n < 126 ? 2 : 4; if (getrandom(m, 4, 0) != 4) return -1;
	for (i = 0; i < n; i++) p[i] ^= m[i & 3];
	memcpy(p - 4, m, 4); p -= 4 + u; p[0] = 0x80 | is; if (u == 2) p[1] = 0x80 | n; else { p[1] = 0x80 | 126; p[2] = n >> 8; p[3] = n; }
	return ws_yaz(p, u + 4 + n);
}
static int aktar_tur(int t) { A.g[8] = t; A.g[9] = A.no; return cerceve(2, 2); }
static int aktar_ileti(void)	/* Read one frame. Return type 0, 1 or 2, -1 on disconnect, 9 otherwise. Data in A.b[bas..son) */
{
	unsigned char h[4]; int is, n; A.bas = A.son = 0; if (ws_oku(h, 2)) return -1;
	is = h[0] & 15; n = h[1]; if (n == 126) { if (ws_oku(h + 2, 2)) return -1; n = h[2] << 8 | h[3]; } else if (n > 126) n = 9999;
	if (n > (int)sizeof A.b || !(h[0] & 0x80) || is == 8) { aktar_kapat("peer closed"); return -1; }
	if (ws_oku(A.b, n)) return -1;
	if (is == 10 && n == sizeof A.yokla && A.ilk >= 0 &&
	    !memcmp(A.b, &A.yokla, n)) {
		long yas = simdi() - A.yokla;
		A.ilk = -1;	/* a late answer still proves the socket, it only cannot light the pin */
		if (isik_yanar(1, !!D.adres, yas)) {
			A.duydu = A.yokla;
			isik(ISIK_OMUR - yas);
		}
	}
	if (is == 9 && n < 126) { memcpy(A.g + 8, A.b, n); return cerceve(10, n) ? -1 : 9; }
	if (is != 2 || n < 2) return 9;
	if (A.b[0] == 1) { A.yeni_no = A.b[1]; return 1; }
	if (A.b[1] != A.no) return 9;
	A.bas = 2; A.son = n; return A.b[0];
}
static void nabiz(void);
static int hat_oku(int c, void *v, int n)
{
	int r; if (c != SANAL) return read(c, v, n);
	while (A.bas == A.son) {
		if (A.yeni) return 0;
		for (int i = 0; ; i++) {	/* a client that vanished ends its session, not the relay link */
			struct pollfd q = { A.ws, POLLIN }; if (A.ws < 0 || i > 20) return -1;
			if (poll(&q, 1, 1000)) break;
			iz_at(); nabiz();
		}
		r = aktar_ileti(); if (r == 1) A.yeni = 1; if (r && r != 9) return 0; }
	if (n > A.son - A.bas) n = A.son - A.bas;
	memcpy(v, A.b + A.bas, n); A.bas += n; return n;
}
static int hat_yaz(int c, const void *v, int n)
{
	if (c != SANAL) return write(c, v, n);
	if (n > 590) n = 590;
	A.g[8] = 0; A.g[9] = A.no; memcpy(A.g + 10, v, n); return cerceve(2, n + 2) ? -1 : n;
}
static int aktar_ac(void)
{
	static const char h64[] = "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/"; char ayar[200], *ad, *kapi, *kim, *p = (char *)A.g; unsigned char r[16];
	struct sockaddr_in s = { .sin_family = AF_INET }; struct timeval t = { 8 }; int n, k = 0, f = open(NOTLAR "/aktarma.txt", O_RDONLY | O_CLOEXEC); A.kurulu = 0; if (f < 0) { A.an = simdi() + 5; return 0; }
	n = read(f, ayar, sizeof ayar - 1); close(f); if (n <= 0) return -1; ayar[n] = 0;
	ad = strtok(ayar, " \r\n"); kapi = strtok(NULL, " \r\n"); kim = strtok(NULL, " \r\n"); if (!kim || strlen(ad) > 100 || strlen(kim) > 64) return -1;
	while (*kapi >= '0' && *kapi <= '9') k = k * 10 + *kapi++ - '0';
	A.kurulu = 1; s.sin_port = htons(k); if (!(s.sin_addr.s_addr = coz(ad)) || getrandom(r, 16, 0) != 16) return -1;
	A.ws = socket(AF_INET, SOCK_STREAM | SOCK_CLOEXEC, 0); setsockopt(A.ws, SOL_SOCKET, SO_SNDTIMEO, &t, sizeof t); t.tv_sec = 20; setsockopt(A.ws, SOL_SOCKET, SO_RCVTIMEO, &t, sizeof t);
	k = 4096; setsockopt(A.ws, SOL_SOCKET, SO_RCVBUF, &k, 4); setsockopt(A.ws, SOL_SOCKET, SO_SNDBUF, &k, 4);
	if (connect(A.ws, (void *)&s, sizeof s)) return -1;
	p = stpcpy(p, "GET /kart/"); p = stpcpy(p, kim); p = stpcpy(p, " HTTP/1.1\r\nHost: "); p = stpcpy(p, ad);
	p = stpcpy(p, "\r\nUpgrade: websocket\r\nConnection: Upgrade\r\nSec-WebSocket-Version: 13\r\nSec-WebSocket-Key: ");
	for (n = 0; n < 21; n++) *p++ = h64[r[n % 16] & 63];
	p = stpcpy(p, "A==\r\n\r\n"); if (ws_yaz(A.g, p - (char *)A.g) || ws_oku(ayar, 12) || memcmp(ayar, "HTTP/1.1 101", 12)) return -1;
	for (k = n = 0; k < 4; ) { char c; if (++n > 4000 || ws_oku(&c, 1)) return -1; k = c == "\r\n\r\n"[k] ? k + 1 : c == '\r'; }
	A.duydu = A.ilk = -1; A.yokla = simdi() - NABIZ; yaz(1, "TRACE relay connected\n"); return 0;
}
static void sifreli_istek(int c);
/* A request blocks the main loop. Do not count that time as silence. */
static void istek_bitti(void) { A.canli = simdi(); if (A.ilk >= 0) A.ilk = A.canli; }
/* Only a matching pong proves liveness. Age it from send time so a
 * buffered reply cannot relight the pin after a long request. */
static int canli(long t)
{
	return A.ws >= 0 && D.adres && A.duydu >= 0 && t - A.duydu < ISIK_OMUR;
}
static void nabiz(void)
{
	long t = simdi();
	if (A.ws < 0) return;
	if (!D.adres || (A.ilk >= 0 && t - A.ilk >= KOPUK)) {
		aktar_kapat("no reply");
		return;
	}
	if (!nabiz_vakti(t - A.yokla)) return;
	A.yokla = t;
	if (A.ilk < 0) A.ilk = t;
	memcpy(A.g + 8, &t, sizeof t);
	if (cerceve(9, sizeof t) && A.ws >= 0) aktar_kapat("probe failed");
}
/* Wait for program output while still answering and sending probes, so a long request neither darkens the light nor hides a dead link.
 * Once other data is queued the answers behind it are out of reach. Stop probing then. */
static void cikti_bekle(int f)
{
	int bak = 1; unsigned char h;
	for (;;) {
		struct pollfd q[2] = { { f, POLLIN }, { bak ? A.ws : -1, POLLIN } };
		if (poll(q, 2, 1000) < 0) return;
		iz_at();
		if (q[0].revents) return;
		if (q[1].revents) { if (recv(A.ws, &h, 1, MSG_PEEK | MSG_DONTWAIT) == 1 && (h & 15) == 2) bak = 0; else aktar_ileti(); }
		if (bak) nabiz();
	}
}
/* An address without traffic never triggered recovery before: the lease outlived the association. */
static void toparla(void)
{
	struct ifreq r = { .ifr_name = AG_ADI }; long t = simdi();
	if (!D.adres || !A.kurulu || canli(t)) { A.canli = t; if (canli(t)) A.kademe = 0; return; }
	if (!tazele_vakti(1, t - A.canli, A.kademe)) return;
	A.canli = t; if (A.kademe < 3) A.kademe++; yaz(1, "TRACE address but no traffic, reconnect\n"); ioctl(D.ag, SIOCDEVPRIVATE + 3, &r);
}
static void aktar_bak(int hazir)	/* in the main loop, hazir indicates pending ws data */
{
	long t = simdi();
	if (A.ws < 0) {
		toparla();
		if (D.adres && t >= A.an && aktar_ac()) aktar_kapat("connection failed");
		nabiz();
		return;
	}
	if (!D.adres) { aktar_kapat("link down"); return; }
	if (hazir && !A.yeni && aktar_ileti() == 1)	/* a session already announced owns the next frame */
		 A.yeni = 1;
	while (A.yeni) { A.yeni = 0; A.no = A.yeni_no; A.bas = A.son = 0; sifreli_istek(SANAL); crypto_wipe(&T, sizeof T); istek_bitti(); if (A.ws >= 0) aktar_tur(2); sakin = simdi(); bellek("TRACE relay request"); }
	nabiz(); toparla();
}
