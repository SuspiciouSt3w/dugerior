/* SPDX-License-Identifier: Apache-2.0 */
/* Dugerior Lua 5.4 (MIT) with direct hardware access. Read scripts from standard input or a file.
 * Without an MMU the program has kernel-level access to all memory and hardware. */
#define _GNU_SOURCE
#include <errno.h>
#include <fcntl.h>
#include <signal.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/klog.h>
#include <sys/syscall.h>
#include <sys/sysinfo.h>
#include <time.h>
#include <unistd.h>
#include "lua.h"
#include "lauxlib.h"
#include "lualib.h"
static volatile unsigned *adr(lua_State *L, int i)
{
	unsigned a = (unsigned)luaL_checkinteger(L, i); luaL_argcheck(L, !(a & 3), i, "address must be a multiple of 4"); return (volatile unsigned *)a;
}
static int bak(lua_State *L)	/* kart.bak(address [, count]) -> words */
{
	volatile unsigned *a = adr(L, 1); int n = luaL_optinteger(L, 2, 1), i;
	luaL_argcheck(L, n > 0 && n <= 64, 2, "1..64"); luaL_checkstack(L, n, NULL); for (i = 0; i < n; i++) lua_pushinteger(L, a[i]); return n;
}
static int koy(lua_State *L) { *adr(L, 1) = (unsigned)luaL_checkinteger(L, 2); __sync_synchronize(); return 0; }
static int bekle(lua_State *L) { long ms = luaL_checkinteger(L, 1); struct timespec t = { ms / 1000, ms % 1000 * 1000000 }; fflush(stdout); nanosleep(&t, NULL); return 0; }
static int bellek(lua_State *L) { struct sysinfo s; sysinfo(&s); lua_pushinteger(L, s.freeram * s.mem_unit); lua_pushinteger(L, s.totalram * s.mem_unit); lua_pushinteger(L, s.uptime); return 3; }
static int cagri(lua_State *L)	/* kart.cagri(number, ...) invokes a raw Linux system call and passes strings as pointers */
{
	long a[7] = { 0 }; int i, n = lua_gettop(L); luaL_argcheck(L, n >= 1 && n <= 7, 1, "at most 6 arguments");
	for (i = 0; i < n; i++) a[i] = lua_type(L, i + 1) == LUA_TSTRING ? (long)lua_tostring(L, i + 1) : (long)luaL_checkinteger(L, i + 1);
	a[0] = syscall(a[0], a[1], a[2], a[3], a[4], a[5], a[6]); lua_pushinteger(L, a[0]); if (a[0] >= 0) return 1; lua_pushstring(L, strerror(errno)); return 2;
}
static int kayit(lua_State *L) { luaL_Buffer b; char *p = luaL_buffinitsize(L, &b, 4096); int n = klogctl(3, p, 4096); luaL_pushresultsize(&b, n < 0 ? 0 : n); return 1; }
/* ESP32 GPIO direction 0x3ff44020/2c, output 0x3ff44004/10, input 0x3ff4403c/40, function 0x3ff44530, separate IO_MUX table. */
static const unsigned char mux[40] = { 0x44,0x88,0x40,0x84,0x48,0x6c,0x60,0x64,0x68,0x54,0x58,0x5c,0x34,0x38,0x30,0x3c,0x4c,0x50,0x70,0x74,0x78,0x7c,0x80,0x8c,0,0x24,0x28,0x2c,0,0,0,0,0x1c,0x20,0x14,0x18,0x04,0x08,0x0c,0x10 };
#define Y(a) (*(volatile unsigned *)(a))
static int pin(lua_State *L)	/* kart.pin(no) reads, kart.pin(no, 0 or 1) drives an output */
{
	int n = luaL_checkinteger(L, 1), k = n > 31, d; unsigned b = 1u << (n & 31);
	luaL_argcheck(L, n >= 0 && n < 40 && mux[n], 1, "no such pin"); luaL_argcheck(L, n < 6 || n > 11, 1, "6-11 connect to flash");
	if (lua_isnoneornil(L, 2)) {
		if (!(Y(k ? 0x3ff4402c : 0x3ff44020) & b)) Y(0x3ff49000 + mux[n]) = (Y(0x3ff49000 + mux[n]) & ~0x7000u) | 0x2200;
		lua_pushinteger(L, !!(Y(k ? 0x3ff44040 : 0x3ff4403c) & b)); return 1;
	}
	d = lua_isboolean(L, 2) ? lua_toboolean(L, 2) : luaL_checkinteger(L, 2) != 0; luaL_argcheck(L, n < 34, 1, "34-39 are input only");
	Y(0x3ff49000 + mux[n]) = (Y(0x3ff49000 + mux[n]) & ~0x7000u) | 0x2a00; Y(0x3ff44530 + 4 * n) = 0x100;
	Y((k ? 0x3ff44014 : 0x3ff44008) + (d ? 0 : 4)) = b; Y(k ? 0x3ff44030 : 0x3ff44024) = b; return 0;
}
/* Queue kart.yaz("name", text), kart.ekle("name", text) and kart.sil("name") for hafiza after the script exits. Each operation supports undo.
 * Two programs cannot fit at once. Each queue file starts with a command line followed by text. Ignore partial files. */
static int siraya(lua_State *L, const char *is, int metinli)
{
	static const char gec[] = "/notlar/.sira.yeni"; size_t m = 0, u, b; char y[32]; int i = 0, f; const char *a = luaL_checklstring(L, 1, &u), *t = metinli ? luaL_checklstring(L, 2, &m) : "";
	luaL_argcheck(L, u && u < 160 && !strpbrk(a, " \t\r\n"), 1, "note name must have no spaces");
	do snprintf(y, sizeof y, "/notlar/.sira%03d", i); while (!access(y, F_OK) && ++i < 1000);
	if ((f = open(gec, O_WRONLY | O_CREAT | O_TRUNC | O_CLOEXEC, 0600)) < 0) return luaL_error(L, "queue failed: %s", strerror(errno));
	b = strlen(is); i = write(f, is, b) == (ssize_t)b && write(f, a, u) == (ssize_t)u && write(f, "\n", 1) == 1 && write(f, t, m) == (ssize_t)m;
	if (close(f) || !i || rename(gec, y)) { unlink(gec); return luaL_error(L, "queue failed: %s", strerror(errno)); }
	return 0;
}
static int yaz(lua_State *L) { return siraya(L, "yaz ", 1); }
static int ekle(lua_State *L) { return siraya(L, "ekle ", 1); }
static int sil(lua_State *L) { return siraya(L, "sil ", 0); }
/* /notlar/.not16/0000, 0001... store consecutive [path length, text length, checksum] path text checksum records. The latest record wins.
 * Text length 0xffffffff means deleted. Scripts read directly and write via kart.yaz. */
static int yol_uyar(const char *y, int u, const char *a, int m)
{
	int b = m > 3 && !memcmp(a + m - 3, ".md", 3) ? m : m + 3;	/* "name", "folder/name" or with ".md" */
	if (u < b || memcmp(y + u - b, a, m) || memcmp(y + u - 3, ".md", 3)) return 0;
	return u == b ? 2 : y[u - b - 1] == '/' && !memchr(a, '/', m);
}
static int paket(lua_State *L, const char *a, int m, unsigned bas, unsigned boy)	/* Without a, fill the top table with {path = size}. Otherwise push text and return 1. */
{
	char y[256]; unsigned h[3], no, bn = 0, by = 0, bb = 0; int f, iyi = 0, u, k; off_t yer; luaL_Buffer b;
	for (no = 0;; no++) {
		snprintf(y, sizeof y, "/notlar/.not16/%04u", no); if ((f = open(y, O_RDONLY | O_CLOEXEC)) < 0) break;
		for (yer = 8; pread(f, h, 12, yer) == 12 && h[0] < sizeof y && pread(f, y, h[0], yer + 12) == (int)h[0]; yer += 16 + h[0] + (h[1] == ~0u ? 0 : h[1])) {
			if (!a) { lua_pushlstring(L, y, h[0]); if (h[1] == ~0u) lua_pushnil(L); else lua_pushinteger(L, h[1]); lua_rawset(L, -3); }
			else if ((u = yol_uyar(y, h[0], a, m)) && u >= iyi) { iyi = u; bn = no; by = yer + 12 + h[0]; bb = h[1]; }
		}
		close(f);
	}
	if (!a) return no > 0;
	if (!no) {	/* unpacked notes */
		snprintf(y, sizeof y, "/notlar/%s%s", a, m > 3 && !memcmp(a + m - 3, ".md", 3) ? "" : ".md"); if ((f = open(y, O_RDONLY | O_CLOEXEC)) < 0) return 0;
		by = 0; bb = lseek(f, 0, SEEK_END);
	} else {
		if (!iyi || bb == ~0u) return 0;
		snprintf(y, sizeof y, "/notlar/.not16/%04u", bn); if ((f = open(y, O_RDONLY | O_CLOEXEC)) < 0) return 0;
	}
	if (bas > bb) bas = bb;
	if (boy < bb - bas) bb = boy; else bb -= bas;
	by += bas; lua_gc(L, LUA_GCCOLLECT); luaL_buffinitsize(L, &b, bb);	/* collect old notes before memory pressure kills the script */
	k = pread(f, luaL_buffaddr(&b), bb, by); close(f); luaL_pushresultsize(&b, k < 0 ? 0 : k); return 1;
}
static int oku(lua_State *L) { size_t m; const char *a = luaL_checklstring(L, 1, &m); luaL_argcheck(L, m && m < 200, 1, "note name"); if (!paket(L, a, m, luaL_optinteger(L, 2, 0), luaL_optinteger(L, 3, -1))) lua_pushnil(L); return 1; }	/* kart.oku("name" [, start, size]) -> text or nil, start is zero-based */
static int notlar(lua_State *L) { lua_newtable(L); paket(L, NULL, 0, 0, 0); return 1; }	/* kart.notlar() -> {["folder/name.md"] = bytes} */
static const luaL_Reg isler[] = { {"oku", oku}, {"notlar", notlar}, {"yaz", yaz}, {"ekle", ekle}, {"sil", sil}, {"bak", bak}, {"koy", koy}, {"bekle", bekle}, {"bellek", bellek}, {"cagri", cagri}, {"kayit", kayit}, {"pin", pin}, {NULL, NULL} };
static int calis(lua_State *L)
{
	static const luaL_Reg k[] = { {"_G", luaopen_base}, {"table", luaopen_table}, {"string", luaopen_string}, {"math", luaopen_math}, {"io", luaopen_io}, {NULL, NULL} };
	char **v = lua_touserdata(L, 1); int i;
	for (i = 0; k[i].name; i++) { luaL_requiref(L, k[i].name, k[i].func, 1); lua_pop(L, 1); }
	luaL_newlib(L, isler); lua_setglobal(L, "kart");
	lua_newtable(L); for (i = 1; v[1] && v[1 + i]; i++) { lua_pushstring(L, v[1 + i]); lua_rawseti(L, -2, i); } lua_setglobal(L, "arg");
	if (luaL_loadfilex(L, v[1] && strcmp(v[1], "-") ? v[1] : NULL, "t")) return lua_error(L);
	lua_gc(L, LUA_GCINC, 120, 200, 8); lua_call(L, 0, 0); return 0;
}
int main(int c, char **v)
{
	int r; const char *s = getenv("SURE"); alarm(s ? atoi(s) : 50);	/* keep a stuck script from blocking the port */
	lua_State *L = luaL_newstate(); if (!L) { puts("out of memory"); return 1; }
	(void)c; lua_pushcfunction(L, calis); lua_pushlightuserdata(L, v); r = lua_pcall(L, 1, 0, 0);
	if (r) { fflush(stdout); printf("error: %s\n", lua_tostring(L, -1)); }
	fflush(stdout); return r != 0;
}
