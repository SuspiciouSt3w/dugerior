/* SPDX-License-Identifier: Apache-2.0 */
/* Encrypted port for synap.c using the standard handshake
 * Noise_NNpsk0_25519_ChaChaPoly_BLAKE2b (noiseprotocol.org revision 34), fixed v1 prologue for compatibility with deployed boards.
 * Monocypher 4.0.2 primitives (BSD-2/CC0). Both peers need the same 32-byte key from the first message.
 * Each Noise message has a two-byte big-endian length and body. Transport type 0 means data, 1 means end with a status byte in replies.
 * Read the key at flash offset 0x28e064 after the network fields in word units on the instruction bus. All ff or all 00 disables the port. */
#include <errno.h>
#include <sys/klog.h>
#include <sys/mman.h>
#include <sys/random.h>
#include <sys/reboot.h>
#include <sys/time.h>
#include "monocypher.h"
#define KAYIT 0x4028e000
#define PARCA 512
typedef unsigned char u8;
static struct { u8 k[2][32]; unsigned long long n[2]; } T;	/* 0 inbound, 1 outbound */
static struct { u8 h[64], ck[64], k[32]; unsigned long long n; } E;
static u8 anahtar[32], hat[2 + 1 + PARCA + 16];

static int anahtar_oku(void)
{
	unsigned w[8], ve = ~0u, veya = 0; int i;
	for (i = 0; i < 8; i++) { w[i] = ((volatile unsigned *)(KAYIT + 100))[i]; ve &= w[i]; veya |= w[i]; }
	memcpy(anahtar, w, 32); return veya && ve != ~0u;
}
static void ozet2(u8 *c, const u8 *a, int an, const u8 *b, int bn)
{
	crypto_blake2b_ctx x; crypto_blake2b_init(&x, 64); crypto_blake2b_update(&x, a, an); crypto_blake2b_update(&x, b, bn); crypto_blake2b_final(&x, c);
}
static void hmac(u8 *c, const u8 *k, int kn, const u8 *m, int mn)
{
	u8 d[128], i; memset(d, 0x36, 128); for (i = 0; i < kn; i++) d[i] ^= k[i];
	ozet2(c, d, 128, m, mn); for (i = 0; i < 128; i++) d[i] ^= 0x36 ^ 0x5c; ozet2(c, d, 128, c, 64); crypto_wipe(d, 128);
}
static void hkdf(u8 *ck, u8 *b, u8 *c, const u8 *g, int gn)	/* update ck in place, c may be NULL */
{
	u8 s[64], t[65];
	hmac(s, ck, 64, g, gn); t[0] = 1; hmac(ck, s, 64, t, 1);
	memcpy(t, ck, 64); t[64] = 2; hmac(b, s, 64, t, 65);
	if (c) { memcpy(t, b, 64); t[64] = 3; hmac(c, s, 64, t, 65); }
	crypto_wipe(s, 64); crypto_wipe(t, 65);
}
static void kat(const u8 *v, int n) { u8 t[64]; ozet2(t, E.h, 64, v, n); memcpy(E.h, t, 64); }
static void anahtarla(const u8 *g, int n) { u8 t[64]; hkdf(E.ck, t, NULL, g, n); memcpy(E.k, t, 32); E.n = 0; crypto_wipe(t, 64); }
static void sira(u8 *s, unsigned long long n) { int i; memset(s, 0, 4); for (i = 0; i < 8; i++) s[4 + i] = n >> 8 * i; }
/* In-place ChaCha20-Poly1305 (RFC 8439) with a trailing tag. */
static void kapat(const u8 *k, unsigned long long n, const u8 *ek, int en, u8 *m, int mn)
{
	crypto_aead_ctx x; u8 s[12]; sira(s, n); crypto_aead_init_ietf(&x, k, s); crypto_aead_write(&x, m, m + mn, ek, en, m, mn); crypto_wipe(&x, sizeof x);
}
static int ac(const u8 *k, unsigned long long n, const u8 *ek, int en, u8 *m, int mn)
{
	crypto_aead_ctx x; u8 s[12]; int r; sira(s, n); crypto_aead_init_ietf(&x, k, s); r = crypto_aead_read(&x, m, m + mn, ek, en, m, mn); crypto_wipe(&x, sizeof x); return r;
}
#include "aktar.c"
static int tam_oku(int c, u8 *b, int n) { int r; while (n && (r = hat_oku(c, b, n)) > 0) { b += r; n -= r; } return n ? -1 : 0; }
static int tam_yaz(int c, const u8 *b, int n) { int r; while (n && (r = hat_yaz(c, b, n)) > 0) { b += r; n -= r; } return n ? -1 : 0; }

/* Extra 32-byte keys in /notlar/anahtarlar.bin allow per-agent access. Remove a key to revoke access. */
static int anahtar_sec(int i, u8 *a)
{
	int f, r; if (!i) { memcpy(a, anahtar, 32); return 1; }
	if ((f = open(NOTLAR "/anahtarlar.bin", O_RDONLY | O_CLOEXEC)) < 0) return 0;
	r = pread(f, a, 32, 32 * (i - 1)); close(f); return r == 32;
}
static int el_sik(int c)
{
	static const char ad[64] = "Noise_NNpsk0_25519_ChaChaPoly_BLAKE2b"; u8 a[64], b[64], g[32], o[32], *p = hat + 2; int r = -1, i;
	if (tam_oku(c, hat, 50) || hat[0] || hat[1] != 48) goto son;
	memcpy(o, p, 32);
	for (i = 0; ; i++) {
		if (i > 8 || !anahtar_sec(i, g)) goto son;
		memcpy(E.h, ad, 64); memcpy(E.ck, ad, 64); kat((u8[]){0x73,0x79,0x6e,0x61,0x70,0x4f,0x53,0x2d,0x31}, 9);
		hkdf(E.ck, a, b, g, 32); kat(a, 64); memcpy(E.k, b, 32); E.n = 0;
		kat(o, 32); anahtarla(o, 32); memcpy(b, p + 32, 16); memcpy(a, p + 32, 16);
		if (!ac(E.k, E.n, E.h, 64, a, 0)) break;
	}
	kat(b, 16);
	if (getrandom(g, 32, 0) != 32) goto son;
	crypto_x25519_public_key(p, g); kat(p, 32); anahtarla(p, 32);
	crypto_x25519(a, g, o); for (r = 0, b[0] = 0; r < 32; r++) b[0] |= a[r];
	r = -1; if (!b[0]) goto son;
	anahtarla(a, 32); kapat(E.k, E.n, E.h, 64, p + 32, 0);
	hkdf(E.ck, a, NULL, NULL, 0); memcpy(T.k[0], E.ck, 32); memcpy(T.k[1], a, 32); T.n[0] = T.n[1] = 0;
	hat[0] = 0; hat[1] = 48; r = tam_yaz(c, hat, 50);
son:
	crypto_wipe(&E, sizeof E); crypto_wipe(a, 64); crypto_wipe(b, 64); crypto_wipe(g, 32); return r;
}
/* Payload at hat + 3. */
static int yolla(int c, int tur, int n)
{
	hat[2] = tur; kapat(T.k[1], T.n[1]++, NULL, 0, hat + 2, n + 1); n += 17; hat[0] = n >> 8; hat[1] = n; return tam_yaz(c, hat, n + 2);
}
static int al(int c)	/* payload length, -1 for end, -2 for corruption or disconnect */
{
	int n; if (tam_oku(c, hat, 2)) return -2;
	n = hat[0] << 8 | hat[1]; if (n < 17 || n > PARCA + 17 || tam_oku(c, hat + 2, n) || ac(T.k[0], T.n[0]++, NULL, 0, hat + 2, n - 16)) return -2;
	return hat[2] ? -1 : n - 17;
}
static void metin(int c, const char *s) { int n; while (*s) { n = strnlen(s, PARCA); memcpy(hat + 3, s, n); if (yolla(c, 0, n)) return; s += n; } }
static void metin_sayi(int c, const char *ad, long v) { char t[16], *p = t + 15; *p = 0; do *--p = '0' + v % 10; while (v /= 10); metin(c, ad); metin(c, p); }

static void kayit(int c, int en_cok)
{	/* allocate on demand since 4 KB is almost a tenth of free memory */
	char *g = mmap(NULL, 4096, PROT_READ | PROT_WRITE, MAP_PRIVATE | MAP_ANONYMOUS, -1, 0); int n, i, k; if (g == MAP_FAILED) return;
	n = klogctl(3, g, en_cok < 4096 ? en_cok : 4096);	/* 3 reads everything without clearing */
	for (i = 0; i < n; i += k) { k = n - i < PARCA ? n - i : PARCA; memcpy(hat + 3, g + i, k); if (yolla(c, 0, k)) break; }
	munmap(g, 4096);
}
static int listele(int c, const char *yol)
{
	char g[512] __attribute__((aligned(8))); int f = open(yol, O_RDONLY | O_DIRECTORY | O_CLOEXEC), n, i;
	struct giris { unsigned long long i; long long o; unsigned short boy; unsigned char tur; char ad[]; } *e;
	if (f < 0) return 1;
	while ((n = syscall(SYS_getdents64, f, g, sizeof g)) > 0) for (i = 0; i < n; i += e->boy) { e = (void *)(g + i); if (!strncmp(e->ad,"aglar.bin",9) || !strncmp(e->ad,"anahtarlar.bin",14)) continue; metin(c, e->ad); metin(c, e->tur == 4 ? "/\n" : "\n"); }
	close(f); return 0;
}
static int dosya(int c, const char *yol)
{
	int f = open(yol, O_RDONLY | O_CLOEXEC), n; if (f < 0) return 1;
	while ((n = read(f, hat + 3, PARCA)) > 0) if (yolla(c, 0, n)) break;
	close(f); return n < 0;
}
#include "aglar.c"
static int sistem(int c, char **a, int n)
{
	struct sysinfo s; struct ifreq r = { .ifr_name = AG_ADI }; const char *k = n > 2 ? a[2] : "";
	if (!strcmp(k, "bellek")) {
		sysinfo(&s); metin_sayi(c, "total ", s.totalram * s.mem_unit / 1024); metin_sayi(c, " KB, free ", s.freeram * s.mem_unit / 1024);
		metin_sayi(c, " KB, processes ", s.procs); metin_sayi(c, ", uptime ", s.uptime); metin(c, " s\n"); return 0;
	}
	if (!strcmp(k, "ag")) {	/* driver counters and the reset history */
		char t[256]; r.ifr_data = t; if (ioctl(D.ag, SIOCDEVPRIVATE + 5, &r)) return 1;
		metin(c, t); dosya(c, ACILIS); return 0;
	}
	if (!strcmp(k, "kayit")) { kayit(c, 4096); return 0; }
	if (!strcmp(k, "surecler")) { if (ioctl(D.ag, SIOCDEVPRIVATE + 2, &r)) return 1; kayit(c, 1400); return 0; }	/* writes to the kernel log */
	if (!strcmp(k, "dizin")) return listele(c, n > 3 ? a[3] : "/");
	if (!strcmp(k, "dosya") && n > 3) return strstr(a[3],"aglar.bin") || strstr(a[3],"anahtarlar.bin") || strstr(a[3],"proc/") || strstr(a[3],"dev/") || strstr(a[3],"../") ? 1 : dosya(c, a[3]);
	if (!strcmp(k, "yeniden")) return 0;	/* run after sending the reply */
	metin(c, "sistem bellek | ag | surecler | kayit | dizin PATH | dosya PATH | yeniden\n"); return 1;
}
static void yeniden_basla(void)
{
	struct ifreq r = { .ifr_name = AG_ADI };	/* leave cleanly or the phone rejects the first request */
	ioctl(D.ag, SIOCSIFFLAGS, &r); sleep(1); umount("/notlar"); sync(); reboot(RB_AUTOBOOT);
}
/* Run queued script operations (kart.yaz, kart.ekle, kart.sil) and send their output to the client. */
#ifdef DHCP
/* Index refresh after an edit. A new request ends it, idle time finishes the job. */
static int kapi;
static void arka_bekle(pid_t p)
{
	while (!waitpid(p, NULL, WNOHANG)) {
		struct pollfd q[2] = { { kapi, POLLIN }, { A.ws, POLLIN } }; poll(q, 2, 250);
		if (q[1].revents && aktar_ileti() == 1) A.yeni = 1;
		nabiz(); iz_at();
		if (q[0].revents || A.yeni) { kill(p, SIGKILL); waitpid(p, NULL, 0); return; }
	}
}
#endif
static void sira_isle(int c)
{
	char y[32], *a[16]; int i, k, f, n, o[2]; pid_t p;
	for (i = 0; i < 1000; i++) {
		snprintf(y, sizeof y, NOTLAR "/.sira%03d", i); if ((f = open(y, O_RDONLY | O_CLOEXEC)) < 0) break;
		for (n = 0; n < (int)sizeof satir - 1 && read(f, satir + n, 1) == 1 && satir[n] != '\n'; n++);
		satir[n] = 0; k = ayir(satir, a);
#ifdef DHCP
		iz_at();
#endif
		if (k == 3 && !pipe2(o, O_CLOEXEC)) {
			temizle(); p = vfork();
			if (!p) { dup2(f, 0); dup2(o[1], 1); dup2(o[1], 2); execve("/hafiza", a, ortam); _exit(127); }
			close(o[1]); if (p > 0) { while ((k = read(o[0], hat + 3, PARCA)) > 0) yolla(c, 0, k); waitpid(p, NULL, 0); }
			close(o[0]);
		}
		close(f); unlink(y);
	}
}
static void sifreli_istek(int c)
{
	struct timeval s = { 5 }; char *a[16], *q; int n = 0, k, d = 0, g[2], o[2], artik = 0, bitti = 0, yazan = 0, erken = 0, na; pid_t p;
	setsockopt(c, SOL_SOCKET, SO_RCVTIMEO, &s, sizeof s); setsockopt(c, SOL_SOCKET, SO_SNDTIMEO, &s, sizeof s);
	if (el_sik(c)) { yaz(1, "TRACE port: wrong key or invalid request\n"); return; }
	s.tv_sec = 60; setsockopt(c, SOL_SOCKET, SO_RCVTIMEO, &s, sizeof s); setsockopt(c, SOL_SOCKET, SO_SNDTIMEO, &s, sizeof s);
	for (;;) {	/* first line holds the command, remaining text starts at hat + 3 + artik */
		if ((k = al(c)) == -2) return;
		if (k < 0) { bitti = 1; break; }
		if ((q = memchr(hat + 3, '\n', k))) artik = q - (char *)hat - 3; else artik = k;
		if (n + artik >= (int)sizeof satir) return;
		memcpy(satir + n, hat + 3, artik); n += artik;
		if (q) { artik++; break; }
	}
	satir[n] = 0; na = ayir(satir, a); if (na < 2) return;
	if (!strcmp(a[1], "sistem")) {	/* the client may omit the end message, drain available data to avoid a reset on close */
		if (na>=4 && !strcmp(a[2],"ag")) {
            if (k>artik) memmove(hat+3,hat+3+artik,k-artik);
            d=ag_komut(c,a,na,k-artik);
        } else d = sistem(c, a, na);
         hat[3] = d; yolla(c, 1, 1);
		if (!d && na > 2 && !strcmp(a[2], "yeniden")) { if (c == SANAL) aktar_tur(2); else { shutdown(c, SHUT_WR); close(c); } yeniden_basla(); }
		shutdown(c, SHUT_WR); while (read(c, hat, sizeof hat) > 0);
		return;
	}
	if (!strcmp(a[1], "yaz") || !strcmp(a[1], "ekle") || !strcmp(a[1], "degistir") || !strcmp(a[1], "sil") || !strcmp(a[1], "geri") || !strcmp(a[1], "kaydet") || !strcmp(a[1], "save") || !strcmp(a[1], "betik")) kirli = yazan = 1, adim = 0;
	if (na == 3 && (!strcmp(a[1], "kaydet") || !strcmp(a[1], "save"))) snprintf(sonnot, sizeof sonnot, "%s", a[2]);
#ifdef DHCP
	iz_is(a[1]);
	if (adim > 2 && na == 2 && (d = !strcmp(a[1], "noktalar") ? 0 : !strcmp(a[1], "cizgiler") ? 1 : -1) >= 0) {	/* ready answer, unchanged since the last edit */
		while (!bitti && al(c) >= 0);
		d = dosya(c, hazir_yol[d]); hat[3] = d; yolla(c, 1, 1); return;
	}
	d = 0;
#endif
	if (pipe2(g, O_CLOEXEC)) return;
	if (pipe2(o, O_CLOEXEC)) { close(g[0]); close(g[1]); return; }
	fcntl(g[1], F_SETPIPE_SZ, 4096); fcntl(o[1], F_SETPIPE_SZ, 4096);
	temizle();
#ifdef DHCP
	if (yazan && strcmp(a[1], "betik")) a[0] = "hizli";
#endif
	p = vfork();
	if (!p) { dup2(g[0], 0); dup2(o[1], 1); dup2(o[1], 2); if (!strcmp(a[1], "betik")) execve("/lua", a + 1, ortam); else execve("/hafiza", a, ortam); _exit(127); }
	close(g[0]); close(o[1]);
	if (p > 0) {	/* hafiza reads all input before writing. An early exit can cause EPIPE. */
		if (!bitti && k > artik) tam_yaz(g[1], hat + 3 + artik, k - artik);
		while (!bitti && (k = al(c)) >= 0) tam_yaz(g[1], hat + 3, k);
		if (!bitti && k == -2) kill(p, SIGKILL);	/* discard partial notes */
		close(g[1]); g[1] = -1;
#ifdef DHCP
		while (cikti_bekle(o[0]), (k = read(o[0], hat + 3, PARCA)) > 0) {
			if (yazan && !hat[2 + k]) { k--; erken = 1; }
			if ((k && yolla(c, 0, k)) || erken) break;
		}
		if (erken) {	/* the edit is safe, answer before the index is refreshed */
			close(o[0]); hat[3] = 0; yolla(c, 1, 1); if (c == SANAL) aktar_tur(2); arka_bekle(p); return;
		}
#else
		while ((k = read(o[0], hat + 3, PARCA)) > 0) if (yolla(c, 0, k)) break;
#endif
		close(o[0]); o[0] = -1; waitpid(p, &d, 0);
		if (strcmp(a[1], "betik")) olum = WIFSIGNALED(d) && WTERMSIG(d) == SIGKILL ? olum + 1 : 0;
		if (WIFSIGNALED(d)) metin_sayi(c, WTERMSIG(d) == SIGALRM ? "\ntimeout, stopped by signal " : "\nprogram crashed, signal ", WTERMSIG(d));
	}
	if (!strcmp(a[1], "betik")) sira_isle(c);
	if (g[1] >= 0) close(g[1]);
	if (o[0] >= 0) close(o[0]);
	hat[3] = p > 0 && WIFEXITED(d) ? WEXITSTATUS(d) : 255; yolla(c, 1, 1);
}
