/* SPDX-License-Identifier: Apache-2.0 */
/* Dugerior init is the only persistent program. Port 7777 takes a hafiza command line followed by input.
 * Each request runs /hafiza in a child and returns its output. Use the unencrypted build only in an emulator.
 * -DKENDI runs local commands while connected. -DAG brings up the network interface. */
#define _GNU_SOURCE
#include <fcntl.h>
#include <net/if.h>
#include <net/route.h>
#include <netinet/in.h>
#include <poll.h>
#include <signal.h>
#include <stdio.h>
#include <string.h>
#include <sys/ioctl.h>
#include <sys/mount.h>
#include <sys/stat.h>
#include <stdlib.h>
#include <sys/socket.h>
#include <sys/syscall.h>
#include <sys/sysinfo.h>
#include <sys/vfs.h>
#include <sys/mman.h>
#include <sys/wait.h>
#include <time.h>
#include <unistd.h>
#ifndef AG_ADI
#define AG_ADI "eth0"
#endif
#ifndef NOTLAR
#define NOTLAR "/notlar"
#endif
static char *ortam[] = { "HAFIZA_DIR=" NOTLAR, "HAFIZA_GECMIS=64",
#ifdef DIZIN
	"HAFIZA_DIZIN=" DIZIN,
#endif
	NULL };
static char satir[512];
static void yaz(int f, const char *s) { if (write(f, s, strlen(s))) {} }
static void sayi(const char *ad, long v)
{
	char t[16], *p = t + 15; *p = 0;
	do *--p = '0' + v % 10; while (v /= 10);
	yaz(1, ad); yaz(1, p);
}
static void bellek(const char *ad)
{
	struct sysinfo s;
	sysinfo(&s); yaz(1, ad); sayi(" total ", s.totalram * s.mem_unit / 1024); sayi(" free ", s.freeram * s.mem_unit / 1024); yaz(1, " KB\n");
#ifdef DOK
	yaz(1, "\1");
#endif
}
/* Release cached file entries to make room for the next program. */
static void temizle(void)
{
	struct ifreq r = { .ifr_name = AG_ADI }; int f = socket(AF_INET, SOCK_DGRAM | SOCK_CLOEXEC, 0); ioctl(f, SIOCDEVPRIVATE + 4, &r); close(f);
}
static int kos(int f, char **a)
{
	int d = 0; pid_t p; temizle(); p = vfork();
	if (!p) { dup2(f, 0); dup2(f, 1); dup2(f, 2); if (f > 2) close(f); execve("/hafiza", a, ortam); _exit(127); }
	if (p < 0) return -1;
	waitpid(p, &d, 0); return d;
}
static int ayir(char *s, char **a)
{
	int n = 1; a[0] = "hafiza";
	while (*s && n < 15) { while (*s == ' ') s++; if (!*s) break; a[n++] = s; while (*s && *s != ' ') s++; if (*s) *s++ = 0; }
	a[n] = NULL; return n;
}
static void istek(int c)
{
	char *a[16]; int n = 0;
	while (n < (int)sizeof satir - 1 && read(c, satir + n, 1) == 1 && satir[n] != '\n') n++;	/* leave the rest as input for hafiza */
	satir[n] = 0;
	if (n && satir[n - 1] == '\r') satir[n - 1] = 0;
	if (ayir(satir, a) > 1) { n = kos(c, a); if (n) { yaz(c, "\nERROR\n"); sayi("request status ", n); yaz(1, "\n"); } }
}
#ifdef YAZILIR
/* After edits, wait for 10 quiet seconds, then run kesfet and bosluklar and save the findings.
 * Use a non-Markdown file to exclude it from inference and avoid rewriting unchanged results. */
#define BULGU NOTLAR "/bulgular.txt"
#ifndef SAKIN
#define SAKIN 10	/* s */
#endif
#ifndef AGSIZ
#define AGSIZ 300	/* s */
#endif
static int olum;	/* consecutive hafiza commands killed by signal 9 */
static int kirli = 1, sakin;
static int adim;	/* idle work finished since the last edit: 1 map, 2 points, 3 lines, 4 discovery, 5 nearby notes */
static char sonnot[160];	/* note of the last kaydet, its nearby notes go out with the next reply to kaydet */
static const char *const hazir_yol[] = { NOTLAR "/.noktalar", NOTLAR "/.cizgiler" };
static int ayni(const char *x, const char *y)
{
	char g[2][256]; int a = open(x, O_RDONLY | O_CLOEXEC), b = open(y, O_RDONLY | O_CLOEXEC), n, m, r = 0;
	while (a >= 0 && b >= 0) { n = read(a, g[0], 256); m = read(b, g[1], 256); if (n < 0 || n != m || memcmp(g[0], g[1], n)) break; if (!n) { r = 1; break; } }
	if (a >= 0) close(a);
	if (b >= 0) close(b);
	return r;
}
static long simdi(void);
static int kos_birak(int f, char **a);
#ifndef DOLUYOR
#define DOLUYOR 160	/* KB */
#endif
static int bos_kb(void) { struct statfs v; return statfs(NOTLAR, &v) ? 9999 : (int)(v.f_bavail * (v.f_bsize >> 10)); }
/* Save the output of one or two commands, replacing the file only if it changed. -1 if a request interrupted it. */
static int yenile(const char *yol, char **a, char **b)
{
	char y[64]; int f, d; snprintf(y, sizeof y, "%s.yeni", yol);
	if ((f = open(y, O_WRONLY | O_CREAT | O_TRUNC | O_CLOEXEC, 0644)) < 0) return 1;
	d = kos_birak(f, a); if (!d && b) d = kos_birak(f, b);
	if (close(f) && !d) d = 1;
	if (d || ayni(y, yol)) unlink(y); else if (rename(y, yol)) d = 1;
	return d;
}
static void kendi_kesfi(void)
{
	/* The pack is append-only. Reclaim old copies at low space, allowing 32 KB since cleanup to limit flash wear. */
	static char *t[] = { "hafiza", "temizle", NULL }; static int temiz = 9999; int y = bos_kb();
	if (y < DOLUYOR && y + 32 <= temiz) {
		int d = kos_birak(-1, t); if (d == -1) { kirli = 1; sakin = simdi(); return; }
		temiz = bos_kb(); sayi("TRACE cleanup ", d); sayi(" before ", y); sayi(" after ", temiz); yaz(1, "\n");
	}
	static char *k[] = { "hafiza", "kesfet", NULL }, *b[] = { "hafiza", "bosluklar", NULL }, *h[] = { "hafiza", "dizin", "gerekirse", NULL };
	static char *n[] = { "hafiza", "noktalar", NULL }, *l[] = { "hafiza", "cizgiler", NULL };
	/* Finished steps stay done until the next edit. Abort on request and continue when idle. */
	if (!adim) {
		int e = kos_birak(-1, h); sayi("TRACE map ", e < 0 ? 999999 : e); yaz(1, "\n"); if (e < 0) { kirli = 1; sakin = simdi(); return; }
		adim = 1;
	}
	while (adim < 3) {	/* keep the two answers the map view asks for */
		int e = yenile(hazir_yol[adim - 1], adim == 1 ? n : l, NULL);
		if (e < 0) { kirli = 1; sakin = simdi(); return; }
		if (e) return;
		adim++;
	}
	if (adim < 4) {
		int d = yenile(BULGU, k, b); if (d < 0) { kirli = 1; sakin = simdi(); return; }
		adim = 4; sayi("TRACE discovery ", d); yaz(1, "\n");
	}
	if (adim > 4) return;
	if (*sonnot) {
		char *o[] = { "hafiza", "oner", sonnot, NULL };
		int d = yenile(NOTLAR "/yakin.txt", o, NULL); if (d < 0) { kirli = 1; sakin = simdi(); return; }
		sayi("TRACE nearby ", d); yaz(1, "\n"); *sonnot = 0;
	}
	adim = 5;
}
#endif
#ifdef DHCP
/* DHCP client (RFC 2131). Acquire on connect and renew at half the lease. Call dhcp() every 0.5-1 s and on packet arrival. */
static struct { unsigned char b[548]; int s, ag, durum; long an, bas; int dene, tekil, bos; unsigned no, aday, sunucu, adres; } D = { .s = -1 };
static long simdi(void) { struct timespec t; clock_gettime(CLOCK_MONOTONIC, &t); return t.tv_sec; }
static void adres_ver(int komut, unsigned a)
{
	struct ifreq r = { .ifr_name = AG_ADI };
	((struct sockaddr_in *)&r.ifr_addr)->sin_family = AF_INET; ((struct sockaddr_in *)&r.ifr_addr)->sin_addr.s_addr = a; ioctl(D.ag, komut, &r);
}
static void dhcp_ac(void)
{
	struct sockaddr_in a = { .sin_family = AF_INET, .sin_port = htons(68) }; int bir = 1;
	D.s = socket(AF_INET, SOCK_DGRAM | SOCK_NONBLOCK, 0); setsockopt(D.s, SOL_SOCKET, SO_BROADCAST, &bir, 4);
	setsockopt(D.s, SOL_SOCKET, SO_BINDTODEVICE, AG_ADI, sizeof AG_ADI); if (bind(D.s, (void *)&a, sizeof a)) yaz(1, "dhcp: bind failed\n");
}
static void dhcp_yolla(int tur)
{
	struct sockaddr_in h = { .sin_family = AF_INET, .sin_port = htons(67), .sin_addr.s_addr = INADDR_BROADCAST };
	struct ifreq r = { .ifr_name = AG_ADI }; unsigned char *b = D.b, *p = b + 240;
	memset(b, 0, 300); b[0] = 1; b[1] = 1; b[2] = 6; memcpy(b + 4, &D.no, 4); b[10] = D.tekil ? 0 : 0x80;	/* alternate broadcast and unicast replies in case the phone drops one */
	ioctl(D.ag, SIOCGIFHWADDR, &r); memcpy(b + 28, r.ifr_hwaddr.sa_data, 6);
	memcpy(b + 236, "\x63\x82\x53\x63\x35\x01", 6); p = b + 242; *p++ = tur;
	if (tur == 3) { *p++ = 50; *p++ = 4; memcpy(p, &D.aday, 4); p += 4; *p++ = 54; *p++ = 4; memcpy(p, &D.sunucu, 4); p += 4; }
	memcpy(p, "\x0c\x08" "dugerior" "\x37\x02\x01\x03\xff", 15); sendto(D.s, b, 300, 0, (void *)&h, sizeof h);
}
#ifdef YAZILIR
static void yeniden_basla(void);
/* Connected with no reply for 10 s. Log counters on the first failure and reboot with a fallback MAC after three.
 * This can clear a stale phone association. If no fallback remains (0), the 300 s rule still applies. */
static void veri_yok(void)
{
	struct ifreq r = { .ifr_name = AG_ADI }; char *k = (char *)D.b; int f;
	r.ifr_data = k; *k = 0; D.bos++;
	if (!ioctl(D.ag, SIOCDEVPRIVATE + 5, &r)) { yaz(1, "TRACE no data: "); yaz(1, k); }
	if (D.bos == 1 && (f = open(NOTLAR "/ag-ariza.txt", O_WRONLY | O_CREAT | O_TRUNC | O_CLOEXEC, 0644)) >= 0) { yaz(f, k); fsync(f); close(f); }
	if (D.bos == 3 && (f = ioctl(D.ag, SIOCDEVPRIVATE + 6, &r)) > 0) { sayi("TRACE backup identity ", f); yaz(1, "\n"); yeniden_basla(); }
}
#else
static void veri_yok(void) { }
#endif
static void dhcp(void)
{
	struct ifreq r = { .ifr_name = AG_ADI }; long t = simdi(); int n;
	ioctl(D.ag, SIOCGIFFLAGS, &r);
	if (!(r.ifr_flags & IFF_RUNNING)) { if (D.adres) { adres_ver(SIOCSIFADDR, 0); D.adres = 0; yaz(1, "TRACE link down\n"); } D.durum = 0; D.an = 0; D.bas = 0; return; }
	if (!D.bas) { D.bas = t; D.no = D.no * 1103515245 + 12345 + t; }	/* keep the same ID throughout the connection to accept late replies */
	while ((n = recv(D.s, D.b, sizeof D.b, 0)) > 0) {
		unsigned char *p = D.b + 240, *son = D.b + n, tur = 0; unsigned maske = htonl(0xffffff00), sure = 0, sun = 0, gec = 0;
		if (n < 244 || D.b[0] != 2 || memcmp(D.b + 4, &D.no, 4) || memcmp(D.b + 236, "\x63\x82\x53\x63", 4)) continue;
		while (p < son && *p != 255) {
			if (!*p) { p++; continue; }
			if (p + 2 > son || p + 2 + p[1] > son) break;
			if (*p == 53 && p[1] == 1) tur = p[2];
			if (p[1] >= 4) switch (*p) { case 1: memcpy(&maske, p + 2, 4); break; case 3: memcpy(&gec, p + 2, 4); break;
				case 51: memcpy(&sure, p + 2, 4); sure = ntohl(sure); break; case 54: memcpy(&sun, p + 2, 4); }
			p += 2 + p[1];
		}
		if (tur == 2 && D.durum == 1) { memcpy(&D.aday, D.b + 16, 4); D.sunucu = sun; D.durum = 2; D.dene = 0; D.an = 0; }
		else if (tur == 5 && D.durum == 2) {
			if (D.adres != D.aday) {
				unsigned char *q = (void *)&D.aday; D.adres = D.aday; adres_ver(SIOCSIFADDR, D.adres); adres_ver(SIOCSIFNETMASK, maske);
				struct rtentry y = { .rt_flags = RTF_UP | RTF_GATEWAY }; y.rt_dst.sa_family = y.rt_genmask.sa_family = y.rt_gateway.sa_family = AF_INET;
				((struct sockaddr_in *)&y.rt_gateway)->sin_addr.s_addr = gec; if (gec) ioctl(D.ag, SIOCADDRT, &y);
				yaz(1, "TRACE address"); for (n = 0; n < 4; n++) sayi(n ? "." : " ", q[n]); bellek("");
			}
			D.bos = 0; D.durum = 3; if (sure < 120) sure = 120; if (sure > 86400) sure = 86400; D.an = t + sure / 2; break;
		} else if (tur == 6) { D.durum = 0; D.an = 0; }
	}
	if (t < D.an) return;
	if (D.durum == 2 && D.dene++ < 4) { dhcp_yolla(3); D.an = t + 3; return; }
	if (!D.adres && t - D.bas >= 10) { veri_yok(); ioctl(D.ag, SIOCDEVPRIVATE + 3, &r); D.bas = 0; D.durum = 0; D.an = t + 3; return; }	/* connected without traffic */
	if (D.durum == 1) D.tekil ^= 1;
	D.durum = 1; dhcp_yolla(1); D.an = t + 2;
}
#endif
#ifdef DHCP
#include "iz.h"
#endif
#ifdef SIFRELI
#include "sifreli.c"
#endif
#ifdef YAZILIR
/* Like kos(), abort and return -1 on an incoming local or relay request. hafiza builds the new index separately so the old one survives. */
#ifndef DHCP
static int kapi;
#endif
static int kos_birak(int f, char **a)
{
	int d = 0; pid_t p; temizle(); p = vfork();
	if (!p) { if (f >= 0) { dup2(f, 1); dup2(f, 2); } execve("/hafiza", a, ortam); _exit(127); }
	if (p < 0) return 1;
	while (!waitpid(p, &d, WNOHANG)) {
		struct pollfd q[2] = { { kapi, POLLIN }, { A.ws, POLLIN } }; poll(q, 2, 250);
		if (q[1].revents) { if (aktar_ileti() == 1) A.yeni = 1; q[1].revents = A.yeni; }	/* late frames of a finished session do not count */
		nabiz(); iz_at();
		if (q[0].revents || q[1].revents || (A.ws < 0 && A.kurulu && D.adres && simdi() >= A.an)) {	/* reconnecting beats idle work */ kill(p, SIGKILL); waitpid(p, &d, 0); return -1; }
	}
	return d;
}
#endif
#ifdef DHCP
/* The network is in sight but does not hear two attempts. Only a chip reset helps. After three such resets in a row the cause is elsewhere. */
static int sagir_mi(void)
{
	char t[256] = "", *p; struct ifreq r = { .ifr_name = AG_ADI }; r.ifr_data = t;
	return IZ[4] < 3 && !ioctl(D.ag, SIOCDEVPRIVATE + 5, &r) && (p = strstr(t, " deaf ")) && atoi(p + 6) >= 2;
}
#endif
int main(void)
{
	int s, c, v = 2048;
	struct sockaddr_in a = { .sin_family = AF_INET, .sin_port = htons(7777) };
	struct ifreq r = { .ifr_name = "lo", .ifr_flags = IFF_UP };
	bellek("\nTRACE boot");
	signal(SIGPIPE, SIG_IGN);
#if defined(SIFRELI) && defined(DHCP)
	isik_baslat();
#endif
#ifdef HOG	/* simulate the board's memory limit for diagnostics */
	memset(mmap(NULL, HOG, PROT_READ | PROT_WRITE, MAP_PRIVATE | MAP_ANONYMOUS, -1, 0), 1, HOG);
#endif
#ifdef YAZILIR
	v = mount("mtd:notlar", "/notlar", "jffs2", MS_NOATIME, NULL); sayi("TRACE notes partition ", v ? 1 : 0); bellek(""); v = 2048;
#ifdef DHCP
	iz_ac();
#endif
#endif
	s = socket(AF_INET, SOCK_STREAM, 0); ioctl(s, SIOCSIFFLAGS, &r);
	setsockopt(s, SOL_SOCKET, SO_RCVBUF, &v, 4); setsockopt(s, SOL_SOCKET, SO_SNDBUF, &v, 4); v = 1; setsockopt(s, SOL_SOCKET, SO_REUSEADDR, &v, 4);
#ifdef AG
	strcpy(r.ifr_name, AG_ADI); memset(&r.ifr_ifru, 0, sizeof r.ifr_ifru);
#ifndef DHCP
	((struct sockaddr_in *)&r.ifr_addr)->sin_family = AF_INET; ((struct sockaddr_in *)&r.ifr_addr)->sin_addr.s_addr = htonl(0x0a00020f); ioctl(s, SIOCSIFADDR, &r);
#endif
	memset(&r.ifr_ifru, 0, sizeof r.ifr_ifru); r.ifr_flags = IFF_UP; ioctl(s, SIOCSIFFLAGS, &r);
#endif
#ifdef SIFRELI
	if (!anahtar_oku()) { yaz(1, "TRACE no key, port closed\n"); for (;;) sleep(60); }
#endif
	if (bind(s, (void *)&a, sizeof a) || listen(s, 3)) yaz(1, "listen failed\n");
	bellek("TRACE listening");
#ifdef YAZILIR
	kapi = s;
#endif
#ifdef KENDI
	static const char *k[] = { "durum", "ara bellek", "oku harita-1", "komsular harita-1", "oner harita-1", "noktalar", KENDI NULL };
	int b = socket(AF_INET, SOCK_STREAM, 0); a.sin_addr.s_addr = htonl(INADDR_LOOPBACK); connect(b, (void *)&a, sizeof a); c = accept(s, NULL, NULL);
	bellek("TRACE connected");
	for (int i = 0; k[i]; i++) { char *w[16];
		if (*k[i] == '>') {	/* TCP carries the command, text and reply */
			int b2 = socket(AF_INET, SOCK_STREAM, 0), n; connect(b2, (void *)&a, sizeof a); int c2 = accept(s, NULL, NULL);
			yaz(1, "## "); yaz(1, k[i]); yaz(1, "\n"); yaz(b2, k[i] + 1); shutdown(b2, SHUT_WR); istek(c2); close(c2);
			while ((n = read(b2, satir, sizeof satir)) > 0) if (write(1, satir, n)) {}
			close(b2); bellek("## done"); continue;
		} strcpy(satir, k[i]); yaz(1, "## "); yaz(1, k[i]); yaz(1, "\n"); ayir(satir, w); sayi("## done ", kos(1, w)); bellek(""); }
	close(b); close(c); yaz(1, "TRACE all done\n");
#endif
	for (;;) {
#ifdef DHCP
		struct pollfd p[3] = { { s, POLLIN }, { D.s, POLLIN }, { A.ws, POLLIN } };
		if (D.s < 0) { D.ag = s; dhcp_ac(); continue; }
		iz_at(); iz_is("bos");
		dhcp();
#ifdef SIFRELI
        ag_tur(simdi(),D.adres!=0);
#endif
        poll(p, 3, A.yeni ? 0 : 1000); aktar_bak(p[2].revents);
		if (!(p[0].revents & POLLIN)) {
#ifdef YAZILIR
			/* Recover with a clean restart (13 s) after AGSIZ seconds offline or three consecutive out-of-memory kills. */
			static long agli; if (D.adres || !agli) agli = simdi();
			if (D.adres) IZ[4] = 0;
			int sagir = !D.adres && simdi() - agli >= 10 && sagir_mi();
			if (sagir) IZ[4]++;
			if (sagir || simdi() - agli >= AGSIZ || (olum >= 3 && simdi() - sakin >= 5)) {	/* save the reason when running without a serial console */
				const char *n = olum >= 3 ? "TRACE recovery: memory\n" : sagir ? "TRACE recovery: radio\n" : "TRACE recovery: offline\n"; int f = open(NOTLAR "/toparlan.txt", O_WRONLY | O_CREAT | O_TRUNC | O_CLOEXEC, 0644);
				yaz(1, n); if (f >= 0) { yaz(f, n + 6); fsync(f); close(f); } yeniden_basla();
			}
			if (kirli && D.adres && (A.ws >= 0 || !A.kurulu) && simdi() - sakin >= SAKIN) { kirli = 0; kendi_kesfi(); }
#endif
			continue;
		}
#endif
		c = accept(s, NULL, NULL); if (c < 0) { sleep(1); continue; } 
#ifdef SIFRELI
		sifreli_istek(c); crypto_wipe(&T, sizeof T);
#ifdef DHCP
		istek_bitti();
#endif
#else
		istek(c);
#endif
		shutdown(c, SHUT_WR); close(c); bellek("TRACE request");
#if defined(YAZILIR) && defined(DHCP)
		sakin = simdi();
#endif
	}
}
