/* SPDX-License-Identifier: Apache-2.0 */
/* Included by hafiza.c with -DLUA_KART. The card block of a note is a Lua table that the memory core itself runs:
 * when a note is saved, read or used in discovery. No library, file or hardware access. A step limit stops loops and
 * a fixed budget stops memory growth, so a bad card can only fail its own check. */
#include "lua.h"
#ifndef LK_BUTCE
#define LK_BUTCE 24576      /* bytes one Lua state may hold */
#endif
#define LK_ADIM 20000       /* Lua instructions per card */
/* Lua objects live in whole pages that go back to the kernel when the state closes. Plain free() would keep them,
 * and the write that follows needs that room. Small blocks reuse a list per size, large ones get their own pages. */
enum { LK_SAYFA = 4096, LK_ON = 16, LK_KUCUK = 1024 };
static struct { size_t dolu, tepe, yer; char *sayfa; void *bos[LK_KUCUK / 16 + 1]; char hata[128]; } lk;
static void *lk_sayfa(size_t b) { void *q = mmap(NULL, b, PROT_READ | PROT_WRITE, MAP_PRIVATE | MAP_ANONYMOUS, -1, 0); return q == MAP_FAILED ? NULL : q; }
static void lk_say(size_t arti) { lk.dolu += arti; if (lk.dolu > lk.tepe) lk.tepe = lk.dolu; }
static void *lk_yeni(size_t b) {
    if (b > LK_KUCUK) {
        b = (b + LK_SAYFA - 1) & ~(size_t)(LK_SAYFA - 1); if (lk.dolu + b > LK_BUTCE) return NULL;
        void *q = lk_sayfa(b); if (q) lk_say(b); return q;
    }
    size_t k = (b + 15) / 16; void *q = lk.bos[k];
    if (q) { lk.bos[k] = *(void **)q; return q; }
    if (!lk.sayfa || lk.yer + k * 16 > LK_SAYFA) {
        if (lk.dolu + LK_SAYFA > LK_BUTCE) return NULL;
        char *y = lk_sayfa(LK_SAYFA); if (!y) return NULL;
        lk_say(LK_SAYFA); *(char **)y = lk.sayfa; lk.sayfa = y; lk.yer = LK_ON;
    }
    q = lk.sayfa + lk.yer; lk.yer += k * 16; return q;
}
static void lk_birak(void *p, size_t b) {
    if (b > LK_KUCUK) { b = (b + LK_SAYFA - 1) & ~(size_t)(LK_SAYFA - 1); munmap(p, b); lk.dolu -= b; }
    else { size_t k = (b + 15) / 16; *(void **)p = lk.bos[k]; lk.bos[k] = p; }
}
static void *lk_al(void *u, void *p, size_t e, size_t y) {
    (void)u; if (!p) e = 0;
    if (!y) { if (e) lk_birak(p, e); return NULL; }
    if (e && (e + 15) / 16 == (y + 15) / 16) return p;
    if (e > LK_KUCUK && y > LK_KUCUK && (e + LK_SAYFA - 1) / LK_SAYFA == (y + LK_SAYFA - 1) / LK_SAYFA) return p;
    void *q = lk_yeni(y); if (!q) return e && y < e ? p : NULL;   /* Lua expects a shrink to succeed */
    if (e) { memcpy(q, p, e < y ? e : y); lk_birak(p, e); }
    return q;
}
static void lk_kapat(lua_State *L) {
    lua_close(L);
    for (char *y; (y = lk.sayfa); ) { lk.sayfa = *(char **)y; munmap(y, LK_SAYFA); }
    memset(lk.bos, 0, sizeof lk.bos); lk.dolu = 0;
}
static void lk_dur(lua_State *L, lua_Debug *d) { (void)d; lua_pushstring(L, "too many steps"); lua_error(L); }
typedef struct { const char *s; size_t n; } LkOku;
static const char *lk_oku(lua_State *L, void *u, size_t *n) { LkOku *o = u; (void)L; if (!o->n) return NULL; *n = o->n; o->n = 0; return o->s; }
static int lk_liste;
static int lk_v(lua_State *L);
static int lk_rel(lua_State *L);
static int lk_yerel, lk_siki;     /* no other notes; a missing value is an error instead of nil */
static lua_State *lk_ac(void) {
    lk.tepe = 0; lk.hata[0] = 0;
    lua_State *L = lua_newstate(lk_al, NULL); if (!L) return NULL;
    lua_sethook(L, lk_dur, LUA_MASKCOUNT, LK_ADIM);
    return L;
}
static void lk_not_et(lua_State *L) { const char *h = lua_type(L, -1) == LUA_TSTRING ? lua_tostring(L, -1) : "error"; snprintf(lk.hata, sizeof lk.hata, "%s", h); lua_settop(L, 0); }
/* Leave the card table on the stack. Its globals are v, which reads the values of another note's card, and rel. */
static int lk_yukle(lua_State *L, const char *s, size_t n) {
    LkOku o = { s, n };
    if (lua_load(L, lk_oku, &o, "=card", "t")) return 0;
    lua_createtable(L, 0, 2); lua_pushcfunction(L, lk_v); lua_setfield(L, -2, "v"); lua_pushcfunction(L, lk_rel); lua_setfield(L, -2, "rel");
    lua_pushvalue(L, -1); lua_setfield(L, LUA_REGISTRYINDEX, "env");
    if (!lua_setupvalue(L, -2, 1)) lua_pop(L, 1);
    return !lua_pcall(L, 0, 1, 0) && lua_type(L, -1) == LUA_TTABLE;
}
/* Run the check of the card on top. 1 holds, 0 fails, -1 no check, -2 error (text in lk.hata, stack emptied). */
static int lk_calistir(lua_State *L) {
    lua_getfield(L, -1, "check");
    if (lua_type(L, -1) != LUA_TFUNCTION) { lua_pop(L, 1); return -1; }
    lua_pushvalue(L, -2);
    if (lua_pcall(L, 1, 1, 0)) { lk_not_et(L); return -2; }
    int r = lua_toboolean(L, -1); lua_pop(L, 1); return r;
}
/* A condition may say speed as well as n.speed: names the card's own globals lack come from its table. */
static void lk_yalin(lua_State *L) {
    lua_getfield(L, LUA_REGISTRYINDEX, "env"); lua_createtable(L, 0, 1);
    lua_pushvalue(L, -3); lua_setfield(L, -2, "__index"); lua_setmetatable(L, -2); lua_pop(L, 1);
}
/* Load card text. With r, also run its check when that needs no other note. Returns the error or NULL. */
static const char *lk_dene(const char *s, size_t n, int *r) {
    lua_State *L = lk_ac(); if (!L) return "out of memory";
    int iyi = lk_yukle(L, s, n); if (!iyi) lk_not_et(L);
    else if (r) { lk_yerel = 1; lk_yalin(L); *r = lk_calistir(L); lk_yerel = 0; }
    lk_kapat(L); return iyi ? NULL : lk.hata;
}
/* Raw start of note i. Returns the card text inside b, or NULL. */
static char *lk_blok(uint32_t i, char *b, size_t boy, size_t *n) {
    Oku o; if (!oku_ac(&o, N(i))) return NULL;
    size_t u = N(i)->boy < boy - 1 ? N(i)->boy : boy - 1; int iyi = pread_hepsi(o.f, b, u, (off_t)ofset);
    if (o.f != yol_fd) close(o.f);
    if (!iyi) return NULL;
    b[u] = 0; char *p = b, *z;
    if (!strncmp(p, "---\n", 4)) { p = strstr(p + 3, "\n---\n"); if (!p) return NULL; p += 5; }
    while (*p == '\n' || *p == ' ') p++;
    if (strncmp(p, "```lua dugerior\n", 16) || !(z = strstr(p, "\n}\n```"))) return NULL;
    p += 16; *n = (size_t)(z + 2 - p); return p;
}
enum { LK_BAS = 3072 };
static char *lk_tampon;      /* card text buffer of a longer job, free again once Lua has compiled the card */
static int lk_yok(lua_State *L) { lua_pushstring(L, "no value "); lua_pushvalue(L, 2); lua_concat(L, 2); return lua_error(L); }
static void lk_sik(lua_State *L) { lua_createtable(L, 0, 1); lua_pushcfunction(L, lk_yok); lua_setfield(L, -2, "__index"); lua_setmetatable(L, -2); }
static int lk_kart(lua_State *L, uint32_t i) {
    char *b = lk_tampon ? lk_tampon : ac(LK_BAS); size_t n = 0; char *p = lk_blok(i, b, LK_BAS, &n); int r = p ? lk_yukle(L, p, n) : -1;
    if (b != lk_tampon) kapat(b, LK_BAS);
    if (r == 1 && lk_siki) lk_sik(L); return r;
}
static int lk_v(lua_State *L) {
    if (lk_yerel) { lua_pushstring(L, "v: runs when the note is read"); return lua_error(L); }
    if (lk_liste && !nn) yol_listesi();
    const char *ad = lua_tostring(L, 1); int i = ad ? bag_bul(ad) : -1;
    if (i < 0 || lk_kart(L, (uint32_t)i) != 1) { lua_settop(L, 0); lua_pushstring(L, "v: that note has no card"); return lua_error(L); }
    return 1;
}
/* rel("≠", "note", function(n, m) return ... end): a relation that is active only while its condition holds. */
static int lk_rel(lua_State *L) {
    lua_settop(L, 3);
    if (lua_type(L, 1) != LUA_TSTRING || lua_type(L, 2) != LUA_TSTRING || lua_type(L, 3) != LUA_TFUNCTION) { lua_settop(L, 0); lua_pushstring(L, "rel needs a sign, a note name and a function"); return lua_error(L); }
    lua_createtable(L, 3, 0);
    for (int i = 1; i <= 3; i++) { lua_pushvalue(L, i); lua_rawseti(L, 4, i); }
    return 1;
}
enum { LK_REL = 6, LK_BILINMIYOR = -2, LK_YOK = -1 };
typedef struct { int r, b, tur; char ad[YOL]; } LkRel;
/* Relation k of the card at index 1: 1 active, 0 inactive, LK_BILINMIYOR (reason in lk.hata), LK_YOK no such line. */
static void lk_iliski(lua_State *L, int k, LkRel *o) {
    char ad[4] = { 'i', 'f', (char)('0' + k), 0 }; const char *s;
    lua_settop(L, 1); o->r = LK_YOK; o->b = -1;
    lua_pushstring(L, ad); lua_rawget(L, 1); if (lua_type(L, 2) != LUA_TTABLE) return;
    for (int i = 1; i <= 3; i++) lua_rawgeti(L, 2, i);
    if (lua_type(L, 3) != LUA_TSTRING || lua_type(L, 4) != LUA_TSTRING || lua_type(L, 5) != LUA_TFUNCTION) return;
    s = lua_tostring(L, 3); o->tur = !strcmp(s, "=") ? ES : !strcmp(s, "≈") ? KISMI : !strcmp(s, "≠") ? ZIT : BAG;
    if (o->tur == BAG) return;
    snprintf(o->ad, sizeof o->ad, "%s", lua_tostring(L, 4)); o->r = LK_BILINMIYOR; o->b = bag_bul(o->ad);
    if (o->b < 0) { snprintf(lk.hata, sizeof lk.hata, "no such note"); return; }
    lua_pushvalue(L, 1); int d = lk_kart(L, (uint32_t)o->b);
    if (d < 0) { snprintf(lk.hata, sizeof lk.hata, "that note has no card"); return; }
    if (!d || lua_pcall(L, 2, 1, 0)) { lk_not_et(L); return; }
    if (lua_type(L, -1) != LUA_TBOOLEAN) { snprintf(lk.hata, sizeof lk.hata, "the condition is not a comparison"); return; }
    o->r = lua_toboolean(L, -1);
}
static const char *const LK_IM[] = { "-", "=", "≈", "≠" }, *const LK_NE[] = { "unknown", "", "inactive", "active" };
/* Evaluate relation k of note i in a state of its own, so one bad condition cannot spoil the next. */
static void lk_rel_bak(uint32_t i, int k, LkRel *o) {
    o->r = LK_YOK; lua_State *L = lk_ac(); if (!L) return;
    lk_siki = 1; if (lk_kart(L, i) == 1) { lk_yalin(L); lk_iliski(L, k, o); } lk_siki = 0; lk_kapat(L);
}
static int lk_sina(uint32_t i) {
    lua_State *L = lk_ac(); if (!L) return LK_YOK;
    int r = lk_kart(L, i); if (!r) { lk_not_et(L); r = -2; } else if (r == 1) { lk_yalin(L); r = lk_calistir(L); }
    lk_kapat(L); return r;
}
/* Which parts the card text of note i has: bit 0 check, bits 1..6 relations. */
static unsigned lk_var(const char *p) {
    unsigned v = strstr(p, "check") != NULL;
    for (const char *z = p; (z = strstr(z, "rel(")); z += 4) {
        const char *q = z; while (q > p && (q[-1] == ' ' || q[-1] == '=')) q--;
        if (q - p > 3 && q[-3] == 'i' && q[-2] == 'f' && q[-1] >= '1' && q[-1] <= '0' + LK_REL) v |= 1u << (q[-1] - '0');
    }
    return v;
}
static char *lk_metin(uint32_t i, char *b) { size_t n; char *p = lk_blok(i, b, LK_BAS, &n); if (p) p[n] = 0; return p; }
static void lk_goster(uint32_t i) {
    char *b = ac(LK_BAS), *p = lk_metin(i, b); unsigned v = p ? lk_var(p) : 0; lk_tampon = b;
    if (v & 1) { int r = lk_sina(i); if (r == -2) printf("check: error, %s\n", lk.hata); else if (r >= 0) printf("check: %s\n", r ? "holds" : "FAILS"); }
    for (int k = 1; k <= LK_REL; k++) if (v >> k & 1) {
        LkRel o; lk_rel_bak(i, k, &o); if (o.r == LK_YOK) continue;
        printf("relation: %s %s %s", LK_IM[o.tur], o.ad, LK_NE[o.r + 2]); if (o.r < 0) printf(", %s", lk.hata); putchar('\n');
    }
    lk_tampon = NULL; kapat(b, LK_BAS);
    if (getenv("HAFIZA_OLC")) fprintf(stderr, "lua: peak %lu bytes\n", (unsigned long)lk.tepe);
}
/* Before discovery: collect the relations that are active now. */
static void lk_kosullar(void) {
    char *b = lk_tampon = ac(LK_BAS); nkosul = 0; Bag y[KOSUL]; uint32_t n = 0;
    for (uint32_t i = 0; i < nn && n < KOSUL; i++) {
        char *p = lk_metin(i, b); unsigned v = p ? lk_var(p) >> 1 : 0;
        for (int k = 1; v && n < KOSUL; k++, v >>= 1) if (v & 1) {
            LkRel o; lk_rel_bak(i, k, &o); if (o.r == 1 && o.b != (int)i) y[n++] = (Bag){ (uint16_t)i, (uint16_t)o.b, (uint16_t)o.tur, 0 };
        }
    }
    lk_tampon = NULL; kapat(b, LK_BAS); memcpy(kosul, y, n * sizeof *y); nkosul = n;
}
/* Exact values: millionths in 64 bits, read from the card text without Lua. Moves *p past the line it used. */
static int lk_deger(const char **p, const char **ad, int *u, int64_t *d) {
    while (**p) {
        const char *s = *p, *y = strchr(s, '\n'), *q, *a; *p = y ? y + 1 : s + strlen(s);
        while (*s == ' ') s++;
        for (a = q = s; (*q >= 'a' && *q <= 'z') || (*q >= 'A' && *q <= 'Z') || *q == '_' || (*q >= '0' && *q <= '9'); q++) {}
        if (q == a || q - a > 32) continue;
        *ad = a; *u = (int)(q - a); while (*q == ' ') q++; if (*q++ != '=') continue;
        while (*q == ' ') q++; int eksi = *q == '-', h = 0, k = -1; if (eksi) q++;
        int64_t t = 0; for (; (*q >= '0' && *q <= '9') || (*q == '.' && k < 0 && h); q++) if (*q == '.') k = 0; else { if (h++ > 15 || k == 6) break; t = t * 10 + (*q - '0'); if (k >= 0) k++; }
        while (*q == ' ' || *q == ',') q++;
        if (!h || !k || (*q && *q != '\n')) continue;
        for (k = k < 0 ? 0 : k; k < 6; k++) t *= 10;
        *d = eksi ? -t : t; return 1;
    }
    return 0;
}
static const char *lk_sayi(int64_t d, char *b) {     /* b holds 28 bytes */
    uint64_t m = d < 0 ? -(uint64_t)d : (uint64_t)d; unsigned k = (unsigned)(m % 1000000); int n = snprintf(b, 28, "%s%llu", d < 0 ? "-" : "", (unsigned long long)(m / 1000000));
    if (k) { n += snprintf(b + n, (size_t)(28 - n), ".%06u", k); while (b[n - 1] == '0') b[--n] = 0; }
    return b;
}
/* Last seen results of checks and relations, so discovery can say what changed whichever note caused it. */
#define LK_DURUM ".kosul"
enum { LK_KAYIT = 480 };
typedef uint32_t LkKayit;                             /* hash, with result + 2 in the two low bits */
static struct { LkKayit *e, *y; int ne, ny; } ld;
static const char *lk_once(uint32_t i, int k, const char *hedef, int r, const char *const *ne) {
    if (!ld.y || ld.ny == LK_KAYIT) return NULL;
    uint32_t h = ozet(M(AD|i)) * 31 + (uint32_t)k; for (; *hedef; hedef++) h = h * 31 + (unsigned char)*hedef;
    h &= ~3u; ld.y[ld.ny++] = h | (uint32_t)(r + 2);
    for (int j = 0; j < ld.ne; j++) if ((ld.e[j] & ~3u) == h) return (int)(ld.e[j] & 3) != r + 2 ? ne[ld.e[j] & 3] : NULL;
    return NULL;
}
static void lk_durum_ac(void) {
    ld.e = ac(2 * LK_KAYIT * sizeof(LkKayit)); ld.y = ld.e + LK_KAYIT; ld.ne = ld.ny = 0;
    int f = open(tam_yol(LK_DURUM), O_RDONLY | O_NOFOLLOW); if (f < 0) return;
    ssize_t r = read(f, ld.e, LK_KAYIT * sizeof(LkKayit)); close(f); ld.ne = r > 0 ? (int)((size_t)r / sizeof(LkKayit)) : 0;
}
/* Written after the output, and only when a result changed, to spare the flash. A lost write costs one report. */
static void lk_durum_kapat(void) {
    size_t n = (size_t)ld.ny * sizeof(LkKayit);
    if (ld.ne != ld.ny || memcmp(ld.e, ld.y, n)) {
        char y[sizeof kok + 16]; snprintf(y, sizeof y, "%s", tam_yol(LK_DURUM ".yeni")); fflush(stdout);
        if (!ld.ny) unlink(tam_yol(LK_DURUM));
        else {
            int f = open(y, O_WRONLY | O_CREAT | O_TRUNC | O_NOFOLLOW, 0644), iyi = f >= 0 && yaz_hepsi(f, ld.y, n);
            if (f >= 0 && close(f)) iyi = 0;
            if (!iyi || rename(y, tam_yol(LK_DURUM))) unlink(y);
        }
    }
    kapat(ld.e, 2 * LK_KAYIT * sizeof(LkKayit)); ld.e = ld.y = NULL;
}
static const char *const LK_CNE[] = { "error", "", "FAILS", "holds" };
static void lk_bitir(const char *once) { if (once) printf("\tchanged, was %s", once); putchar('\n'); }
typedef struct { char ad[32]; int64_t az, cok; uint16_t iaz, icok, n, bu; } LkAlan;
/* Discovery over values: checks, conditional relations, ranges, and notes joined by = that disagree. */
static void lk_kesfet(uint32_t tek) {
    enum { ALAN = 4032 / sizeof(LkAlan) };
    char *b = lk_tampon = ac(LK_BAS), s1[28], s2[28]; LkAlan *t = ac(ALAN * sizeof *t); int nt = 0; LkRel o;
    if (tek == nn) lk_durum_ac();
    for (uint32_t i = 0; i < nn; i++) {
        char *p = lk_metin(i, b); if (!p) continue;
        const char *z = p, *ad; int u; int64_t d; unsigned v = lk_var(p);
        if (!(R(i)->bayrak & GIZLI)) while (lk_deger(&z, &ad, &u, &d)) {
            int j = 0; while (j < nt && (strncmp(t[j].ad, ad, (size_t)u) || (u < 32 && t[j].ad[u]))) j++;
            if (j == nt) { if (nt == ALAN) continue; nt++; memset(&t[j], 0, sizeof *t); memcpy(t[j].ad, ad, (size_t)u); }
            LkAlan *a = &t[j];
            if (!a->n || d < a->az) { a->az = d; a->iaz = (uint16_t)i; }
            if (!a->n || d > a->cok) { a->cok = d; a->icok = (uint16_t)i; }
            a->n++; a->bu |= tek == i;
        }
        if (tek != nn && tek != i) continue;
        if (v & 1) {
            int r = lk_sina(i); const char *e = r == LK_YOK ? NULL : lk_once(i, 0, "", r, LK_CNE);
            if (r == 0) { printf("check\t%s\tFAILS", M(AD|i)); lk_bitir(e); }
            else if (r == -2) { printf("check\t%s\terror, %s", M(AD|i), lk.hata); lk_bitir(e); }
            else if (e) { printf("check\t%s\tholds", M(AD|i)); lk_bitir(e); }
        }
        for (int k = 1; k <= LK_REL; k++) if (v >> k & 1) {
            lk_rel_bak(i, k, &o); if (o.r == LK_YOK) continue;
            printf("relation\t%s %s %s\t%s", M(AD|i), LK_IM[o.tur], o.ad, LK_NE[o.r + 2]); if (o.r < 0) printf(", %s", lk.hata);
            if (o.r == 1 && o.b >= 0) for (uint32_t q = 0; q < nb; q++) { Bag g = bag_ham(q); if (((g.a == i && g.b == o.b) || (g.b == i && g.a == o.b)) && g.tur != BAG && g.tur != o.tur) { printf(", but a note says %s", LK_IM[g.tur]); break; } }
            lk_bitir(lk_once(i, o.tur, o.ad, o.r, LK_NE));
        }
    }
    for (int j = 0; j < nt; j++) {
        LkAlan *a = &t[j]; if (a->n < 3 || (tek != nn && !a->bu)) continue;
        printf("range\t%.32s\t%u notes\t", a->ad, a->n);
        if (a->az == a->cok) printf("all %s\n", lk_sayi(a->az, s1));
        else { printf("lowest %s in %s\t", lk_sayi(a->az, s1), M(AD|a->iaz)); printf("highest %s in %s\n", lk_sayi(a->cok, s1), M(AD|a->icok)); }
    }
    kapat(t, ALAN * sizeof *t);
    for (uint32_t j = 0; j < nb; j++) {
        Bag g = bag_al(j); if (g.tur != ES || (tek != nn && tek != g.a && tek != g.b)) continue;
        lua_State *L = lk_ac(); if (!L) break;
        int ortak = 0, ayri = 0, cek = 0; char ilk[36] = ""; s1[0] = s2[0] = 0;
        if (lk_kart(L, g.a) == 1 && lk_kart(L, g.b) == 1) {
            for (int k = 1; k <= 2; k++) { lua_getfield(L, k, "check"); cek += lua_type(L, -1) == LUA_TFUNCTION; lua_pop(L, 1); }
            for (lua_pushnil(L); lua_next(L, 1); lua_pop(L, 1)) {
                if (lua_type(L, -1) != LUA_TNUMBER || lua_type(L, -2) != LUA_TSTRING) continue;
                lua_pushvalue(L, -2); lua_rawget(L, 2);
                if (lua_type(L, -1) == LUA_TNUMBER) {
                    ortak++;
                    if (!lua_rawequal(L, -1, -2)) {
                        printf("value\t%s = %s\tbut %s differs\n", M(AD|g.a), M(AD|g.b), lua_tostring(L, -3));
                        if (!ayri++) { snprintf(ilk, sizeof ilk, "%s", lua_tostring(L, -3)); snprintf(s1, sizeof s1, "%s", lua_tostring(L, -2)); snprintf(s2, sizeof s2, "%s", lua_tostring(L, -1)); }
                    }
                }
                lua_pop(L, 1);
            }
        }
        lk_kapat(L);
        int x = cek == 2 ? lk_sina(g.a) : -1, y = cek == 2 ? lk_sina(g.b) : -1, ters_ = x >= 0 && y >= 0 && x != y;
        if (!ayri && !ters_) continue;
        printf("suggest\t%s ≠ %s\t", M(AD|g.a), M(AD|g.b));
        if (ayri) printf("%d of %d shared values differ, %s %s and %s%s", ayri, ortak, ilk, s1, s2, ters_ ? "; " : "");
        if (ters_) printf("checks disagree, %s and %s", LK_CNE[x + 2], LK_CNE[y + 2]);
        puts(" (a suggestion, nothing written)");
    }
    lk_tampon = NULL; kapat(b, LK_BAS);
    if (tek == nn) lk_durum_kapat();
}
