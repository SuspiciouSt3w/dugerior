/* SPDX-License-Identifier: Apache-2.0 */
/* Included by hafiza.c. "kaydet NOTE" turns one short request into a finished note: Lua card, result values,
 * relation signs, score and text, written as ONE change with one undo number. Each input line is a letter,
 * a space and a value:
 *   s summary   c condition   r result   e evidence   n next   x rerun
 *   v key=number [key=number...]     f Lua condition over the card, such as n.speed < n.limit
 *   i = note CONDITION               relation that is active only while the Lua condition holds, n is this card and
 *                                    m the other one: i ! run-2 n.loss < m.loss   (signs = ~ !, "i - note" removes it)
 *   l = note | l ~ note (≈) | l ! note (≠) | l - note (plain link)
 *   t worked | failed | fast | slow  the user's own reaction, moves one score
 * A check that ran on new values scores the trial itself: basari 5 when it holds, -5 when it fails. Reactions move that by 2.
 *   b                                everything after this line is appended as text
 * Fields left out keep their old value. Nothing is written when any part is wrong. */
enum { KU = 4080, KU_ALAN = 2040, KU_LINK = 12, KU_DEGER = 24, KU_KOSUL = 6 };
static const char *const KU_AD[] = { "summary", "condition", "result", "evidence", "next", "rerun" };
static const char KU_HARF[] = "scrnex";       /* order below maps to KU_AD */
static const unsigned char KU_YER[] = { 0, 1, 2, 4, 3, 5 };
/* Lives on the stack of kaydet_komut: as static data it would cost every command one more memory page. */
struct kayit {
    char *a, *e, *k;                          /* request fields, start of the old note, new header and card */
    const char *alan[6], *is, *dn[KU_DEGER], *dv[KU_DEGER], *bag[KU_LINK + KU_KOSUL], *kad[KU_KOSUL], *kis[KU_KOSUL];
    unsigned char btur[KU_LINK + KU_KOSUL], bvar[KU_LINK + KU_KOSUL], ktur[KU_KOSUL];
    int nd, nb, nk, kn, fd, govde;
    int tepki[2];                             /* basari, hiz: 1, -1 or 0 */
    int sonuc, onceki;                        /* check on the new and old values: 1, 0, or -1 when it did not run */
    uint32_t boy; uint64_t oz;
};
static struct kayit *kup;
#define ku (*kup)
static void ku_son(const char *b, const char *s) { if (ku.fd >= 0) { close(ku.fd); unlink(gyeni); } son(b, s); }
static void ku_ekle(const char *s, size_t n) {
    if ((size_t)ku.kn + n >= KU) ku_son("%s", "header and card exceed 4 KB");
    if (ku.k == (char *)met && (size_t)ku.kn + n >= sizeof met) {
        ku.k = ac(KU); memcpy(ku.k, met, (size_t)ku.kn);
    }
    memcpy(ku.k + ku.kn, s, n); ku.kn += (int)n; ku.k[ku.kn] = 0;
}
static void ku_yaz(const char *s) { ku_ekle(s, strlen(s)); }
static void ku_cik(const void *p, size_t n) {
    if (n > MAX_NOT - ku.boy) ku_son("%s", "note is larger than 1 MB");
    if (!yaz_hepsi(ku.fd, p, n)) ku_son("%s", "write error");
    ku.oz = fnv_ekle(ku.oz, p, n); ku.boy += (uint32_t)n;
}
static int ku_abc(int c) { return (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || c == '_'; }
static int ku_say(int c) { return c >= '0' && c <= '9'; }
/* Refuse text that looks like a key or password. Notes are stored as plain text. */
static int ku_sir(const char *s, int n) {
    static const struct { const char *on; unsigned char en; } T[] = { { "-----BEGIN ", 0 }, { "sk-", 16 }, { "ghp_", 20 }, { "gho_", 20 },
        { "ghu_", 20 }, { "ghs_", 20 }, { "ghr_", 20 }, { "github_pat_", 20 }, { "AKIA", 16 }, { "AIza", 30 }, { "xox", 12 }, { "hf_", 20 }, { "npm_", 20 }, { "eyJ", 30 } };
    static const char *const G[] = { "parola", "sifre", "şifre", "password", "passwd", "secret", "token", "api_key", "api-key", "api key", "apikey", "anahtar" };
    for (int i = 0; i < n; i++) {
        int bas = !i || !(ku_abc(s[i - 1]) || ku_say(s[i - 1]));
        if (!bas) continue;
        for (unsigned j = 0; j < sizeof T / sizeof *T; j++) {
            int u = (int)strlen(T[j].on), m = 0;
            if (i + u > n || memcmp(s + i, T[j].on, (size_t)u)) continue;
            while (i + u + m < n && (ku_abc(s[i + u + m]) || ku_say(s[i + u + m]) || s[i + u + m] == '-' || s[i + u + m] == '.')) m++;
            if (m >= T[j].en) return 1;
        }
        int h = 0; while (i + h < n && (ku_say(s[i + h]) || ((s[i + h] | 32) >= 'a' && (s[i + h] | 32) <= 'f'))) h++;
        if (h >= 32 && (i + h == n || !ku_abc(s[i + h]))) return 1;
        for (unsigned j = 0; j < sizeof G / sizeof *G; j++) {
            int u = 0, p, m = 0; while (G[j][u] && i + u < n && (G[j][u] == s[i + u] || G[j][u] == (s[i + u] | 32))) u++;
            if (G[j][u]) continue;
            for (p = i + u; p < n && s[p] == ' '; p++) {}
            if (p >= n || (s[p] != ':' && s[p] != '=')) continue;
            for (p++; p < n && (s[p] == ' ' || s[p] == '"' || s[p] == '\''); p++) {}
            while (p + m < n && (unsigned char)s[p + m] > 32 && s[p + m] != '"' && s[p + m] != '\'') m++;
            if (m >= 6) return 1;
        }
    }
    return 0;
}
static void ku_metin_denetle(const char *ad, const char *s) {
    int n = 0; const char *p = s;
    for (; *p; p++) {
        unsigned char c = (unsigned char)*p;
        if (c < 32 || c == '"' || c == '\\') { snprintf((char *)satir, 200, "%s cannot contain quotes, backslashes or control characters", ad); ku_son("%s", (char *)satir); }
        if ((c & 0xC0) != 0x80) n += c >= 0xF0 ? 2 : 1;
    }
    if (!n || n > 160) { snprintf((char *)satir, 200, "%s must have 1 to 160 characters, got %d", ad, n); ku_son("%s", (char *)satir); }
}
static int ku_ad_gecerli(const char *s, size_t n) {
    static const char Y[] = " and break do else elseif end false for function goto if in local nil not or repeat return then true until while check summary condition result evidence next rerun ";
    char b[36];
    if (!n || n > 32 || !ku_abc(*s)) return 0;
    for (size_t i = 0; i < n; i++) if (!ku_abc(s[i]) && !ku_say(s[i])) return 0;
    if (n == 3 && s[0] == 'i' && s[1] == 'f' && s[2] >= '1' && s[2] <= '6') return 0;     /* relation lines */
    snprintf(b, sizeof b, " %.*s ", (int)n, s); return !strstr(Y, b);
}
static int ku_sayi_gecerli(const char *s) {
    int a = 0, b = 0; if (*s == '-') s++;
    while (ku_say(*s)) s++, a++;
    if (*s == '.') { s++; while (ku_say(*s)) s++, b++; if (!b) return 0; }
    return !*s && a > 0 && a <= 9 && b <= 6;
}
static int ku_isaret(const char *w) { return !w ? -1 : !strcmp(w, "-") ? BAG : !strcmp(w, "=") ? ES : !strcmp(w, "~") || !strcmp(w, "≈") ? KISMI : !strcmp(w, "!") || !strcmp(w, "≠") ? ZIT : -1; }
static char *ku_kelime(char **p) { char *s = *p; while (*s == ' ') s++; if (!*s) return NULL; *p = s; while (**p && **p != ' ') ++*p; if (**p) *(*p)++ = 0; return s; }
/* Read the field lines. Returns how many bytes of text already sit at a + KU_ALAN. */
static int ku_oku(void) {
    int n = 0, bas = 0, son_ = 0;
    /* A short request fits in the idle search results. Grow before taking pointers. */
    ku.a = (char *)sec;
    while (n < (int)(6 * sizeof(Isabet)) - 1) {
        ssize_t r = read(0, ku.a + n, 6 * sizeof(Isabet) - 1 - n);
        if (r < 0 && errno == EINTR) continue;
        if (r < 0) ku_son("%s", "read error");
        if (!r) { son_ = 1; break; }
        n += (int)r;
    }
    if (!son_ || memchr(ku.a, 'b', (size_t)n)) {
        ku.a = ac(KU); memcpy(ku.a, sec, (size_t)n);
    }
    for (;;) {
        char *y = memchr(ku.a + bas, '\n', (size_t)(n - bas));
        if (!y && !son_) {
            if (n >= KU_ALAN) ku_son("%s", "fields exceed 2 KB");
            ssize_t r = read(0, ku.a + n, (size_t)(KU_ALAN - n));
            if (r < 0 && errno == EINTR) continue;
            if (r < 0) ku_son("%s", "read error");
            if (!r) son_ = 1; else n += (int)r;
            continue;
        }
        if (!y && bas == n) return 0;
        if (!y) y = ku.a + n;
        char *s = ku.a + bas, *d = s + 1, *q, *w; int bitis = y == ku.a + n; bas = (int)(y - ku.a) + 1; *y = 0;
        if (y > s && y[-1] == '\r') y[-1] = 0;
        if (bas > KU_ALAN) ku_son("%s", "fields exceed 2 KB");
        if (*s == 'b' && (!s[1] || s[1] == ' ')) {
            if (s[1]) ku_son("%s", "text starts on the line after b");
            ku.govde = 1; n = bitis ? 0 : n - bas; memmove(ku.a + KU_ALAN, ku.a + bas, (size_t)n);
            return n;
        }
        if (*s) {
            if (*d != ' ') ku_son("bad field line: %.60s", s);
            while (*d == ' ') d++;
            for (q = d + strlen(d); q > d && q[-1] == ' ';) *--q = 0;
            if (ku_sir(d, (int)strlen(d))) ku_son("%s", "looks like a password or key, nothing written");
            const char *h = strchr(KU_HARF, *s);
            if (h) { int i = KU_YER[h - KU_HARF]; ku_metin_denetle(KU_AD[i], d); ku.alan[i] = d; }
            else if (*s == 'f') { ku_metin_denetle("check", d); if (strpbrk(d, "{}")) ku_son("%s", "check cannot contain braces"); ku.is = d; }
            else if (*s == 'v') while ((w = ku_kelime(&d))) {
                if (!(q = strchr(w, '=')) || !ku_ad_gecerli(w, (size_t)(q - w)) || (!ku_sayi_gecerli(q + 1) && !etiket(q + 1))) ku_son("bad value: %.60s (use key=number)", w);
                if (ku.nd == KU_DEGER) ku_son("%s", "too many values");
                *q = 0; for (int i = 0; i < ku.nd; i++) if (!strcmp(ku.dn[i], w)) ku_son("value given twice: %s", w);
                ku.dn[ku.nd] = w; ku.dv[ku.nd++] = q + 1;
            } else if (*s == 't') while ((w = ku_kelime(&d))) {
                int e = !strcmp(w, "worked") ? 1 : !strcmp(w, "failed") ? -1 : !strcmp(w, "fast") ? 2 : !strcmp(w, "slow") ? -2 : 0;
                if (!e || ku.tepki[abs(e) - 1]) ku_son("bad reaction: %.60s", w);
                ku.tepki[abs(e) - 1] = e < 0 ? -1 : 1;
            } else if (*s == 'l') {
                w = ku_kelime(&d); q = ku_kelime(&d);
                int t = ku_isaret(w);
                if (t < 0 || !q || ku_kelime(&d) || strpbrk(q, "[]|#")) ku_son("%s", "a link is a sign and one note name");
                if (ku.nb == KU_LINK) ku_son("%s", "too many links");
                ku.btur[ku.nb] = (unsigned char)t; ku.bag[ku.nb++] = q;
            } else if (*s == 'i') {
                ku_metin_denetle("relation", d); w = ku_kelime(&d); q = ku_kelime(&d); while (*d == ' ') d++;
                int t = ku_isaret(w);
                if (t < 0 || !q || strpbrk(q, "[]|#") || (t == BAG) != !*d) ku_son("%s", "a relation is a sign, one note name and a condition");
                if (strpbrk(d, "{}")) ku_son("%s", "relation cannot contain braces");
                for (int i = 0; i < ku.nk; i++) if (!strcmp(ku.kad[i], q)) ku_son("relation given twice: %.60s", q);
                if (ku.nk == KU_KOSUL) ku_son("%s", "too many relations");
                ku.ktur[ku.nk] = (unsigned char)t; ku.kis[ku.nk] = d; ku.kad[ku.nk++] = q;
            } else ku_son("unknown field: %.1s", s);
        }
        if (bitis) return 0;
    }
}
/* Set one front matter line, keeping every other line as it is. o..s is the old header body. */
static const char *ku_ust_bul(const char *o, const char *s, const char *ad, int *n) {
    size_t u = strlen(ad);
    while (o < s) {
        const char *y = memchr(o, '\n', (size_t)(s - o));
        if (!strncmp(o, ad, u) && o[u] == ':') { o += u + 1; while (o < y && *o == ' ') o++; while (y > o && y[-1] == ' ') y--; *n = (int)(y - o); return o; }
        o = y + 1;
    }
    return NULL;
}
static void ku_ust(const char *o, const char *s) {
    static const char *const EKSEN[] = { "basari", Y_ALAN }, *const OLUMLU[] = { "worked", "fast" }, *const OLUMSUZ[] = { "failed", "slow" };
    char yeni[2][3][48], b[40]; int var = o != s;
    memset(yeni, 0, sizeof yeni);
    for (int i = 0; i < 2; i++) {
        int t = ku.tepki[i], c = i ? -1 : ku.sonuc; if (!t && c < 0) continue;
        int n = 0, kn = 0, v = 0; const char *p = ku_ust_bul(o, s, EKSEN[i], &n), *k;
        snprintf(b, sizeof b, "dugerior_%s_source", EKSEN[i]); k = ku_ust_bul(o, s, b, &kn);
        int fb = k && kn == 8 && !memcmp(k, "feedback", 8), ck = k && kn == 5 && !memcmp(k, "check", 5);
        if ((n || k) && !fb && !ck) { if (t) printf("score kept: %s was set by hand or by an experiment\n", EKSEN[i]); continue; }
        if (n) { snprintf(b, sizeof b, "%.*s", n > 8 ? 8 : n, p); v = puan_oku(b); if (v == PUAN_BOS) ku_son("invalid old score in %s", EKSEN[i]); }
        if (c >= 0 && fb) { if (ku.onceki >= 0 && ku.onceki != c) v += c ? 10 : -10; else c = -1; }     /* keep the reactions inside the score */
        else if (c >= 0) v = c ? 5 : -5;
        if (!t && c < 0) continue;
        if (t) v = n || c >= 0 ? v + 2 * t : 5 * t;
        v = v > 10 ? 10 : v < -10 ? -10 : v;
        snprintf(yeni[i][0], 48, "%s: %d\n", EKSEN[i], v); snprintf(yeni[i][1], 48, "dugerior_%s_source: %s\n", EKSEN[i], t || fb ? "feedback" : "check");
        snprintf(yeni[i][2], 48, "dugerior_%s_last: %s\n", EKSEN[i], t ? t > 0 ? OLUMLU[i] : OLUMSUZ[i] : c ? "holds" : "fails"); var = 1;
        printf("score: %s %d\n", EKSEN[i], v);
    }
    if (!var) return;
    ku_yaz("---\n");
    while (o < s) {
        const char *y = (const char *)memchr(o, '\n', (size_t)(s - o)) + 1; int d = 0;
        for (int i = 0; i < 2 && !d; i++) for (int j = 0; j < 3 && !d; j++) {
            char *z = yeni[i][j]; size_t u = strcspn(z, ":") + 1;
            if (*z && (size_t)(y - o) >= u && !memcmp(o, z, u)) { ku_yaz(z); *z = 0; d = 1; }
        }
        if (!d) ku_ekle(o, (size_t)(y - o));
        o = y;
    }
    for (int i = 0; i < 2; i++) for (int j = 0; j < 3; j++) ku_yaz(yeni[i][j]);
    ku_yaz("---\n");
}
static void ku_ad_yaz(const char *ad, const char *v, int tirnak) { ku_yaz("  "); ku_yaz(ad); ku_yaz(tirnak ? " = \"" : " = "); ku_yaz(v); ku_yaz(tirnak ? "\",\n" : ",\n"); }
#ifdef LUA_KART
static void ku_fark(const char *ad, const char *o, const char *s, const char *yeni) {
    char b[28], c[28]; int64_t x, y; const char *p = o, *q = yeni, *a; int u; (void)s;
    snprintf(b, sizeof b, "a = %.22s", yeni); q = b;
    if (!lk_deger(&p, &a, &u, &x) || p > s + 1 || !lk_deger(&q, &a, &u, &y) || x == y) return;
    printf("value: %s %s -> ", ad, lk_sayi(x, c)); printf("%s ", lk_sayi(y, c)); printf("(%s%s)\n", y > x ? "+" : "", lk_sayi(y - x, c));
}
#endif
static const char *const KU_IM[] = { "-", "=", "≈", "≠" };
/* The note a card line like if1 = rel("≠", "note", ... names, or NULL. */
static const char *ku_hedef(const char *p, const char *y, size_t *u) {
    if (y - p < 12 || p[0] != 'i' || p[1] != 'f' || p[2] < '1' || p[2] > '6') return NULL;
    for (int i = 0; i < 3; i++, p++) if (!(p = memchr(p, '"', (size_t)(y - p)))) return NULL;
    const char *z = memchr(p, '"', (size_t)(y - p)); if (z) *u = (size_t)(z - p);
    return z ? p : NULL;
}
static void ku_rel_yaz(char no, int i) {
    char b[8] = { 'i', 'f', no, 0 };
    ku_yaz("  "); ku_yaz(b); ku_yaz(" = rel(\""); ku_yaz(KU_IM[ku.ktur[i]]); ku_yaz("\", \""); ku_yaz(ku.kad[i]);
    ku_yaz("\", function(n, m) return "); ku_yaz(ku.kis[i]); ku_yaz(" end),\n");
}
/* Write the card. Old lines stay in place unless the request replaces them. */
static int ku_kart(const char *o, const char *s) {
    int nv = 0, bas = ku.kn; unsigned yazildi = 0, dy = 0, ky = 0, no = 0; const char *kk = o;
    for (int i = 0; i < 6; i++) nv |= ku.alan[i] != NULL;
    if (!nv && !ku.nd && !ku.is && !ku.nk && o == s) return 0;
    ku_yaz("```lua dugerior\nreturn {\n");
    if (ku.alan[0]) { ku_ad_yaz(KU_AD[0], ku.alan[0], 1); yazildi = 1; }
    for (; o < s;) {
        const char *y = memchr(o, '\n', (size_t)(s - o)), *p = o, *q; int d = 0; if (!y) y = s;
        while (p < y && *p == ' ') p++;
        for (q = p; q < y && (ku_abc(*q) || ku_say(*q)); q++) {}
        size_t u = (size_t)(q - p);
#define KU_AYNI(a) (strlen(a) == u && !memcmp(p, a, u))
        for (int i = 0; i < 6 && !d; i++) if (KU_AYNI(KU_AD[i])) { if (ku.alan[i]) { if (!(yazildi >> i & 1)) ku_ad_yaz(KU_AD[i], ku.alan[i], 1); d = 1; } yazildi |= 1u << i; }
        for (int i = 0; i < ku.nd && !d; i++) if (KU_AYNI(ku.dn[i])) {
#ifdef LUA_KART
            if (!(dy >> i & 1)) ku_fark(ku.dn[i], p, y, ku.dv[i]);
#endif
            ku_ad_yaz(ku.dn[i], ku.dv[i], etiket(ku.dv[i])); dy |= 1u << i; d = 1; }
        if (!d && KU_AYNI("check") && ku.is) d = 1;      /* written again below */
        size_t hu = 0; const char *h = ku_hedef(p, y, &hu);
        if (h) {
            for (int i = 0; i < ku.nk && !d; i++) if (strlen(ku.kad[i]) == hu && !memcmp(h, ku.kad[i], hu)) { d = 1; if (ku.ktur[i] && !(ky >> i & 1)) { ku_rel_yaz(p[2], i); no |= 1u << (p[2] - '0'); } ky |= 1u << i; }
            if (!d) no |= 1u << (p[2] - '0');
        }
        if (!d && u) { for (q = y; q > p && (q[-1] == ' ' || q[-1] == ','); q--) {} ku_yaz("  "); ku_ekle(p, (size_t)(q - p)); ku_yaz(",\n"); }
        o = y + 1;
    }
    if (!(yazildi & 1)) ku_son("%s", "a card needs a summary (s)");
    for (int i = 1; i < 6; i++) if (ku.alan[i] && !(yazildi >> i & 1)) ku_ad_yaz(KU_AD[i], ku.alan[i], 1);
    for (int i = 0; i < ku.nd; i++) if (!(dy >> i & 1)) ku_ad_yaz(ku.dn[i], ku.dv[i], etiket(ku.dv[i]));
    for (int i = 0; i < ku.nk; i++) if (!(ky >> i & 1)) {
        if (!ku.ktur[i]) ku_son("no relation to remove: %.60s", ku.kad[i]);
        char c = '1'; while (c <= '6' && no >> (c - '0') & 1) c++;
        if (c > '6') ku_son("%s", "a card holds at most 6 relations");
        no |= 1u << (c - '0'); ku_rel_yaz(c, i);
    }
    if (ku.is) { ku_yaz("  check = function(n) return "); ku_yaz(ku.is); ku_yaz(" end,\n"); }
    ku_yaz("}\n```\n");
#ifdef LUA_KART
    int eski = -1, yeni = -1; if (kk != s && (ku.nd || ku.is) && strstr(kk, "check")) lk_dene(kk - 9, (size_t)(s + 2 - kk + 9), &eski);
#endif
    kapat(ku.e, KU); ku.e = NULL;
#ifdef LUA_KART
    { const char *h = lk_dene(ku.k + bas + 16, (size_t)(ku.kn - bas - 20), ku.nd || ku.is ? &yeni : NULL); if (h) ku_son("card is not valid Lua: %s", h); }
    if (yeni >= 0) { ku.sonuc = yeni; ku.onceki = eski; }
    if (yeni >= 0) printf("check: %s%s\n", yeni ? "holds" : "FAILS", eski < 0 || eski == yeni ? "" : yeni ? " (was FAILS)" : " (was holds)");
#else
    if (ku.is || ku.nk) ku_son("%s", "this build has no Lua, leave check (f) and relations (i) out");
    (void)bas; (void)kk;
#endif
    return 1;
}
/* Copy the old text. Drop a relation line that holds only a link the request restates with another sign. */
static void ku_govde(int ef, uint32_t yer, uint32_t boy) {
    static const char *const I[] = { "", "=", "≈", "≠" };
    int devam = 0; if (lseek(ef, (off_t)yer, SEEK_SET) < 0) ku_son("%s", "read error");
    while (yer < boy) {
        uint32_t u = boy - yer < PARCA ? boy - yer : PARCA; int at = 0;
        if (!oku_hepsi(ef, satir, u)) ku_son("%s", "read error");
        unsigned char *y = memchr(satir, '\n', u); int kes = !y; if (y) u = (uint32_t)(y - satir) + 1;
        satir[u] = 0;
        if (!devam) {
            int eq = !strncmp((char *)satir, "Brain-Eq:", 9); char *g = strstr((char *)satir, "[[");
            if (eq && g && !strstr(g + 2, "[[")) for (int i = 0; i < ku.nb; i++) {
                size_t m = strlen(ku.bag[i]);
                if (strncmp(g + 2, ku.bag[i], m) || strncmp(g + 2 + m, "]]", 2)) continue;
                if (ku.btur[i] == BAG || strstr((char *)satir + 9, I[ku.btur[i]])) ku.bvar[i] = 1; else at = 1;
            } else for (int i = 0; g && i < ku.nb; i++) if (ku.btur[i] == BAG) for (char *z = g; z; z = strstr(z + 2, "[[")) {
                size_t m = strlen(ku.bag[i]); if (!strncmp(z + 2, ku.bag[i], m) && !strncmp(z + 2 + m, "]]", 2)) ku.bvar[i] = 1;
            }
        }
        if (!at) ku_cik(satir, u);
        devam = kes; yer += u; if (lseek(ef, (off_t)yer, SEEK_SET) < 0) ku_son("%s", "read error");
    }
}
static void kaydet_komut(const char *ad) {
    static const char *const I[] = { "", "=", "≈", "≠" };
    struct kayit y_; kup = &y_; memset(&ku, 0, sizeof ku); ku.fd = ku.sonuc = ku.onceki = -1;
    int hazir = ku_oku();
    /* A conditional relation also needs a plain link, so the map and discovery see the two notes as connected. */
    for (int i = 0; i < ku.nk; i++) if (ku.ktur[i]) {
        int j = 0; while (j < ku.nb && strcmp(ku.bag[j], ku.kad[i])) j++;
        if (j == ku.nb) { ku.btur[ku.nb] = BAG; ku.bag[ku.nb++] = ku.kad[i]; }
    }
    if (ku_sir(ad, (int)strlen(ad))) ku_son("%s", "looks like a password or key, nothing written");
    gecmis_ac(0); not_coz(ad, 1, gnot);
    for (int i = 0; i < ku.nb; i++) {                         /* the note list is loaded by not_coz only for short names */
        if (!nn) yol_listesi();
        int b = bag_bul(ku.bag[i]); size_t m = strlen(ku.bag[i]), g = strlen(gnot) - 3;
        if (b < 0 && m <= g && !strncmp(gnot + g - m, ku.bag[i], m) && (m == g || gnot[g - m - 1] == '/')) ku_son("%s", "a note cannot link to itself");
        if (b < 0) printf("warning: no note named '%s' yet\n", ku.bag[i]);
        else if (!strcmp(M(N((uint32_t)b)->yol), gnot)) ku_son("%s", "a note cannot link to itself");
    }
    if (ku.nd) { if (!nn) yol_listesi(); ipucu(ku.nd,ku.dn); }
    /* Resolve names before allocating the card buffers. Only v() needs the list again. */
#ifdef LUA_KART
    lk_liste = nn != 0;
#endif
    dizi_kapat(&dN); dizi_kapat(&dM); nn = nm = 0;
    uint32_t eboy = 0; uint64_t eoz = 0; int ef = eski_ac(gnot, &eboy, &eoz, 0), en = 0;
    ku.e = ac(KU); ku.k = (char *)met; ku.k[0] = 0;
    const char *uo = "", *us = uo, *ko = uo, *ks = uo; uint32_t yer = 0;
    if (ef >= 0) {
        en = eboy < KU - 1 ? (int)eboy : KU - 1;
        if (lseek(ef, 0, SEEK_SET) < 0 || !oku_hepsi(ef, ku.e, (size_t)en)) ku_son("%s", "read error");
        ku.e[en] = 0; if (memchr(ku.e, '\r', (size_t)en)) ku_son("%s", "this note has Windows line endings, use degistir");
        char *p = ku.e, *q;
        if (!strncmp(p, "---\n", 4)) {
            q = !strncmp(p + 4, "---\n", 4) ? p + 3 : strstr(p + 3, "\n---\n"); if (!q) ku_son("%s", "the --- block is not closed");
            uo = p + 4; us = q + 1; p = q + 5;
        }
        q = p; while (*q == '\n' || *q == ' ') q++;
        if (!strncmp(q, "```lua dugerior\n", 16)) {
            char *z = strstr(q, "\n}\n```");
            if (strncmp(q + 16, "return {\n", 9) || !z) ku_son("%s", "the existing card is malformed, fix it with degistir");
            ko = q + 25; ks = z + 1; p = z + 6; while (*p == ' ') p++; if (*p == '\n') p++;
        }
        yer = (uint32_t)(p - ku.e);
    }
    int yeni_satir = ku.e[yer] != '\n', ub = us > uo ? (int)(us - uo) : 0;
    int kart = ku_kart(ko, ks), kk = ku.kn;
    if (ub && !ku.e) {                                        /* ku_kart gave the old text back to make room for Lua */
        ku.e = ac(KU); if (lseek(ef, 4, SEEK_SET) < 0 || !oku_hepsi(ef, ku.e, (size_t)ub)) ku_son("%s", "read error");
        uo = ku.e; us = uo + ub;
    }
    ku_ust(uo, us);                                           /* after the card, whose check may set the score */
    ku.fd = yeni_ac(); ku.boy = 0; ku.oz = 14695981039346656037ULL;
    if (ku.kn > kk) ku_cik(ku.k + kk, (size_t)(ku.kn - kk));
    if (kk) ku_cik(ku.k, (size_t)kk);
    if (kart && yeni_satir && (yer < eboy || ku.govde || ku.nb)) ku_cik("\n", 1);
    if (yer < eboy) { ku_govde(ef, yer, eboy); char c = 0; if (lseek(ef, -1, SEEK_END) >= 0 && read(ef, &c, 1) == 1 && c != '\n') ku_cik("\n", 1); }
    if (ku.govde) {                                           /* stream the text, scanning across block borders */
        char *t = ku.a + KU_ALAN; int kal = 0, ilk = 1, c = '\n';
        for (;;) {
            if (hazir) {
                if (memchr(t + kal, 0, (size_t)hazir)) ku_son("%s", "text contains a zero byte");
                if (ku_sir(t, kal + hazir)) ku_son("%s", "looks like a password or key, nothing written");
                if (ilk && yer < eboy) ku_cik("\n", 1);
                ilk = 0; ku_cik(t + kal, (size_t)hazir); c = t[kal + hazir - 1];
                int n = kal + hazir, tut = n < 128 ? n : 128; memmove(t, t + n - tut, (size_t)tut); kal = tut;
            }
            ssize_t r = read(0, t + kal, (size_t)(KU_ALAN - kal));
            if (r < 0 && errno == EINTR) { hazir = 0; continue; }
            if (r < 0) ku_son("%s", "read error");
            if (!r) break;
            hazir = (int)r;
        }
        if (c != '\n') ku_cik("\n", 1);
    }
    for (int i = 0, ilk = 1; i < ku.nb; i++) if (!ku.bvar[i]) {
        if (ilk && ku.boy) { ku_cik("\n", 1); } ilk = 0;
        if (ku.btur[i]) { ku_cik("Brain-Eq: ", 10); ku_cik(I[ku.btur[i]], strlen(I[ku.btur[i]])); ku_cik(" ", 1); }
        ku_cik("[[", 2); ku_cik(ku.bag[i], strlen(ku.bag[i])); ku_cik("]]\n", 3);
    }
    if (!ku.boy) ku_son("%s", "nothing to write");
    if (ku.a != (char *)sec) kapat(ku.a, KU);
    kapat(ku.e, KU);
    if (ku.k != (char *)met) kapat(ku.k, KU);
    ku.oz = fnv_bitir(ku.oz);
    if (fsync(ku.fd) < 0) ku_son("%s", "write error");
    degisiklik_bitir(gnot, ef < 0 ? OP_YAZ : OP_DEG, ef, eboy, eoz, ku.fd, ku.boy, ku.oz);
    int f = open(tam_yol("yakin.txt"), O_RDONLY | O_NOFOLLOW); ssize_t r;   /* left by the idle board after the last save */
    if (f < 0) return;
    int bos = 1;                                              /* stay silent when nothing was near, every byte is read by an AI */
    while ((r = read(f, ak, sizeof ak - 1)) > 0) { ((char *)ak)[r] = 0; if (bos && strstr((char *)ak, "no suggestions")) break; bos = 0; fwrite(ak, 1, (size_t)r, stdout); }
    close(f); unlink(tam_yol("yakin.txt"));
}
