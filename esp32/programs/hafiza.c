/* SPDX-License-Identifier: Apache-2.0 */
/* Copyright 2026 The Dugerior authors */
/* Small memory engine for Markdown notes.
 * Each point represents a .md file and each line a [[link]] between two notes.
 * C99 and POSIX with libc only. Integer arithmetic keeps
 * coordinates identical across processors for the same notes. */
#define _DEFAULT_SOURCE
#define _DARWIN_C_SOURCE
#include <dirent.h>
#include <errno.h>
#include <fcntl.h>
#include <stdarg.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/file.h>
#include <sys/statvfs.h>
#include <sys/stat.h>
#include <time.h>
#include <unistd.h>
#ifdef KART
#include <net/if.h>
#include <sys/ioctl.h>
#include <sys/socket.h>
#ifndef SIOCDEVPRIVATE
#define SIOCDEVPRIVATE 0x89F0
#endif
#endif


#ifndef YOL
#define YOL 512          /* maximum path length, -DYOL=256 on small boards */
#endif
#ifndef AKB
#define AKB 4096         /* write and undo buffer, -DAKB=1024 on small boards */
#endif
/* Memory settings affect the index format. Build readers and writers with matching settings. */
#ifndef IMZA
#define IMZA 64          /* distinctive words retained per note */
#endif
#ifndef KOVA
#define KOVA 16384       /* word counter buckets in bytes */
#endif
#ifndef SAYAC
#define SAYAC 4096       /* distinct word slots per note (8 bytes each) */
#endif
/* -DDAR writes signatures straight to disk while indexing to save RAM.
 * Only links determine positions for unscored notes in this mode. */
#ifndef DAR
#define DAR 0
#endif
#ifndef BLOK
#define BLOK 16384       /* largest single allocation */
#endif
enum {
    PARCA = 1200,      /* maximum chunk size in bytes */
    TERIM = 8,         /* maximum search terms */
    DERIN = 8, TUR = 400
};
#define Y_ALAN "hiz"
#define Y_AD "speed"
#define Y_SKALA "-10 = took far too long, 0 = normal, 10 = paid off immediately"
enum { DOGRU = 1, ESKI = 2, GIZLI = 4, AD_BAGI = 8192 };
enum { PUAN_BOS = 31 - 10, X_BIT = 3, Y_BIT = 8 };
enum { BAG, ES, KISMI, ZIT };
static const char *const ISARET[] = { "-", "=", "≈", "≠" };
static const char SKALA[] =
    "Judge from the user's reactions and write it in the .md front matter (whole number, -10 to 10).\n"
    "basari (success): -10 = failed completely, 0 = neither good nor bad, 10 = went very well\n"
    Y_ALAN ": " Y_SKALA "\n"
    "Leave it empty if you do not know.\n";

/* Written directly to disk. Fixed size, little endian, no pointers. */
typedef struct {
    uint32_t yol, ad, boy, zaman, ilk;      /* yol and ad are string pool offsets, ilk is the first chunk */
    uint16_t parca, derece;
    int16_t x, y;
    uint16_t bayrak;                        /* low 3 bits are flags, next 5 each for x and y, score + 10 or 31 for missing */
    uint8_t tarih[10];
    uint32_t grup;                          /* color group name from project or folder */
} Not;
static inline int puan_x(const Not *n) { return ((n->bayrak >> X_BIT) & 31) - 10; }
static inline int puan_y(const Not *n) { return ((n->bayrak >> Y_BIT) & 31) - 10; }
static void puan_koy(Not *n, int bit, int v) {
    n->bayrak = (uint16_t)((n->bayrak & ~(31 << bit)) | ((v + 10) << bit));
}
typedef struct { uint32_t yer, baslik; uint16_t boy, bos; } Parca;   /* file offsets */
typedef struct { uint16_t a, b, tur, bos; } Bag;
typedef struct { uint32_t k[IMZA]; uint8_t w[IMZA]; } Imza;
typedef struct { char sihir[8]; uint32_t not_, parca, bag, metin, toplam, son, guncel, gbag, df, crc; } Bas;

#ifdef KART
/* libc opendir allocates over 4 KB per directory, requiring 8 contiguous KB without an MMU. 400 bytes suffice. */
#include <sys/syscall.h>
typedef struct { int f, n, i; uint64_t b[50]; } Klasor;
struct kgirdi { uint64_t ino; int64_t yer; unsigned short boy; unsigned char tur; char d_name[]; };
static Klasor *kl_fd(int f) { Klasor *k = malloc(sizeof *k); if (k) { k->f = f; k->n = k->i = 0; } return k; }
static Klasor *kl_ac(const char *y) {
    int f = open(y, O_RDONLY | O_DIRECTORY | O_CLOEXEC); if (f < 0) return NULL;
    Klasor *k = kl_fd(f); if (!k) { close(f); errno = ENOMEM; } return k;
}
static struct kgirdi *kl_oku(Klasor *k) {
    if (k->i >= k->n) { k->i = 0; k->n = (int)syscall(SYS_getdents64, k->f, k->b, sizeof k->b); if (k->n <= 0) { k->n = 0; return NULL; } }
    struct kgirdi *g = (void *)((char *)k->b + k->i); k->i += g->boy; return g;
}
static int kl_kapat(Klasor *k) { int r = close(k->f); free(k); return r; }
#define DIR Klasor
#define dirent kgirdi
#define opendir kl_ac
#define fdopendir kl_fd
#define readdir kl_oku
#define closedir kl_kapat
#define rewinddir(k) (lseek((k)->f, 0, SEEK_SET), (k)->n = (k)->i = 0)
#endif
/* Memory usage tracks the peak and largest allocation. Each allocation is at most BLOK. */
static size_t simdi, tepe, enbuyuk;
static void dizin_vazgec(void);
static void son(const char *b, ...) {
    va_list v; va_start(v, b); fflush(stdout);
    fputs("memory: ", stderr); vfprintf(stderr, b, v); fputc('\n', stderr); va_end(v); dizin_vazgec(); exit(1);
}
/* Get large chunks from the kernel. On this board munmap releases pages while free retains them. */
#include <sys/mman.h>
enum { SAYFALIK = 1500 };
static void *yeniden(void *p, size_t eski, size_t yeni) {
    if (yeni > (size_t)BLOK) son("chunk too large (%lu bytes)", (unsigned long)yeni);
    void *q;
    if (!p && yeni >= SAYFALIK) {
        q = mmap(NULL, yeni, PROT_READ | PROT_WRITE, MAP_PRIVATE | MAP_ANONYMOUS, -1, 0);
        if (q == MAP_FAILED) q = NULL;
    } else q = realloc(p, yeni ? yeni : 1);
    if (!q) son("out of memory (%lu bytes requested)", (unsigned long)yeni);
    if (yeni > eski) memset((char *)q + eski, 0, yeni - eski);
    simdi += yeni - eski;
    if (simdi > tepe) tepe = simdi;
    if (yeni > enbuyuk) enbuyuk = yeni;
    return q;
}
static void *ac(size_t b) { return yeniden(NULL, 0, b); }
static void kapat(void *p, size_t b) {
    if (!p) return;
    if (b < SAYFALIK) free(p); else munmap(p, b);
    simdi -= b;
}
/* Temporary arrays stay in RAM. Each page belongs to one array. */
enum { SAYFA=4080, ADET=24 };
typedef struct { int b; uint32_t nb,el,bp,sinir; } Dizi;
static struct { int b; uint32_t no; unsigned char *p; } havuz[ADET];
/* Avoid an extra page for the last 16 bytes of two 4096-byte counters. */
static Dizi d_df,d_say;
static uint16_t df_son[8];
typedef struct { uint32_t k, n; } Say;
static Say say_son[2];
static int kim;
#ifdef KART
/* Use RTC slow memory (8 KB, 0x50000000..1fff) for buffers because Linux leaves it unused and RAM is scarce.
 * synap.c runs one hafiza at a time. Zero the buffers on startup like .bss. */
static struct Rtc {
    char yolb[YOL*2+16], buf[6][YOL], cikis[1024], ter[TERIM][32];
    unsigned char tampon[AKB / 2], satir[PARCA + 1], met[PARCA + 1];
    char gdir[YOL + 8], gyeni[YOL + 32], ga[YOL + 32], gb[YOL + 32], gseg[YOL + 32], gnot[YOL], gkyol[YOL], gera[YOL], gtam[YOL * 2 + 16];
    uint32_t sonuc[204];      /* sec + aday */
} *const RTC = (void *)0x50000008;    /* reserve the first 8 bytes for the loader boot counter */
_Static_assert(sizeof(struct Rtc) <= 8192 - 8, "8 KB RTC slow RAM");
#define yolb RTC->yolb
#define buf RTC->buf
#define cikis RTC->cikis
#define ter RTC->ter
#define tampon RTC->tampon
#define satir RTC->satir
#define met RTC->met
#define DZ_TAMPON met
#define gdir RTC->gdir
#define gyeni RTC->gyeni
#define ga RTC->ga
#define gb RTC->gb
#define gseg RTC->gseg
#define gnot RTC->gnot
#define gkyol RTC->gkyol
#define gera RTC->gera
#define gtam RTC->gtam
#define sec ((Isabet *)RTC->sonuc)
#define aday ((Isabet *)(RTC->sonuc + 102))
#endif
static char kok[YOL];
#ifndef KART
static char yolb[YOL*2+16];
static unsigned char DZ_TAMPON[PARCA];
#endif
/* Trim the last page of small arrays with known bounds. */
static size_t dizi_boy(const Dizi *d,uint32_t no) {
    if (d->sinir && d->sinir-no*d->bp<d->bp) return (d->sinir-no*d->bp)*d->el;
    return SAYFA;
}
static void *dizi_yer(const Dizi *d,uint32_t i) {
    if (i>=d->nb || (d->sinir && i>=d->sinir)) son("array limit");
    uint32_t no=i/d->bp;
    if (no==1 && d==&d_df && d->nb==2048 && d->el==2) return df_son+i%d->bp;
    if (no==1 && d==&d_say && d->nb==512) return say_son+i%d->bp;
    int bos=-1;
    for (int j=0;j<ADET;j++) {
        if (!havuz[j].b && bos<0) bos=j;
        if (havuz[j].b==d->b && havuz[j].no==no)
            return havuz[j].p+(i%d->bp)*d->el;
    }
    if (bos<0) son("scratch memory limit");
    havuz[bos].b=d->b; havuz[bos].no=no; havuz[bos].p=ac(dizi_boy(d,no));
    return havuz[bos].p+(i%d->bp)*d->el;
}
static void dizi_hazirla(Dizi *d,size_t el) {
    if (!el || el>SAYFA) son("element size");
    *d=(Dizi){++kim,0,el,SAYFA/el,0};
}
static void dizi_ac(Dizi *d,size_t el,uint32_t n) { dizi_hazirla(d,el); d->nb=n; if(d==&d_df) memset(df_son,0,sizeof df_son); }
static void dizi_buyut(Dizi *d,uint32_t n) { if (n>d->nb) d->nb=n; }
static void dizi_sifirla(Dizi *d) {
    if(d==&d_say) memset(say_son,0,sizeof say_son);
    for (int j=0;j<ADET;j++) if (havuz[j].b==d->b) memset(havuz[j].p,0,dizi_boy(d,havuz[j].no));
}
static void dizi_kapat(Dizi *d) {
    if (!d->b) return;
    for (int j=0;j<ADET;j++) if (havuz[j].b==d->b) {
        kapat(havuz[j].p,dizi_boy(d,havuz[j].no)); havuz[j].b=0;
    }
    memset(d,0,sizeof *d);
}
static int gecici(void) {
    char ad[YOL+24];
    snprintf(ad, sizeof ad, "%s/.not16.eski", kok);
    int f = open(ad,O_CREAT|O_EXCL|O_RDWR|O_NOFOLLOW,0600);
    if (f < 0 || unlink(ad)) son("cannot open temporary file: %s", strerror(errno));
    return f;
}
static void dizi_takas(Dizi *d, uint32_t a, uint32_t b) {
    if (a == b) return;
    char *p = dizi_yer(d, a), *q = dizi_yer(d, b), gec[64];
    for (uint32_t k = 0; k < d->el; ) {
        uint32_t n = d->el - k < sizeof gec ? d->el - k : (uint32_t)sizeof gec;
        memcpy(gec, p + k, n); memcpy(p + k, q + k, n); memcpy(q + k, gec, n);
        k += n;
    }
}
static void dizi_indir(Dizi *d, uint32_t i, uint32_t n, int (*k)(const void *, const void *)) {
    for (;;) {
        uint32_t l = i * 2 + 1, e = i;
        if (l < n && k(dizi_yer(d, l), dizi_yer(d, e)) > 0) e = l;
        if (l + 1 < n && k(dizi_yer(d, l + 1), dizi_yer(d, e)) > 0) e = l + 1;
        if (e == i) break;
        dizi_takas(d, i, e); i = e;
    }
}
static void dizi_sirala(Dizi *d, uint32_t n, int (*k)(const void *, const void *)) {
    if (n < 2) return;
    for (uint32_t i = n / 2; i--; ) dizi_indir(d, i, n, k);
    for (uint32_t i = n - 1; i; i--) { dizi_takas(d, 0, i); dizi_indir(d, 0, i, k); }
}
static Dizi dN,dM,dB;
static unsigned char ak[AKB];
static int dizin_fd=-1,yeni_fd=-1,pfd=-1;
static uint32_t nn,np,nb,nm,ofset,sinir,son_seg,paket_son;
static int parcali,govde_fd,tam_kontrol;
static int pread_hepsi(int,void*,size_t,off_t);
static int yaz_hepsi(int,const void*,size_t);
static int seg_ac(uint32_t);
static Not paket_tara(int,const char*,int);
static uint32_t le32_oku(const unsigned char*);
static uint32_t crc_ekle(uint32_t,const void*,size_t);
static void dizin_hata(void) { son("cannot write index (%s)",strerror(errno)); }
#define YER(d,T,i) ((T*)dizi_yer(&(d),(i)))
#define AL(d,T,i) (*YER(d,T,i))
typedef struct { uint32_t yer; uint16_t hash,bayrak,derece,grup; } Sat;
#define R(i) YER(dN,Sat,i)
#define AD 0x80000000u
#define CIFT 0x4000
static uint32_t tek_no=UINT32_MAX;
static Not tek_not;
static char *metin_yeri(uint32_t);
static Not *not_yer(uint32_t);
#define N(i) not_yer(i)
#define M(i) metin_yeri(i)
static int yol_fd=-1;
static uint32_t bolum;
/* One pack window for searches, valid while holding the root lock. */
static unsigned char *pencere;
static int pencereli;            /* read through the window to avoid scanning the pack again */
static int tarama_fd=-1, ikinci;
static uint32_t tarama_no, pencere_no=UINT32_MAX;
static off_t alt,ust_son;
static void yol_kapat(void) { if (yol_fd>=0) close(yol_fd); yol_fd=-1; }
static void sat_oku(uint32_t yer,char *y,Not *t) {
    if (pfd<0) { strcpy(y,YER(dM,char,yer)); return; }
    if (yol_fd<0 || bolum!=yer/2097152) {
        yol_kapat(); yol_fd=seg_ac(yer); bolum=yer/2097152;
    }
    unsigned char h[12]; uint32_t b=yer%2097152;
    if (!pread_hepsi(yol_fd,h,12,b)) son("missing pack");
    uint32_t n=le32_oku(h);
    if (!n || n>=YOL || !pread_hepsi(yol_fd,y,n,b+12)) son("bad pack path");
    y[n]=0;
    if (t) { t->boy=le32_oku(h+4); t->zaman=yer+n+12; }
}
static char *metin_yeri(uint32_t k) {
    static unsigned j;
#ifndef KART
    static char buf[6][YOL];
#endif
   
    uint32_t i=k&~AD; char *y=buf[j++%6];
    sat_oku(R(i)->yer,y,NULL);
    if (k&AD) {
        char *p=strrchr(y,'/');
        if (p && !(R(i)->bayrak&CIFT)) memmove(y,p+1,strlen(p+1)+1);
        y[strlen(y)-3]=0;
    }
    return y;
}
static uint32_t metin_ekle(const char *s, size_t b) {
    size_t u = b + 1, bos = 0;
    if (u > (size_t)SAYFA) son("text too long");
    if (nm % (uint32_t)SAYFA && nm % (uint32_t)SAYFA + u > (size_t)SAYFA)
        bos = (size_t)SAYFA - (nm % (uint32_t)SAYFA);
    dizi_buyut(&dM, nm + (uint32_t)bos + (uint32_t)u);
    if (bos) { memset(dizi_yer(&dM,nm), 0, bos); nm += (uint32_t)bos; }
    uint32_t y = nm;
    if (b) memcpy(dizi_yer(&dM,y), s, b);
    AL(dM,char,y+(uint32_t)b) = 0;
    nm += (uint32_t)u;
    return y;
}

/* Fold case and Turkish diacritics (Ş, ş -> s) */
static uint32_t utf8(const unsigned char **p, const unsigned char *e) {
    uint32_t c = *(*p)++;
    if (c < 128) return c;
    if (c < 0xC2 || c > 0xF4) return UINT32_MAX;
    int n = c >= 0xF0 ? 3 : c >= 0xE0 ? 2 : 1;
    c &= 0x3F >> n;
    for (int i = 0; i < n; i++) {
        if (*p == e || (**p & 0xC0) != 0x80) return UINT32_MAX;
        c = c << 6 | (*(*p)++ & 63);
    }
    if ((n == 2 && c < 0x800) || (n == 3 && c < 0x10000) || (c >= 0xD800 && c <= 0xDFFF) || c > 0x10FFFF) return UINT32_MAX;
    return c;
}
static uint32_t harf(const unsigned char **p, const unsigned char *e) {   /* 0 means ignore the mark */
    static const struct { uint16_t k; char h; } T[] = {
        {0xC7,'c'},{0xE7,'c'},{0xD6,'o'},{0xF6,'o'},{0xDC,'u'},{0xFC,'u'},{0xC2,'a'},{0xE2,'a'},{0xCE,'i'},{0xEE,'i'},
        {0xDB,'u'},{0xFB,'u'},{0x11E,'g'},{0x11F,'g'},{0x130,'i'},{0x131,'i'},{0x15E,'s'},{0x15F,'s'} };
    uint32_t c = utf8(p, e);
    if (c < 128) return c >= 'A' && c <= 'Z' ? c + 32 : c;
    for (unsigned i = 0; i < sizeof T / sizeof *T; i++) if (T[i].k == c) return T[i].h;
    return c;
}
static int kelime_mi(uint32_t c) { return (c >= '0' && c <= '9') || (c >= 'a' && c <= 'z') || (c >= 0xC0 && c < 0x2000 && c != 0xD7 && c != 0xF7); }
/* Write the next normalized word to k and return its length. */
static int kelime(const unsigned char **p, const unsigned char *e, char k[32]) {
    int n = 0;
    while (*p < e) {
        uint32_t c = harf(p, e);
        if (!c || (c >= 0x300 && c < 0x370)) continue;
        if (!kelime_mi(c)) { if (n) break; continue; }
        if (n < 31) k[n++] = c < 128 ? (char)c : (char)(128 | (c & 127));
    }
    k[n] = 0; return n;
}
static void sade(const char *s, char *o, size_t b) {
    const unsigned char *p = (const unsigned char *)s, *e = p + strlen(s); size_t n = 0;
    while (p < e && n + 1 < b) {
        const unsigned char *q = p; uint32_t c = harf(&p, e);
        if (c < 128) o[n++] = (char)c;
        else {
            char h = n ? o[n - 1] : 0;                       /* combining Turkish marks */
            if ((c == 0x307 && h == 'i') || (c == 0x306 && h == 'g') || (c == 0x308 && (h == 'o' || h == 'u'))
                || (c == 0x327 && (h == 's' || h == 'c')) || (c == 0x302 && (h == 'a' || h == 'i' || h == 'u'))) continue;
            if (n + (size_t)(p - q) >= b) break;
            while (q < p) o[n++] = (char)*q++;
        }
    }
    o[n] = 0;
}
static uint32_t ozet(const char *s) { uint32_t h = 2166136261u; while (*s) h = (h ^ (unsigned char)*s++) * 16777619u; return h; }
static uint32_t log16(uint32_t v) {          /* integer 16 * log2(v) */
    uint32_t t = 0, k; while (v >> (t + 1)) t++;
    k = t >= 4 ? (v >> (t - 4)) & 15 : (v << (4 - t)) & 15; return t * 16 + k;
}

/* Line-oriented file reader */
#ifndef KART
static unsigned char tampon[AKB / 2], satir[PARCA + 1];
#endif
typedef struct { int f; uint32_t n, i, yer; } Oku;
static const char *tam_yol(const char *y) { snprintf(yolb, sizeof yolb, "%s/%s", kok, y); return yolb; }
static void dogrula(int,const Not*);
/* Each unpacked file leaves kernel metadata (hundreds to thousands of bytes per note on JFFS2). To avoid an out-of-memory kill,
 * drop it every few files. Packed notes need no such step. */
static void cekirdek_birak(void) {
#ifdef KART
    static int say, f=-1;
    if (say++%3) return;
    struct ifreq r; memset(&r,0,sizeof r); strcpy(r.ifr_name,"wlan0");
    if (f<0) f=socket(AF_INET,SOCK_DGRAM|SOCK_CLOEXEC,0);
    if (f>=0) ioctl(f,SIOCDEVPRIVATE+4,&r);
    /* RCU actually releases entries only once we yield the processor. */
    nanosleep(&(struct timespec){0,2000000},NULL);
#endif
}
static int oku_ac(Oku *o, const Not *n) {
    const char *y=pfd>=0 ? NULL : M(n->yol);
    ofset=0; sinir=n->boy;
    o->n = o->i = o->yer = 0;
    if (pfd>=0) {
        if (pencere) {
            if (yol_fd<0 || bolum!=n->zaman/2097152) {
                yol_kapat(); yol_fd=seg_ac(n->zaman); bolum=n->zaman/2097152;
            }
            o->f=yol_fd;
        } else o->f=seg_ac(n->zaman);
        if (!ikinci) dogrula(o->f,n);
        ofset=n->zaman%2097152;
        if (!pencere && lseek(o->f,ofset,SEEK_SET)<0) son("cannot read pack");
    } else { cekirdek_birak(); o->f = open(tam_yol(y), O_RDONLY); }
    if (o->f < 0 && errno == ENOMEM) son("out of memory opening note");
    return o->f >= 0;
}
/* Read up to PARCA bytes, breaking long lines at whitespace or character boundaries. */
static int satir_al(Oku *o) {
    int n = 0;
    for (;;) {
        if (o->i == o->n) {
            size_t kalan=sinir-o->yer-n;
            if(!kalan) break;
            size_t u=kalan<sizeof tampon?kalan:sizeof tampon;
            ssize_t r=pencere && pfd>=0 ? (pread_hepsi(o->f,tampon,u,ofset+o->yer+n)?(ssize_t)u:-1) : read(o->f,tampon,u);
            if (r < 0) { if (errno == EINTR) continue; son("cannot read note (%s)", strerror(errno)); }
            if (!r) break;
            o->n = (uint32_t)r; o->i = 0;
        }
        size_t m=o->n-o->i;
        if (m>(size_t)(PARCA-n)) m=PARCA-n;
        unsigned char *sonu=memchr(tampon+o->i,'\n',m);
        if (sonu) m=sonu-(tampon+o->i)+1;
        memcpy(satir+n,tampon+o->i,m);
        o->i+=m; n+=m;
        if (satir[n - 1] == '\n') break;
        if (n == PARCA) {
            int k = n; while (k > PARCA - 200 && satir[k - 1] != ' ') k--;
            if (k == PARCA - 200) { k = n; while (k > n - 4 && (satir[k - 1] & 0xC0) == 0x80) k--; if (satir[k - 1] >= 0xC0) k--; }
            if (k < n) { if (lseek(o->f, (off_t)(ofset+o->yer + (uint32_t)k), SEEK_SET) < 0) son("cannot read note (%s)", strerror(errno)); o->n = o->i = 0; n = k; }
            break;
        }
    }
    satir[n] = 0; o->yer += (uint32_t)n; return n;
}
static int parca_oku(int f, const Parca *p) {
    ssize_t t = 0, r;
    Parca kes=*p; p=&kes;
    if (p->yer>=sinir) { satir[0]=0; return 0; }
    if (kes.boy>sinir-p->yer) kes.boy=sinir-p->yer;
    if (lseek(f, (off_t)ofset+p->yer, SEEK_SET) < 0) son("cannot read note (%s)", strerror(errno));
    while (t < p->boy) {
        r = read(f, satir + t, (size_t)(p->boy - t));
        if (r < 0) { if (errno == EINTR) continue; son("cannot read note (%s)", strerror(errno)); }
        if (!r) break;
        t += r;
    }
    satir[t] = 0; return (int)t;
}

/* Note list */
static int md_mi(const char *a) { size_t n = strlen(a); return n > 3 && !strcmp(a + n - 3, ".md"); }
/* Reuse the idle line buffer during path scans. On small indexes,
 * filter candidates with a two-byte hash and confirm matches by full path. */
static int tara(char *y) {
    struct { DIR *k; size_t n; } st[DERIN + 1];
    struct dirent *e; struct stat s; int d = 0;
    st[0].k = opendir(tam_yol(y)); st[0].n = 0;
    if (!st[0].k) son("cannot open notes folder: %s (%s)", kok, strerror(errno));
    while (d >= 0) {
        errno = 0; e = readdir(st[d].k);
        if (!e && errno) son("cannot read directory (%s)", strerror(errno));
        if (!e) { closedir(st[d].k); d--; if (d >= 0) y[st[d].n] = 0; continue; }
        size_t n = st[d].n, u = strlen(e->d_name);
        if (e->d_name[0] == '.' || e->d_name[0] == '_' || n + u + 2 > YOL) continue;
        if (n) y[n] = '/';
        memcpy(y + n + !!n, e->d_name, u + 1);
        cekirdek_birak();
        if (!lstat(tam_yol(y), &s)) {
            if (S_ISDIR(s.st_mode) && d < DERIN) {
                DIR *alt = opendir(tam_yol(y));
                if (!alt && errno == ENOMEM) son("out of memory opening directory");
                if (alt) { d++; st[d].k = alt; st[d].n = n + !!n + u; continue; }
            } else if (S_ISREG(s.st_mode) && md_mi(y)) {
                    if (nn >= 65535) son("at most 65535 notes");
                    uint32_t yol = metin_ekle(y, strlen(y));
                    dizi_buyut(&dN, nn + 1);
                    *R(nn++)=(Sat){.yer=yol};
            }
        } else if (errno == ENOMEM) son("out of memory for note metadata");
        y[n] = 0;
    }
    while (d >= 0) closedir(st[d--].k);
    return 1;
}
static int yol_sira(const void *a,const void *b) {
    const Sat *x=a,*y=b; char p[YOL],q[YOL];
    sat_oku(x->yer,p,NULL); sat_oku(y->yer,q,NULL);
    int c=strcmp(p,q);
    return c?c:(x->yer>y->yer)-(x->yer<y->yer);
}
static void listele(void) {
    char y[YOL]={0}; nn=nm=0;
    dizi_kapat(&dN); dizi_kapat(&dM);
    dizi_hazirla(&dN,sizeof(Sat)); dizi_hazirla(&dM,1);
    if (pfd>=0) paket_tara(1,NULL,0);
    else tara(y);
    if (pfd<0 && nn) dizi_sirala(&dN,nn,yol_sira);
    /* Avoid checking every earlier line for a new name. */
    memset(ak,0,sizeof ak);
    for (uint32_t i=0;i<nn;i++) {
        if (pfd<0) {
            char a[YOL]; sade(M(i|AD),a,sizeof a);
            R(i)->hash=(uint16_t)ozet(a);
        }
        uint32_t h=R(i)->hash%(sizeof ak*8);
        unsigned char bit=1u<<(h%8);
        if (!(ak[h/8]&bit)) { ak[h/8]|=bit; continue; }
        for (uint32_t j=0;j<i;j++) if (R(j)->hash==R(i)->hash) {

            const char *p=M(i),*q=M(j),*l=strrchr(p,'/'),*r=strrchr(q,'/');
            if (!strcmp(l?l+1:p,r?r+1:q)) { R(i)->bayrak|=CIFT; R(j)->bayrak|=CIFT; }
        }
    }
}
typedef struct { int16_t x,y; int32_t sx,sy; } Nokta;
typedef struct { int16_t x,y; } XY;
static Dizi konum,gruplar;
#define GR(i) AL(gruplar,uint32_t,i)
#define P(i) YER(konum,Nokta,i)
static Not *not_yer(uint32_t i) {
    if (tek_no==i) return &tek_not;
    static Not ring[8]; static unsigned j;
    Not *n=&ring[j++%8]; Sat t=*R(i);
    *n=(Not){.yol=i,.ad=AD|i,.bayrak=t.bayrak,.derece=t.derece,.grup=t.grup};
    char y[YOL]; sat_oku(t.yer,y,n);
    if (pfd<0) {
        struct stat st;
        static uint32_t onceki=UINT32_MAX;
        if (onceki!=i) { onceki=i; cekirdek_birak(); }
        if (lstat(tam_yol(y),&st) || !S_ISREG(st.st_mode)) son("cannot read note");
        n->boy=st.st_size; n->zaman=st.st_mtime;
    }
    uint32_t h=ozet(y);
    n->x=puan_x(n)<=10?puan_x(n)*100:(int)(h%1001)-500;
    n->y=puan_y(n)<=10?puan_y(n)*100:(int)((h/1001)%1001)-500;
    if (konum.el==sizeof(XY)) {
        XY p=AL(konum,XY,i);
        if (p.x!=2000) { n->x=p.x; n->y=p.y; }
    }
    return n;
}
/* Name resolution */
static const char *govde(const char *y) { const char *s = strrchr(y, '/'); return s ? s + 1 : y; }
 /* Not.ad holds the name hash until scanning ends. */
typedef struct { uint16_t hash, adet; } BagOzet;
static Dizi kaynaklar;
#define BOZ(i) YER(kaynaklar,BagOzet,(i))
static int bag_bul(const char *h) {            /* exact match by path first, then name */
    char a[YOL], b[YOL]; int bulunan = -1; uint32_t o;
    sade(h, a, sizeof a); o = ozet(govde(a));
    for (uint32_t i = 0; i < nn; i++) {
        if ((kaynaklar.b ? BOZ(i)->hash : R(i)->hash) != (uint16_t)o) continue;
        sade(M(i), b, sizeof b); b[strlen(b) - 3] = 0;
        if (!strcmp(a, b)) return (int)i;
        if (bulunan < 0 && !strcmp(govde(a), govde(b))) bulunan = (int)i;
    }
    return bulunan;
}
static int not_bul(const char *h) {            /* allow partial names in user requests */
    if (md_mi(h)) for (uint32_t j=0;j<nn;j++)
        if (!(R(j)->bayrak&GIZLI) && !strcmp(M(j),h)) return (int)j;
    char a[YOL], b[YOL]; int i = bag_bul(h), say = 0, son_ = -1;
    if (i >= 0 && !(N((uint32_t)i)->bayrak & GIZLI)) return i;
    sade(h, a, sizeof a);
    for (uint32_t j = 0; j < nn; j++) { sade(M(N(j)->ad), b, sizeof b); if (!(N(j)->bayrak & GIZLI) && strstr(b, a)) { say++; son_ = (int)j; } }
    if (say == 1) return son_;
    if (!say) son("no note named '%s'", h);
    printf("'%s' matches several notes, pick one:\n", h);
    for (uint32_t j = 0; j < nn; j++) { sade(M(N(j)->ad), b, sizeof b); if (!(N(j)->bayrak & GIZLI) && strstr(b, a)) printf("%s\n", M(N(j)->ad)); }
    exit(2);
}

/* Index construction for chunks, links and words */
static int puan_oku(const char *d) {
    int eksi = *d == '-', v = 0;
    if (eksi || *d == '+') d++;
    if (!*d) return PUAN_BOS;
    for (; *d; d++) {
        if (*d < '0' || *d > '9') return PUAN_BOS;
        v = v * 10 + (*d - '0'); if (v > 10) return PUAN_BOS;
    }
    return eksi ? -v : v;
}
static void ust_bilgi(uint32_t ni, char *s) {
    char k[32], *d = strchr(s, ':'), *e; if (!d) return;
    *d++ = 0; while (*d == ' ' || *d == '\t') d++;
    for (e = d; *e && *e != '#' && *e != '\n' && *e != '\r'; e++) {}
    while (e > d && (e[-1] == ' ' || e[-1] == '\t')) e--;
    *e = 0;
    sade(s, k, sizeof k);
    if (!strcmp(k, "basari")) puan_koy(N(ni), X_BIT, puan_oku(d));
    else if (!strcmp(k, Y_ALAN)) puan_koy(N(ni), Y_BIT, puan_oku(d));
    else if (!strcmp(k, "type") && !strcmp(d, "dashboard")) N(ni)->bayrak |= GIZLI;
    else if (!strcmp(k, "verified") && !strcmp(d, "true")) N(ni)->bayrak |= DOGRU;
    else if (!strcmp(k, "status") && (!strcmp(d, "superseded") || !strcmp(d, "archive"))) N(ni)->bayrak |= ESKI;
    else if (!strcmp(k, "project") && *d && strcmp(d, "global")) {
        N(ni)->grup=ozet(d)|1;
    }
    else if (!strcmp(k, "updated") && strlen(d) == 10) memcpy(N(ni)->tarih, d, 10);
}
/* Keep the stronger operator for duplicate pairs, preferring ≠ on ties. */
static const int agirlik[] = { 4, 10, 5, -10 };
static int guclu_mu(int yeni, int eski) {
    return yeni == ZIT || abs(agirlik[yeni]) > abs(agirlik[eski]);
}
/* Small indexes use two 11-bit note IDs and a 2-bit type. Disk still uses Bag.
 * Keep each source's targets sorted during insertion. */
typedef struct { uint8_t a, b, ust; } KisaBag;
static size_t bag_boyu(void) { return nn <= 2048 ? sizeof(KisaBag) : sizeof(Bag); }
static inline Bag dar_bag(const void *p) {
    KisaBag k = *(const KisaBag *)p;
    return (Bag){ k.a | ((k.ust & 7) << 8), k.b | ((k.ust & 56) << 5), k.ust >> 6, 0 };
}
static inline Bag bag_coz(const void *p) { return dB.el==sizeof(Bag)?*(const Bag*)p:dar_bag(p); }
/* Page links in from the persistent index for dense graphs. */
static off_t bag_adres;
static uint32_t ilk_bag=UINT32_MAX;
static Bag paketten_bag(uint32_t i);
static inline Bag bag_ham(uint32_t i) {
    if (bag_adres<0) return paketten_bag(i);
    if (!bag_adres) return bag_coz(dizi_yer(&dB,i));
    uint32_t ilk=i/dB.bp*dB.bp;
    if (ilk_bag!=ilk) {
        uint32_t n=nb-ilk<dB.bp?nb-ilk:dB.bp;
        if (!pread_hepsi(dizin_fd,dizi_yer(&dB,0),n*dB.el,bag_adres+(off_t)ilk*dB.el))
            son("missing link index");
        ilk_bag=ilk;
    }
    Bag b=bag_coz(dizi_yer(&dB,i-ilk));
    if (b.a>=nn || b.b>=nn || b.tur>ZIT) son("bad link index");
    return b;
}
#ifdef LUA_KART
/* A card relation whose condition holds right now signs its plain link while discovery runs. Nothing is stored. */
enum { KOSUL = 24 };
static Bag kosul[KOSUL]; static uint32_t nkosul;
static inline Bag bag_al(uint32_t i) {
    Bag b = bag_ham(i);
    if (nkosul && b.tur == BAG) for (uint32_t k = 0; k < nkosul; k++) if (kosul[k].a == b.a && kosul[k].b == b.b) b.tur = kosul[k].tur;
    return b;
}
#else
#define bag_al bag_ham
#endif
static void bag_koy(uint32_t i, Bag b) {
    if (dB.el == sizeof(Bag)) AL(dB, Bag, i) = b;
    else AL(dB, KisaBag, i) = (KisaBag){ b.a, b.b, (b.a >> 8) | ((b.b >> 8) << 3) | (b.tur << 6) };
}
static void bag_ekle(int a, int b, int tur) {
    uint32_t i = nb;
    while (i) {
        Bag once = bag_al(i - 1);
        if (once.a != a || once.b < b) break;
        if (once.b == b) {
            if (guclu_mu(tur, once.tur)) { once.tur = (uint16_t)tur; bag_koy(i - 1, once); }
            return;
        }
        i--;
    }
    dizi_buyut(&dB, nb + 1);
    for (uint32_t j = nb++; j > i; j--) bag_koy(j, bag_al(j - 1));
    bag_koy(i, (Bag){ (uint16_t)a, (uint16_t)b, (uint16_t)tur, 0 });
}
typedef struct { int denklem, tur, acik, ayir, n; char once, ad[YOL]; } BagSatir;
static void baglar(int a, char *s, BagSatir *d) {
    if (!d->once) d->denklem = !strncmp(s, "Brain-Eq:", 9);
    for (; *s; s++) {
        if (*s == '\n') { d->once = 0; d->acik = d->tur = 0; break; }
        if (*s == '[' && d->once == '[') {
            d->acik = 1; d->n = d->ayir = d->once = 0; continue;
        }
        if (d->acik) {
            if (*s == ']' && d->once == ']') {
                if (d->n < YOL) {
                    d->ad[d->n] = 0; int b = bag_bul(d->ad);
                    /* A new path can change unresolved links or short-name matches. */
                    if (b<0 || strchr(M(b),'/')) N(a)->bayrak|=AD_BAGI;
                    if (b >= 0 && b != a) bag_ekle(a, b, d->tur);
                }
                d->acik = d->once = 0; continue;
            }
            if (!d->ayir && d->once == ']' && d->n < YOL) d->ad[d->n++] = ']';
            if (*s == '|' || *s == '#') d->ayir = 1;
            if (!d->ayir && *s != ']' && d->n < YOL) d->ad[d->n++] = *s;
        } else if (d->denklem) {
            if (*s == '=') d->tur = ES;
            else if (!strncmp(s, "≈", 3)) d->tur = KISMI;
            else if (!strncmp(s, "≠", 3)) d->tur = ZIT;
        }
        d->once = *s;
    }
}

                                      /* note count per word bucket and words in one note */
static uint32_t nsay;
static void kelime_say(uint32_t h) {
    uint32_t i = h % (uint32_t)SAYAC; if (!h) h = 1;
    while (YER(d_say, Say, i)->n && YER(d_say, Say, i)->k != h) i = (i + 1) % (uint32_t)SAYAC;
    if (!YER(d_say, Say, i)->n) { if (nsay > (uint32_t)SAYAC * 3 / 4) return; nsay++; YER(d_say, Say, i)->k = h; }
    YER(d_say, Say, i)->n++;
}
static void kelimeleri_say(const unsigned char *p, int n) {
    char k[32]; const unsigned char *e = p + n; int b;
    while ((b = kelime(&p, e, k))) if (b >= 4 && !(k[0] >= '0' && k[0] <= '9')) kelime_say(ozet(k));
}
static int kelime_topla,bag_topla;
static void (*islem)(uint32_t,const Parca*);
static void parca_kapat(uint32_t ni, Parca *p) {
    if (!p->boy) return;
    if (N(ni)->parca == UINT16_MAX) son("too many chunks in note");
    if (islem) islem(ni,p);
    np++; N(ni)->parca++; p->yer += p->boy; p->boy = 0;
}
static int ust_mu(void) { return !strcmp((char *)satir, "---\n") || !strcmp((char *)satir, "---\r\n"); }
/* A continued line does not start a field. */
static int ust_satir(uint32_t boy, int b, uint32_t yer, int *devam) {
    int once = *devam;
    *devam = satir[b - 1] != '\n' && yer < boy;
    if (once || *devam || memchr(satir, 0, (size_t)b)) return 0;
    return ust_mu() || !strcmp((char *)satir, "---") ? -1 : 1;
}
/* Pass one splits notes into chunks, resolves links and counts notes per word. */
static void not_isle(uint32_t i, int yalniz_bag) {
    Oku o; Parca p = {0, 0, 0, 0}; uint32_t bas; int b, ust = 0, kod = 0, ilk = 1, icerik = 0, devam = 0;
    BagSatir d = {0}; puan_koy(N(i), X_BIT, PUAN_BOS); puan_koy(N(i), Y_BIT, PUAN_BOS); N(i)->ilk = np;
    if (!oku_ac(&o, N(i))) { fprintf(stderr, "memory: warning: cannot read %s\n", M(i)); return; }
    if (kelime_topla) { dizi_sifirla(&d_say); nsay = 0; }
    govde_fd=o.f;
    while (bas = o.yer, (b = satir_al(&o))) {
        if (ilk) { ilk = 0; if (ust_mu()) { ust = 1; continue; } }
        if (ust) {
            int tur = ust_satir(N(i)->boy, b, o.yer, &devam);
            if (tur < 0) { ust = 0; p.yer = p.baslik = o.yer; }
            else if (tur) ust_bilgi(i, (char *)satir);
            continue;
        }
        if (!strncmp((char *)satir, "```", 3)) kod = !kod;
        if (yalniz_bag) { baglar((int)i, (char *)satir, &d); continue; }
        int baslik = !kod && satir[0] == '#' && strspn((char *)satir, "#") < 7 && satir[strspn((char *)satir, "#")] == ' ';
        int bosluk = strspn((char *)satir, " \t\r\n") == (size_t)b;
        /* new heading, full chunk or end of a sufficiently long paragraph */
        if ((baslik && icerik && p.boy >= 250) || p.boy + b > PARCA) { parca_kapat(i, &p); icerik = 0; }
        if (baslik && !icerik) p.baslik = bas;
        if (!baslik && !bosluk) icerik = 1;
        p.boy = (uint16_t)(p.boy + b);
        if (kelime_topla) kelimeleri_say(satir,b);
        if (bag_topla) baglar((int)i, (char *)satir, &d);
        if (bosluk && icerik && p.boy > PARCA * 2 / 3) { parca_kapat(i, &p); icerik = 0; }
    }
    if (!yalniz_bag) parca_kapat(i, &p);
    if (o.f!=yol_fd) close(o.f);
    if (ust) fprintf(stderr, "memory: warning: the --- block at the top of %s is not closed, note skipped\n", M(i));
    if (!kelime_topla) return;
    if (!(N(i)->bayrak & GIZLI)) for (uint32_t j = 0; j < (uint32_t)SAYAC; j++) {
        Say *sj = YER(d_say, Say, j);
        if (sj->n) {
            uint32_t bk = sj->k % (uint32_t)KOVA;
            if (d_df.el == 1) { uint8_t *q = YER(d_df, uint8_t, bk); if (*q < 255) (*q)++; }
            else { uint16_t *q = YER(d_df, uint16_t, bk); if (kelime_topla<0) { if (*q) (*q)--; } else if (*q < 65535) (*q)++; }
        }
    }
}
/* Without a current link index, expand only the requested source.
 * Save the name hash since commands can reuse Sat.hash. */
static Bag paketten_bag(uint32_t i) {
    static uint32_t bas,son_bag;
    if (i<bas || i>=son_bag) {
        uint32_t a=0;
        bas=0;
        while (a<nn && bas+BOZ(a)->adet<=i) { bas+=BOZ(a)->adet; a++; }
        if (a==nn) son("invalid link order");
        uint32_t toplam=nb;
        bag_adres=0; nb=0;
        tek_not=*N(a); tek_no=a; not_isle(a,1); tek_no=UINT32_MAX;
        if (nb!=BOZ(a)->adet) son("link count changed");
        son_bag=bas+nb; nb=toplam; bag_adres=-1;
    }
    return bag_coz(dizi_yer(&dB,i-bas));
}
/* Pass two selects distinctive words that occur often in relatively few notes. */
static int yeniden_say(const Not *n) {
    Oku o; int b, ust = 0, ilk = 1, devam = 0;
    if (n->bayrak & GIZLI || !oku_ac(&o,n)) return 0;
    dizi_sifirla(&d_say); nsay = 0;
    while ((b = satir_al(&o))) {
        if (ilk) { ilk = 0; if (ust_mu()) { ust = 1; continue; } }
        if (ust) { if (ust_satir(n->boy, b, o.yer, &devam) < 0) ust = 0; continue; }
        kelimeleri_say(satir, b);
    }
    if (o.f!=yol_fd) close(o.f);
    return 1;
}
static void imza_cikar(uint32_t i,uint32_t gorunen,Imza *s) {
    int dolu=0;
    if (!yeniden_say(N(i))) return;
    for (uint32_t j = 0; j < (uint32_t)SAYAC; j++) {
        Say *sj = YER(d_say, Say, j);
        if (sj->n) {
            uint32_t bk = sj->k % (uint32_t)KOVA;
            uint32_t d = d_df.el == 1 ? (uint32_t)AL(d_df, uint8_t, bk) : (uint32_t)AL(d_df, uint16_t, bk), w; int k;
            if (nn<=500 && d>255) d=255;
            if (d < 2 || d * 2 > gorunen) continue;               /* unique words cannot link notes, ubiquitous words cannot distinguish them */
            w = (16 + log16(sj->n)) * log16(gorunen * 16 / d) / 64; if (w > 255) w = 255; if (!w) w = 1;
            for (k = dolu < IMZA ? dolu++ : IMZA; k > 0 && (s->w[k - 1] < w || (s->w[k - 1] == w && s->k[k - 1] > sj->k)); k--)
                if (k < IMZA) { s->k[k] = s->k[k - 1]; s->w[k] = s->w[k - 1]; }
            if (k < IMZA) { s->k[k] = sj->k; s->w[k] = (uint8_t)w; }
        }
    }
    for (int a = 1; a < dolu; a++) for (int k = a; k && s->k[k - 1] > s->k[k]; k--) {   /* sort by word */
        uint32_t t = s->k[k]; uint8_t w = s->w[k]; s->k[k] = s->k[k - 1]; s->w[k] = s->w[k - 1]; s->k[k - 1] = t; s->w[k - 1] = w; }
}

/* Coordinates */
static uint32_t kok_al(uint64_t v) {                          /* integer square root */
    uint64_t r = 0, b = (uint64_t)1 << 62; while (b > v) b >>= 2;
    for (; b; b >>= 2) if (v >= r + b) { v -= r + b; r = (r >> 1) + b; } else r >>= 1;
    return (uint32_t)r;
}
static const char *kisa_ad(const Not *n) {                    /* strip the leading date from a name such as 2026-01-31-name */
    const char *a = M(n->ad); int i = 0; while (i < 11 && a[i] && (i == 4 || i == 7 || i == 10 ? a[i] == '-' : a[i] >= '0' && a[i] <= '9')) i++;
    return i == 11 && a[i] ? a + i : a;
}
static int harf_say(const char *a) { int n = 0; for (; *a; a++) n += ((unsigned char)*a & 0xC0) != 0x80; return n; }
/* Image size in pixels grows with note count to fit labels. */
static void boyut(int *en, int *boy) {
    uint32_t g = 0, gen = 0;
    for (uint32_t i = 0; i < nn; i++) if (!(N(i)->bayrak & GIZLI)) {
        g++;
        if (puan_x(N(i)) == PUAN_BOS && puan_y(N(i)) == PUAN_BOS) {
            int h = harf_say(kisa_ad(N(i))); gen += (uint32_t)(h > 26 ? 26 : h);
        }
    }
    if (gen / 10 > g) g = gen / 10;           /* fit long names in the center */
    int f = g > 60 ? (int)kok_al((uint64_t)g * 10000 / 60) : 100; *en = 16 * f; *boy = 10 * f;
}
static char dizin_yol[YOL + 64];

static int yaz_hepsi(int f, const void *p, size_t n) {
    const char *c = p; ssize_t r;
    while (n) {
        r = write(f, c, n);
        if (r < 0) { if (errno == EINTR) continue; return 0; }
        if (!r) return 0;
        c += r; n -= (size_t)r;
    }
    return 1;
}
static int oku_hepsi(int f, void *p, size_t n) {
    char *c = p; ssize_t r;
    while (n) {
        r = read(f, c, n);
        if (r < 0) { if (errno == EINTR) continue; return 0; }
        if (!r) return 0;
        c += r; n -= (size_t)r;
    }
    return 1;
}
static int pread_hepsi(int f, void *p, size_t n, off_t yer) {
    char *c = p; ssize_t r;
    if (pencere && (f==yol_fd || f==tarama_fd)) {
        uint32_t no=f==yol_fd?bolum:tarama_no;
        while(n) {
            if (no!=pencere_no || yer<alt || yer>=ust_son) {
                do r=pread(f,pencere,SAYFA,yer); while(r<0 && errno==EINTR);
                if (r<=0) return 0;
                alt=yer; ust_son=yer+r; pencere_no=no;
            }
            size_t b=ust_son-yer;
            if (b>n) b=n;
            memcpy(c,pencere+(yer-alt),b); c+=b; n-=b; yer+=b;
        }
        return 1;
    }
    while (n) {
        r = pread(f, c, n, yer);
        if (r < 0) { if (errno == EINTR) continue; return 0; }
        if (!r) return 0;
        c += r; n -= (size_t)r; yer += r;
    }
    return 1;
}
static void esitle(int);
static void ust_esitle(const char *);
static void dizin_vazgec(void) {
    if (yeni_fd < 0) return;
    close(yeni_fd); yeni_fd = -1;
    snprintf(yolb, sizeof yolb, "%s.yeni", dizin_yol);
    unlink(yolb);
}
static int bag_sira(const void *x, const void *y) {
    const Bag *a = x, *b = y;
    return a->a != b->a ? (int)a->a - (int)b->a : (int)a->b - (int)b->b;
}
static int bellek_bag_sira(const void *a, const void *b) {
    Bag x = bag_coz(a), y = bag_coz(b);
    return bag_sira(&x, &y);
}
static uint32_t bag_ara(Bag t) {
    uint32_t l = 0, r = nb;
    if (bag_adres<0) {
        for (uint32_t i=0;i<t.a;i++) l+=BOZ(i)->adet;
        r=l+BOZ(t.a)->adet;
    }
    while (l < r) {
        uint32_t m = l + (r - l) / 2;
        Bag orta = bag_al(m);
        int c = bag_sira(&t, &orta);
        if (!c) return m;
        if (c < 0) r = m; else l = m + 1;
    }
    return UINT32_MAX;
}
static uint32_t ters(uint32_t i) {
    Bag b = bag_al(i);
    return bag_ara((Bag){ b.b, b.a, 0, 0 });
}
#define OZ(i) R(i)
static int projesiz;
static Not incele(uint32_t i) {
    tek_not=*N(i); tek_no=i;
    tek_not.bayrak&=CIFT;
    tek_not.grup=0;
    not_isle(i,0);
    tek_no=UINT32_MAX;
    projesiz=!tek_not.grup;
    if (projesiz) {
        char y[YOL]; strcpy(y,M(i)); char *d=strchr(y,'/');
        if (d) { *d=0; tek_not.grup=ozet(y)|1; }
    }
    R(i)->bayrak=tek_not.bayrak; R(i)->grup=tek_not.grup;
    Not v=*N(i);
    tek_not.x=v.x; tek_not.y=v.y;
    return tek_not;
}
typedef struct { uint32_t yer; uint16_t parca,bayrak; int16_t x,y; Imza s; uint32_t crc; } Damga;
static uint32_t gor, bayt, toplam_bag, eski_n;
static void bildirim(void) {
    printf("%u notes, %u chunks, %u links, %u bytes of text\n",gor,np,toplam_bag,bayt);
}
static uint32_t son_konum(void) { return pfd<0?0:son_seg*2097152+paket_son; }
/* Fixed log of the last 64 changes. Update a known base record
 * directly in its slot. Persist the pack before each write. */
enum { EKLER=64 };
static off_t temel_son;
static off_t damga_yeri(uint32_t i) { return temel_son+(off_t)i*sizeof(Damga); }
static int damga_oku(int f,uint32_t i,Damga *t) {
    return pread_hepsi(f,t,sizeof *t,damga_yeri(i)) && t->crc==crc_ekle(~0u,t,sizeof *t-4);
}
static int bas_oku(int f,Bas *b) {
    return f>=0 && pread_hepsi(f,b,sizeof *b,0) && !memcmp(b->sihir,"BEL16B5",8)
        && b->not_<=65535 && b->crc==crc_ekle(~0u,b,sizeof *b-4);
}
static void esle(void) {
    for (uint32_t i=0;i<nn;i++) R(i)->derece=0;
    if (dizin_fd<0) return;
    for (uint32_t k=0;k<eski_n+EKLER;k++) {
        Damga t;
        if (!damga_oku(dizin_fd,k,&t)) continue;
        if (k<nn && R(k)->yer==t.yer) R(k)->derece=k+1;
        else for (uint32_t i=0;i<nn;i++) if (R(i)->yer==t.yer) { R(i)->derece=k+1; break; }
    }
}
/* Use 4 bytes for position and 8 for two weighted sums. During a full build
 * reuse the obsolete name hash field for weight. */
static int kis(int x) { return x<-500?-500:x>500?500:x; }
static uint32_t kar(uint32_t h) {
    h^=h>>16; h*=0x7feb352du; h^=h>>15; h*=0x846ca68bu; return h^(h>>16);
}
static void koy(uint32_t i,int x,int y) {
    Not n={.bayrak=R(i)->bayrak};
    P(i)->x=puan_x(&n)<=10?puan_x(&n)*100:kis(x);
    P(i)->y=puan_y(&n)<=10?puan_y(&n)*100:kis(y);
}
static void ayir(uint32_t i,int yerel) {
    int x=P(i)->x,y=P(i)->y;
    Not n={.bayrak=R(i)->bayrak};
    if (puan_x(&n)<=10 && puan_y(&n)<=10) return;
    for (int k=0;k<1024;k++) {
        uint32_t j=0;
        for (;j<nn;j++) {
            if (j==i || (!yerel && j>i && R(j)->hash)) continue;
            if (P(i)->x/5==P(j)->x/5 && P(i)->y/5==P(j)->y/5) break;
        }
        if (j==nn) return;
        int r=6+k/3;
        uint32_t h=kar(i*1024+k);
        koy(i,x+(int)(h%(2*r+1))-r,y+(int)((h>>16)%(2*r+1))-r);
    }
}
static void cek(uint32_t i,uint32_t j,int tur,uint16_t *w) {
    int a=tur==ES?6:tur==KISMI?4:1;
    int x=P(j)->x,y=P(j)->y;
    if (gruplar.b) {
        /* Keep fixed axes from dominating the placement of free neighbors. */
        Not n={.bayrak=R(j)->bayrak};
        if (puan_x(&n)>10 && puan_y(&n)>10) a*=5;
        if (GR(i) && GR(i)==GR(j)) a*=2;
    }
    if (tur==ZIT) {
        int dx=P(i)->x-x,dy=P(i)->y-y;
        int boy=abs(dx)+abs(dy);
        if (!boy) { dx=i<j?1:-1; boy=1; }
        x=P(i)->x+dx*150/boy; y=P(i)->y+dy*150/boy; a=3;
    }
    if (*w>65535-a) return;
    P(i)->sx+=x*a; P(i)->sy+=y*a; *w+=a;
}
static void ortala(uint32_t i,int w,int yerel) {
    if (!w) return;
    uint32_t h=kar(ozet(M(i)));
    int x=P(i)->sx/w,y=P(i)->sy/w;
    if (!yerel && GR(i)) {
        uint32_t g=kar(GR(i));
        int gx=(int)(g%821)-410, gy=(int)((g>>16)%821)-410;
        x=(x*2+gx)/3; y=(y*2+gy)/3;
    }
    int tut=yerel?0:2;
    koy(i,(tut*P(i)->x+x)/(tut+1)+(int)(h%9)-4,
          (tut*P(i)->y+y)/(tut+1)+(int)((h>>16)%9)-4);
}
static uint16_t kok_bul(uint16_t i) {
    while (R(i)->hash!=i) { R(i)->hash=R(R(i)->hash)->hash; i=R(i)->hash; }
    return i;
}
static void harita(void) {
    dizi_ac(&konum,sizeof(Nokta),nn); konum.sinir=nn;
    for (uint32_t i=0;i<nn;i++) R(i)->hash=i;
    /* Separate connected components of positive links in the first pass. Then
       accumulate both directions from the same initial positions in each round. */
    for (int tur=-1;tur<10;tur++) {
        if (tur>=0) for (uint32_t i=0;i<nn;i++) {
            P(i)->sx=P(i)->sy=0; R(i)->hash=0;
        }
        size_t el=bag_boyu();
        for (uint32_t k=0;k<toplam_bag;) {
            size_t u=sizeof ak/el;
            if (u>toplam_bag-k) u=toplam_bag-k;
            if (!pread_hepsi(yeni_fd,ak,u*el,sizeof(Bas)+2*KOVA+k*el)) dizin_hata();
            for (size_t j=0;j<u;j++) {
                Bag b;
                if (el==sizeof b) memcpy(&b,ak+j*el,el);
                else { KisaBag v; memcpy(&v,ak+j*el,el); b=dar_bag(&v); }
                if ((R(b.a)->bayrak|R(b.b)->bayrak)&GIZLI) continue;
                if (tur<0) {
                    if (b.tur==ZIT) continue;
                    uint16_t a=kok_bul(b.a),c=kok_bul(b.b);
                    R(a>c?a:c)->hash=a<c?a:c;
                } else {
                    cek(b.a,b.b,b.tur,&R(b.a)->hash);
                    cek(b.b,b.a,b.tur,&R(b.b)->hash);
                }
            }
            k+=u;
        }
        for (uint32_t i=0;i<nn;i++) {
            if (tur<0) {
                uint32_t h=kar(ozet(M(kok_bul(i)))),q=kar(ozet(M(i)));
                if (GR(i)) h=kar(GR(i));
                koy(i,(int)(h%861)-430+(int)(q%101)-50,
                      (int)((h>>16)%861)-430+(int)((q>>16)%101)-50);
            } else if (R(i)->hash) ortala(i,R(i)->hash,0);
            else { Not n=*N(i); koy(i,n.x,n.y); }
        }
    }
    for (uint32_t i=0;i<nn;i++) if (R(i)->hash) ayir(i,0);
}
/* Original map values from hafiza-ilk.c with compact storage */
/* Pages stay in place during calculation, allowing direct access without a pool search. */
typedef struct { unsigned char *p[8]; uint32_t n, el, bp; } Alan;
#define AA(a, T, i) (((T *)(a).p[(i) / (a).bp])[(i) % (a).bp])
enum { HARITA_TEPE = 30000 };                /* use streaming above this map size */
/* Sub-page arrays and array tails share a page since each allocation can cost a page. */
static struct { unsigned char *p; uint16_t dolu, canli; } ortak[16];
static size_t alan_sayfa(const Alan *a, uint32_t k) { uint32_t u = a->n - k * a->bp; return (size_t)(u < a->bp ? u : a->bp) * a->el; }
static void *ortak_ac(size_t b) {
    int bos = -1;
    b = (b + 7) & ~(size_t)7;
    for (int i = 0; i < 16; i++) {
        if (!ortak[i].p) { if (bos < 0) bos = i; }
        else if (ortak[i].dolu + b <= SAYFA) { bos = i; break; }
    }
    if (bos < 0) son("no map pages left");
    if (!ortak[bos].p) { ortak[bos].p = ac(SAYFA); ortak[bos].dolu = ortak[bos].canli = 0; }
    unsigned char *y = ortak[bos].p + ortak[bos].dolu;
    ortak[bos].dolu += (uint16_t)b; ortak[bos].canli++;
    memset(y, 0, b); return y;
}
static void ortak_kapat(unsigned char *y) {
    for (int i = 0; i < 16; i++) if (ortak[i].p && y >= ortak[i].p && y < ortak[i].p + SAYFA) {
        if (!--ortak[i].canli) { kapat(ortak[i].p, SAYFA); ortak[i].p = NULL; }
        return;
    }
}
static void alan_ac(Alan *a, size_t el, uint32_t n) {
    *a = (Alan){ .n = n, .el = (uint32_t)el, .bp = (uint32_t)(SAYFA / el) };
    if (n > 8 * a->bp) son("map too large");
    for (uint32_t k = 0; k * a->bp < n; k++) a->p[k] = n - k * a->bp < a->bp ? ortak_ac(alan_sayfa(a, k)) : ac(alan_sayfa(a, k));
}
static void alan_sifirla(Alan *a) { for (uint32_t k = 0; k * a->bp < a->n; k++) memset(a->p[k], 0, alan_sayfa(a, k)); }
static void alan_kapat(Alan *a) {
    if (a->bp) for (uint32_t k = 0; k * a->bp < a->n; k++) { if (a->n - k * a->bp < a->bp) ortak_kapat(a->p[k]); else kapat(a->p[k], alan_sayfa(a, k)); }
    memset(a, 0, sizeof *a);
}
static Bag alan_bag(const Alan *a, uint32_t i) { return a->el == sizeof(Bag) ? AA(*a, Bag, i) : dar_bag(&AA(*a, KisaBag, i)); }
static uint32_t klasor_grubu(const char *y) {
    char a[YOL]; const char *b = y, *e;
    if (!strncmp(y, "projects/", 9)) y += 9;
    e = strchr(y, '/'); if (!e) e = y == b ? y : y + strlen(y) - 3;
    snprintf(a, sizeof a, "%.*s", (int)(e - y), y);
    return ozet(a) | 1;
}
/* Equal scores share bounds. */
typedef struct { int32_t a, b, c; } Eksen;
typedef struct { int32_t x, y; uint16_t gen; uint8_t px, py; } Yer;
static void sikistir(Yer *p, const Eksen *x, const Eksen *y) {
    if (p->x < x[p->px].a) p->x = x[p->px].a;
    if (p->x > x[p->px].b) p->x = x[p->px].b;
    if (p->y < y[p->py].a) p->y = y[p->py].a;
    if (p->y > y[p->py].b) p->y = y[p->py].b;
}
static void eksen_kur(int p, int olcek, int32_t *a, int32_t *b, int32_t *c) {
    if (p == PUAN_BOS) { *a = olcek / 4; *b = olcek * 3 / 4; *c = olcek / 2; return; }
    int t = (p + 10) * 100, lo = t > 40 ? t - 40 : 0, hi = t + 40 < 2000 ? t + 40 : 2000;
    *a = (int32_t)(((int64_t)lo * olcek + 1999) / 2000);
    *b = (int32_t)((int64_t)hi * olcek / 2000);
    *c = (int32_t)(((int64_t)t * olcek + 1999) / 2000);
}
static void soldan(Alan *s, uint32_t g, const Alan *p) {      /* x order changes little between rounds, so insertion sort suffices */
    for (uint32_t i = 1; i < g; i++) {
        uint16_t v = AA(*s, uint16_t, i); uint32_t j = i; int32_t vx = AA(*p, Yer, v).x;
        while (j) {
            uint16_t u = AA(*s, uint16_t, j - 1); int32_t ux = AA(*p, Yer, u).x;
            if (ux < vx || (ux == vx && u <= v)) break;
            AA(*s, uint16_t, j) = u; j--;
        }
        AA(*s, uint16_t, j) = v;
    }
}
/* Final layout keeps scored axes within score * 100 ± 40 and unscored axes within ±500.
 * Linked notes attract and close neighbors repel to form clusters. */
static void yerles(const Alan *bg, Alan *yx, Alan *yy) {
    int en, boy, R, L; uint32_t g = 0, ng = 0;
    Alan p, hx, hy, s, gx, gy, gn, gi;
#ifdef KART
    /* Reuse idle search result storage to save 528 stack bytes. */
    _Static_assert(44 * sizeof(Eksen) <= sizeof RTC->sonuc, "axis position");
    Eksen *ex = (Eksen *)RTC->sonuc, *ey = ex + 22;
#else
    Eksen ex[22], ey[22];
#endif
    alan_ac(&p, sizeof(Yer), nn); alan_ac(&s, 2, nn); alan_ac(&gi, 2, nn);
    boyut(&en, &boy); en *= 16; boy *= 16; R = 150 * 16; L = 95 * 16;
    for (int i = 0; i < 22; i++) {
        int puan = i == 21 ? PUAN_BOS : i - 10;
        eksen_kur(puan, en, &ex[i].a, &ex[i].b, &ex[i].c);
        eksen_kur(puan, boy, &ey[i].a, &ey[i].b, &ey[i].c);
    }
    for (uint32_t i = 0; i < nn; i++) {
        Not *n = N(i); int px = puan_x(n), py = puan_y(n); int h = harf_say(kisa_ad(n)); if (n->bayrak & GIZLI) continue;
        Yer *pi = &AA(p, Yer, i);
        AA(s, uint16_t, g) = (uint16_t)i; g++; pi->gen = ((h > 26 ? 26 : h) * 6 + 14) * 16;
        pi->px = px == PUAN_BOS ? 21 : (uint8_t)(px + 10);
        pi->py = py == PUAN_BOS ? 21 : (uint8_t)(py + 10);
        pi->x = ex[pi->px].c + (px == PUAN_BOS ? (int32_t)((int64_t)(AA(*yx, int32_t, i) - 500) * en / 4000) : 0);
        pi->y = ey[pi->py].c + (py == PUAN_BOS ? (int32_t)((int64_t)((int)(ozet(M(n->yol)) % 1001) - 500) * boy / 4000) : 0);
        sikistir(pi, ex, ey);
        uint32_t q = ng; for (uint32_t j = 0; j < i; j++) if (!(R(j)->bayrak & GIZLI) && GR(j) == GR(i)) { q = AA(gi, uint16_t, j); break; }
        if (q == ng) ng++;
        AA(gi, uint16_t, i) = (uint16_t)q;
    }
    alan_ac(&hx, 4, nn); alan_ac(&hy, 4, nn);
    alan_ac(&gx, 8, ng); alan_ac(&gy, 8, ng); alan_ac(&gn, 4, ng);
    for (int t = 0; t < 400; t++) {
        int isi = t < 300 ? 100 - t / 4 : 25;
        alan_sifirla(&hx); alan_sifirla(&hy); alan_sifirla(&gx); alan_sifirla(&gy); alan_sifirla(&gn);
        soldan(&s, g, &p);
        for (uint32_t i = 0; i < g; i++) {
            uint32_t si = AA(s, uint16_t, i); Yer *a = &AA(p, Yer, si);
            for (uint32_t j = i + 1; j < g; j++) {
                uint32_t sj = AA(s, uint16_t, j); Yer *b = &AA(p, Yer, sj); int64_t dx = b->x - a->x, dy = b->y - a->y, u, f;
                if (dx >= R) break;
                if (dy >= R || dy <= -R || (u = kok_al((uint64_t)(dx * dx + dy * dy))) >= R) continue;
                if (!u) { dx = 1; u = 1; }
                f = (R - u) * 3 / 10; AA(hx, int32_t, si) -= (int32_t)(f * dx / u); AA(hy, int32_t, si) -= (int32_t)(f * dy / u); AA(hx, int32_t, sj) += (int32_t)(f * dx / u); AA(hy, int32_t, sj) += (int32_t)(f * dy / u);
            }
        }
        for (uint32_t i = 0; i < toplam_bag; i++) {
            Bag bag = alan_bag(bg, i); uint32_t a = bag.a, b = bag.b; int64_t dx, dy, u, f; int da = R(a)->derece, db = R(b)->derece, m = da < db ? da : db; if ((R(a)->bayrak | R(b)->bayrak) & GIZLI) continue;
            Yer *pa = &AA(p, Yer, a), *pb = &AA(p, Yer, b);
            dx = pb->x - pa->x; dy = pb->y - pa->y; u = kok_al((uint64_t)(dx * dx + dy * dy)); if (u <= L) continue;
            f = (u - L) / (2 * m + 1); AA(hx, int32_t, a) += (int32_t)(f * dx / u * db / (da + db)); AA(hy, int32_t, a) += (int32_t)(f * dy / u * db / (da + db)); AA(hx, int32_t, b) -= (int32_t)(f * dx / u * da / (da + db)); AA(hy, int32_t, b) -= (int32_t)(f * dy / u * da / (da + db));
        }
        for (uint32_t i = 0; i < g; i++) { uint32_t si = AA(s, uint16_t, i), q = AA(gi, uint16_t, si); Yer *ps = &AA(p, Yer, si); AA(gx, int64_t, q) += ps->x; AA(gy, int64_t, q) += ps->y; AA(gn, uint32_t, q)++; }
        for (uint32_t i = 0; i < g; i++) { uint32_t k = AA(s, uint16_t, i), q = AA(gi, uint16_t, k); Yer *pk = &AA(p, Yer, k);
            int32_t hxk = AA(hx, int32_t, k) + (ex[pk->px].c - pk->x) / (pk->px < 21 ? 3 : 16);
            int32_t hyk = AA(hy, int32_t, k) + (ey[pk->py].c - pk->y) / (pk->py < 21 ? 3 : 16);
            if (AA(gn, uint32_t, q) > 2) { hxk += (int32_t)(AA(gx, int64_t, q) / (int64_t)AA(gn, uint32_t, q) - pk->x) / 14; hyk += (int32_t)(AA(gy, int64_t, q) / (int64_t)AA(gn, uint32_t, q) - pk->y) / 14; }
            pk->x += (int32_t)((int64_t)hxk * isi / 100); pk->y += (int32_t)((int64_t)hyk * isi / 100); sikistir(pk, ex, ey); }
    }
    alan_kapat(&hx); alan_kapat(&hy); alan_kapat(&gx); alan_kapat(&gy); alan_kapat(&gn); alan_kapat(&gi);
    for (uint32_t i = 0; i < g; i++) {                         /* keep scored axes exact unless labels collide */
        uint32_t k = AA(s, uint16_t, i); Yer *ps = &AA(p, Yer, k);
        if (ps->px < 21) ps->x = ex[ps->px].c;
        if (ps->py < 21) ps->y = ey[ps->py].c;
        sikistir(ps, ex, ey);
    }
    for (int t = 0, degisti = 1; t < 300 && degisti; t++) { degisti = 0; soldan(&s, g, &p); for (uint32_t i = 0; i < g; i++) {
        Yer *a = &AA(p, Yer, AA(s, uint16_t, i));
        for (uint32_t j = i + 1; j < g; j++) {   /* avoid overlapping labels */
            Yer *b = &AA(p, Yer, AA(s, uint16_t, j)); int32_t dx = b->x - a->x, dy = b->y - a->y, w = (a->gen + b->gen) / 2 - (dx < 0 ? -dx : dx), h = 38 * 16 - (dy < 0 ? -dy : dy);
            if (dx >= 200 * 16) break;
            if (w <= 0 || h <= 0) continue;
            degisti = 1;
            /* Split crowded labels at the same point into two rows. */
            if (t == 150 && ex[a->px].c == ex[b->px].c && ey[a->py].c == ey[b->py].c
                && a->py < 21 && b->py < 21) {
                a->y = i % 2 ? ey[a->py].b : ey[a->py].a; b->y = j % 2 ? ey[b->py].b : ey[b->py].a;
            } else if (h < w && (t % 4 || ey[a->py].a + ey[a->py].b != ey[b->py].a + ey[b->py].b)) {
                h = h / 4 + 1; if (dy < 0) h = -h; a->y -= h; b->y += h;
            } else { w = w / 4 + 1; if (dx < 0) w = -w; a->x -= w; b->x += w; }
            sikistir(a, ex, ey); sikistir(b, ex, ey);
        } } }
    for (uint32_t i = 0; i < g; i++) {
        uint32_t si = AA(s, uint16_t, i); Yer *ps = &AA(p, Yer, si);
        AA(*yx, int32_t, si) = (int32_t)((int64_t)ps->x * 2000 / en - 1000);
        AA(*yy, int32_t, si) = (int32_t)((int64_t)ps->y * 2000 / boy - 1000);
    }
    alan_kapat(&p); alan_kapat(&s);
}
/* Batch small records on a full rebuild for the RAM savings above. Reuse the idle search buffer. */
static unsigned dolu_dz;
static int dz_bosalt(void) { unsigned n=dolu_dz; dolu_dz=0; return !n || yaz_hepsi(yeni_fd,DZ_TAMPON,n); }
static int dz_yaz(const void *p,size_t n) {
    const unsigned char *q=p;
    while (n) {
        size_t b=PARCA-dolu_dz<n?PARCA-dolu_dz:n;
        memcpy(DZ_TAMPON+dolu_dz,q,b); dolu_dz+=b; q+=b; n-=b;
        if (dolu_dz==PARCA && !dz_bosalt()) return 0;
    }
    return 1;
}
/* The x anchor orders unscored notes. Pull linked notes together for TUR rounds. The original
 * board engine (DAR) builds the map from links alone and ignores word signatures. */
static int ozgun_harita(Alan *yx, Alan *yy) {
    size_t el = bag_boyu(); uint32_t g = 0;
    Alan bg, t, w, sr;
    if (nn > 1000 || simdi + toplam_bag * el + 32u * nn > HARITA_TEPE) return 0;
    alan_ac(&bg, el, toplam_bag);
    for (uint32_t i = 0; i < toplam_bag; i += bg.bp)
        if (!pread_hepsi(yeni_fd, bg.p[i / bg.bp], alan_sayfa(&bg, i / bg.bp), sizeof(Bas) + 2 * KOVA + (off_t)i * el)) dizin_hata();
    for (uint32_t i = 0; i < nn; i++) R(i)->derece = 0;
    for (uint32_t i = 0; i < toplam_bag; i++) {               /* count reciprocal links once */
        Bag b = alan_bag(&bg, i); uint32_t l = 0, r = toplam_bag;
        if ((R(b.a)->bayrak | R(b.b)->bayrak) & GIZLI) continue;
        if (b.a >= b.b) {
            int var = 0; Bag h = { b.b, b.a, 0, 0 };
            while (l < r && !var) { uint32_t m = l + (r - l) / 2; Bag o = alan_bag(&bg, m); int c = bag_sira(&h, &o); if (!c) var = 1; else if (c < 0) r = m; else l = m + 1; }
            if (var) continue;
        }
        R(b.a)->derece++; R(b.b)->derece++;
    }
    alan_ac(&t, 8, nn); alan_ac(&w, 2, nn); alan_ac(yx, 4, nn);
#define X(i) AA(*yx, int32_t, i)
    for (uint32_t i = 0; i < nn; i++) X(i) = (int32_t)(ozet(M(i)) >> 11) - (1 << 20);   /* initialize with path hash */
    for (int tur = 0; tur < TUR; tur++) {
        int64_t top = 0, enb = 1;
        alan_sifirla(&t); alan_sifirla(&w);
        for (uint32_t i = 0; i < toplam_bag; i++) {
            Bag b = alan_bag(&bg, i); if ((R(b.a)->bayrak | R(b.b)->bayrak) & GIZLI) continue;
            AA(t, int64_t, b.a) += X(b.b); AA(w, uint16_t, b.a)++; AA(t, int64_t, b.b) += X(b.a); AA(w, uint16_t, b.b)++;
        }
        for (uint32_t i = 0; i < nn; i++) {
            int64_t y = (int64_t)X(i) * 2, yw = 2;       /* retain half the current position to damp oscillations */
            if (AA(w, uint16_t, i)) { y += AA(t, int64_t, i) / (int64_t)AA(w, uint16_t, i); yw++; }
            AA(t, int64_t, i) = y / yw;
        }
        for (uint32_t i = 0; i < nn; i++) if (!(R(i)->bayrak & GIZLI)) top += AA(t, int64_t, i), g += !tur;
        for (uint32_t i = 0; i < nn; i++) { int64_t xi = AA(t, int64_t, i) - (g ? top / (int64_t)g : 0); if (R(i)->bayrak & GIZLI) xi = 0; X(i) = (int32_t)xi; int64_t m = xi < 0 ? -xi : xi; if (m > enb) enb = m; }
        for (uint32_t i = 0; i < nn; i++) X(i) = (int32_t)((int64_t)X(i) * (1 << 20) / enb);
    }
    alan_kapat(&t); alan_kapat(&w);
    /* orientation is arbitrary, keep the first note by path on the left */
    for (uint32_t i = 0; i < nn; i++) if (!(R(i)->bayrak & GIZLI)) { if (X(i) > 0) for (uint32_t j = 0; j < nn; j++) X(j) = -X(j); break; }
    alan_ac(&sr, 2, nn); g = 0;
    for (uint32_t i = 0; i < nn; i++) if (!(R(i)->bayrak & GIZLI)) {
        uint32_t j = g++;
        while (j && X(AA(sr, uint16_t, j - 1)) > X(i)) { AA(sr, uint16_t, j) = AA(sr, uint16_t, j - 1); j--; }
        AA(sr, uint16_t, j) = (uint16_t)i;
    }
    for (uint32_t i = 0; i < g; i++) X(AA(sr, uint16_t, i)) = (int32_t)(g > 1 ? i * 1000 / (g - 1) : 500);
    alan_kapat(&sr); alan_ac(yy, 4, nn);
    yerles(&bg, yx, yy);
    alan_kapat(&bg);
    return 1;
#undef X
}
static void konum_oku(int f,Bas b,int yerel) {
    temel_son=sizeof(Bas)+2*KOVA+(off_t)b.bag*(b.not_<=2048?sizeof(KisaBag):sizeof(Bag));
    dizi_ac(&konum,yerel?sizeof(Nokta):sizeof(XY),nn); konum.sinir=nn;
    if (!yerel) for (uint32_t i=0;i<nn;i++) AL(konum,XY,i).x=2000;
    for (uint32_t k=0;k<b.not_+EKLER;k++) {
        Damga t;
        if (!damga_oku(f,k,&t)) continue;
        uint32_t i=k;
        if (i>=nn || R(i)->yer!=t.yer)
            for (i=0;i<nn && R(i)->yer!=t.yer;i++) {}
        if (i==nn) continue;
        if (yerel) {
            P(i)->x=t.x; P(i)->y=t.y; R(i)->grup=k+1;
            R(i)->bayrak=t.bayrak;
        } else AL(konum,XY,i)=(XY){t.x,t.y};
    }
}
static void yerel_harita(int f,Bas b,uint32_t i,Damga *t) {
    konum_oku(f,b,1);
    Not n=*N(i); koy(i,n.x,n.y);
    /* Include incoming links. Unresolved names may match the new note. */
    for (uint32_t j=0;j<nn;j++) {
        if (j!=i && (!(R(j)->bayrak&AD_BAGI) || (R(j)->bayrak&GIZLI))) continue;
        nb=0; tek_not=*N(j); tek_no=j; not_isle(j,1); tek_no=UINT32_MAX;
        for (uint32_t k=0;k<nb;k++) {
            Bag e=bag_al(k);
            if (j!=i && e.b!=i) continue;
            uint32_t a=j==i?e.b:j;
            if (R(a)->grup && !((R(i)->bayrak|R(a)->bayrak)&GIZLI) &&
                (!R(a)->derece || guclu_mu(e.tur,R(a)->derece-1))) R(a)->derece=e.tur+1;
        }
    }
    uint16_t w=0;
    for (uint32_t j=0;j<nn;j++) if (R(j)->derece) cek(i,j,R(j)->derece-1,&w);
    if (w) { ortala(i,w,1); ayir(i,1); }
    t->x=P(i)->x; t->y=P(i)->y;
    for (uint32_t j=0;j<nn;j++) if (R(j)->derece) {
        int x=P(j)->x,y=P(j)->y;
        uint16_t a=0;
        cek(j,i,R(j)->derece-1,&a);
        koy(j,(8*x+P(j)->sx)/(8+a),(8*y+P(j)->sy)/(8+a));
        ayir(j,1);
        /* Keep scored axes fixed. */
        Not nj={.bayrak=R(j)->bayrak};
        if (puan_x(&nj)<=10) P(j)->x=x;
        if (puan_y(&nj)<=10) P(j)->y=y;
        Damga d; uint32_t k=R(j)->grup-1;
        if (!damga_oku(f,k,&d) || d.yer!=R(j)->yer) continue;
        d.x=P(j)->x; d.y=P(j)->y; d.crc=crc_ekle(~0u,&d,sizeof d-4);
        off_t o=damga_yeri(k);
        if (pwrite(f,&d,sizeof d,o)!=sizeof d) break;
    }
    dizi_kapat(&konum);
}
/* Advance the header position only after the hash and word counts are complete.
 * Rebuild interrupted counts in RAM on the next read. */
static uint32_t once_son, once_yer;
static int oneriliyor, taze_imza;
static uint32_t df_crc(void) {
    uint32_t c=~0u;
    for (uint32_t k=0;k<KOVA;k+=d_df.bp) {
        size_t n=KOVA-k<d_df.bp?KOVA-k:d_df.bp;
        c=crc_ekle(c,dizi_yer(&d_df,k),2*n);
    }
    return c;
}
static int df_yukle(int f,Bas *b) {
    for (uint32_t k=0;k<KOVA;k+=d_df.bp) {
        size_t n=KOVA-k<d_df.bp?KOVA-k:d_df.bp;
        if (!pread_hepsi(f,dizi_yer(&d_df,k),2*n,sizeof(Bas)+2*k)) return 0;
    }
    return b->df==df_crc();
}
static void kur(int,int);
static void guncelle(const char *ad) {
    int f=open(dizin_yol,O_RDWR|O_NOFOLLOW); Bas b;
    if (f<0) return;
    if (!bas_oku(f,&b) || b.guncel!=once_son) goto son;
    listele();
    dizi_ac(&d_df,2,KOVA); dizi_ac(&d_say,sizeof(Say),SAYAC);
    if (!df_yukle(f,&b)) goto son;
    if (once_yer) {
        dizi_buyut(&dN,nn+1);
        *R(nn)=(Sat){.yer=once_yer};
        kelime_topla=-1; incele(nn);
    }
    kelime_topla=1;
    for (uint32_t i=0;i<nn;i++) if (!strcmp(M(i),ad)) { incele(i); break; }
    kelime_topla=0;
    /* Write all counters from the first change through the last together. Each small write creates a JFFS2 record
     * whose location stays in RAM until block erasure. Hundreds of records per note used to exhaust RAM. */
    uint32_t alt=KOVA,ust=0;
    for (uint32_t k=0;k<KOVA;) {
        uint16_t eski[128];
        uint32_t n=KOVA-k<128?KOVA-k:128;
        if (n>d_df.bp-k%d_df.bp) n=d_df.bp-k%d_df.bp;
        if (!pread_hepsi(f,eski,2*n,sizeof(Bas)+2*k)) goto son;
        uint16_t *yeni=dizi_yer(&d_df,k);
        for (uint32_t j=0;j<n;j++) if (eski[j]!=yeni[j]) { if (alt==KOVA) alt=k+j; ust=k+j+1; }
        k+=n;
        if (alt<KOVA && (k==KOVA || !(k%d_df.bp))) {
            if (pwrite(f,dizi_yer(&d_df,alt),2*(ust-alt),sizeof(Bas)+2*alt)!=(ssize_t)(2*(ust-alt))) goto son;
            alt=KOVA;
        }
    }
    b.df=df_crc();
    dizi_kapat(&d_df); dizi_kapat(&d_say);
    kur(0,0);
    b.guncel=son_konum(); b.gbag=toplam_bag;
    b.toplam=gor; b.metin=bayt; b.parca=np;
    b.crc=crc_ekle(~0u,&b,sizeof b-4);
    if (pwrite(f,&b,sizeof b,0)==sizeof b) { close(f); return; }
son:
    dizi_kapat(&d_df); dizi_kapat(&d_say); close(f);
}
static void ek_yaz(const char *ad) {
    int f=open(dizin_yol,O_RDWR|O_NOFOLLOW); Bas b;
    if (!bas_oku(f,&b)) { if (f>=0) close(f); return; }
    temel_son=sizeof(Bas)+2*KOVA+(off_t)b.bag*(b.not_<=2048?sizeof(KisaBag):sizeof(Bag));
    listele();
    uint32_t i=0;
    while (i<nn && strcmp(M(i),ad)) i++;
    if (i==nn) { close(f); return; }
    Damga t={.yer=R(i)->yer};
    dizi_hazirla(&dB,bag_boyu()); dB.sinir=nn; bag_topla=1;
    Not n=incele(i);
    bag_topla=0;
    t.parca=n.parca; t.bayrak=n.bayrak|(nb?AD_BAGI:0);
    R(i)->grup=0;
    yerel_harita(f,b,i,&t);
    dizi_kapat(&dB);
    dizi_ac(&d_df,2,KOVA); dizi_ac(&d_say,sizeof(Say),SAYAC);
    for (uint32_t k=0;k<KOVA;k+=d_df.bp) {
        size_t u=KOVA-k<d_df.bp?KOVA-k:d_df.bp;
        if (!pread_hepsi(f,dizi_yer(&d_df,k),u*2,sizeof(Bas)+2*k)) goto bitir;
    }
    imza_cikar(i,nn,&t.s);
    t.crc=crc_ekle(~0u,&t,sizeof t-4);
    struct stat st;
    if (fstat(f,&st) || st.st_size<damga_yeri(b.not_)) goto bitir;
    uint32_t ek=(st.st_size-damga_yeri(b.not_))/sizeof t;
    if (ek>EKLER) goto bitir;
    /* Reuse the slot for this path. Record addresses remain valid until compaction. */
    uint32_t hedef=b.not_+ek;
    for (uint32_t k=0;k<hedef;k++) {
        Damga once;
        if (!damga_oku(f,k,&once)) continue;
        char y[YOL]; sat_oku(once.yer,y,NULL);
        if (!strcmp(y,ad)) { hedef=k; break; }
    }
    if (hedef==b.not_+EKLER) {
        /* The log follows the body on disk. Advance the header boundary without moving
         * 64 records. Interruption invalidates the CRC and leaves the pack intact. */
        if (b.not_>65535-EKLER || (b.not_<=2048 && b.not_+EKLER>2048)) goto bitir;
        b.not_+=EKLER;
        b.crc=crc_ekle(~0u,&b,sizeof b-4);
        if (pwrite(f,&b,sizeof b,0)!=sizeof b) goto bitir;
    }
    if (pwrite(f,&t,sizeof t,damga_yeri(hedef))!=sizeof t)
        fprintf(stderr,"hafiza: skipped index append\n");
bitir:
    close(f); dizi_kapat(&d_df); dizi_kapat(&d_say);
}
static void kur(int tam,int grafik) {
    Bas bas={0};
    gor=bayt=toplam_bag=np=nb=0;
    if (!tam && pfd>=0) {
        dizin_fd=open(dizin_yol,O_RDONLY|O_NOFOLLOW);
        if (dizin_fd>=0 && oku_hepsi(dizin_fd,&bas,sizeof bas) &&
            !memcmp(bas.sihir,"BEL16B5",8) && bas.not_<=65535 &&
            bas.crc==crc_ekle(~0u,&bas,sizeof bas-4)) {
            eski_n=bas.not_;
            temel_son=sizeof(Bas)+2*KOVA+(off_t)bas.bag*(bas.not_<=2048?sizeof(KisaBag):sizeof(Bag));
            if (!grafik && bas.guncel==son_konum()) {
                gor=bas.toplam; bayt=bas.metin; np=bas.parca; toplam_bag=bas.gbag; return;
            }
        }
    }
    int yeniden=0;
    if (oneriliyor && (!temel_son || bas.son!=son_konum())) {
        taze_imza=1;
        dizi_ac(&d_df,2,KOVA); dizi_ac(&d_say,sizeof(Say),SAYAC);
        yeniden=!temel_son || bas.guncel!=son_konum() || !df_yukle(dizin_fd,&bas);
    }
    if (!tam && !grafik) esle();
    dizi_hazirla(&dB,bag_boyu());
    if (!grafik) dB.sinir=nn;
    if (tam) {
        dizi_ac(&gruplar,4,nn); gruplar.sinir=nn;
        dizi_ac(&d_df,2,KOVA);
        dizi_ac(&d_say,sizeof(Say),SAYAC);
    }
    int yogun=grafik && eski_n==nn && bas.son==son_konum() && bas.bag>dB.bp;
    int parca_bag=0;
tekrar:
    if (yeniden) { dizi_sifirla(&d_df); memset(df_son,0,sizeof df_son); }
    kelime_topla=tam||yeniden; bag_topla=!yogun;
    for (uint32_t i=0;i<nn;i++) {
        Damga d;
        if (!tam && !grafik && R(i)->derece && damga_oku(dizin_fd,R(i)->derece-1,&d)
            && !(d.bayrak&AD_BAGI)) {
            if (!(d.bayrak&GIZLI)) { gor++; bayt+=N(i)->boy; }
            np+=d.parca; continue;
        }
        Not t=incele(i);
        if (grafik && !parca_bag && nb>dB.bp) {
            dizi_kapat(&dB); dizi_hazirla(&dB,bag_boyu());
            dizi_ac(&kaynaklar,sizeof(BagOzet),nn); kaynaklar.sinir=nn;
            for (uint32_t j=0;j<nn;j++) BOZ(j)->hash=R(j)->hash;
            parca_bag=1; gor=bayt=toplam_bag=np=nb=0;
            goto tekrar;
        }
        if (parca_bag) { BOZ(i)->adet=nb; toplam_bag+=nb; nb=0; }
        if (tam) { GR(i)=projesiz?klasor_grubu(M(i)):t.grup; R(i)->grup=t.parca; R(i)->derece=nb; }
        if (!(t.bayrak&GIZLI)) { gor++; bayt+=t.boy; }
        if (!grafik) { toplam_bag+=nb; nb=0; }
    }
    kelime_topla=bag_topla=0;
    if (grafik) {
        if (parca_bag) { bag_adres=-1; nb=toplam_bag; }
        if (yogun) {
            bag_adres=sizeof(Bas)+2*KOVA;
            nb=bas.bag; dizi_buyut(&dB,dB.bp);
        }
        for (uint32_t i=0;i<nb;i++) {
            Bag b=bag_al(i);
            if (!((R(b.a)->bayrak|R(b.b)->bayrak)&GIZLI) && (b.a<b.b || ters(i)==UINT32_MAX)) {
                R(b.a)->derece++; R(b.b)->derece++;
            }
        }
        return;
    }
    dizi_kapat(&dB);
    if (!tam) return;
    snprintf(yolb,sizeof yolb,"%s.yeni",dizin_yol);
    unlink(yolb);
    yeni_fd=open(yolb,O_RDWR|O_CREAT|O_EXCL,0600);
    if (yeni_fd<0) dizin_hata();
    bas=(Bas){"BEL16B5",nn,np,toplam_bag,bayt,gor,son_konum(),son_konum(),toplam_bag,df_crc(),0};
    bas.crc=crc_ekle(~0u,&bas,sizeof bas-4);
    if (!yaz_hepsi(yeni_fd,&bas,sizeof bas)) dizin_hata();
    for (uint32_t k=0;k<KOVA;k+=d_df.bp) {
        size_t u=KOVA-k<d_df.bp?KOVA-k:d_df.bp;
        if (!yaz_hepsi(yeni_fd,dizi_yer(&d_df,k),u*2)) dizin_hata();
    }
    /* Write only to the final index file. Batch all links from a note. */
    dizi_hazirla(&dB,bag_boyu()); dB.sinir=nn;
    for (uint32_t i=0;i<nn;i++) {
        if (!R(i)->derece) continue;
        tek_not=*N(i); tek_no=i; nb=0;
        not_isle(i,1); tek_no=UINT32_MAX;
        if (nb!=R(i)->derece) son("link count changed");
        for (uint32_t k=0;k<nb;k+=dB.bp) {
            uint32_t u=nb-k<dB.bp?nb-k:dB.bp;
            if (!dz_yaz(dizi_yer(&dB,k),u*dB.el)) dizin_hata();
        }
    }
    dizi_kapat(&dB); nb=0;
    if (!dz_bosalt()) dizin_hata();
    /* Write signatures to the index and release word tables before building the map. */
    off_t yer=sizeof(Bas)+2*KOVA+(off_t)toplam_bag*bag_boyu();
    for (uint32_t i=0;i<nn;i++) {
        Damga t={.yer=R(i)->yer,.bayrak=R(i)->bayrak|(R(i)->derece?AD_BAGI:0),.parca=R(i)->grup};
        imza_cikar(i,gor,&t.s);
        if (!dz_yaz(&t,sizeof t)) dizin_hata();
    }
    if (!dz_bosalt()) dizin_hata();
    dizi_kapat(&d_say); dizi_kapat(&d_df);
    Alan yx={0},yy={0};
    int ozgun=ozgun_harita(&yx,&yy);
    if (!ozgun) {
        /* Keep single-member stem groups from outweighing links in streaming mode. */
        for (uint32_t i=0;i<nn;i++) { const char *y=M(i); if (!strchr(y,'/') && GR(i)==klasor_grubu(y)) GR(i)=0; }
        harita();
        puts("map: used streaming due to note count");
    }
    dizi_kapat(&gruplar);
    for (uint32_t i=0;i<nn;) {                    /* batch positions */
        uint32_t u=sizeof ak/sizeof(Damga); if (u>nn-i) u=nn-i;
        if (!pread_hepsi(yeni_fd,ak,u*sizeof(Damga),yer+(off_t)i*sizeof(Damga))) dizin_hata();
        for (uint32_t j=0;j<u;j++) {
            Damga t; memcpy(&t,ak+j*sizeof t,sizeof t);
            t.x=ozgun?AA(yx,int32_t,i+j):P(i+j)->x; t.y=ozgun?AA(yy,int32_t,i+j):P(i+j)->y;
            t.crc=crc_ekle(~0u,&t,sizeof t-4); memcpy(ak+j*sizeof t,&t,sizeof t);
        }
        if (pwrite(yeni_fd,ak,u*sizeof(Damga),yer+(off_t)i*sizeof(Damga))!=(ssize_t)(u*sizeof(Damga))) dizin_hata();
        i+=u;
    }
    alan_kapat(&yx); alan_kapat(&yy);
    esitle(yeni_fd); if (close(yeni_fd)) dizin_hata(); yeni_fd=-1;
    snprintf(yolb,sizeof yolb,"%s.yeni",dizin_yol);
    if (rename(yolb,dizin_yol)) dizin_hata();
    ust_esitle(dizin_yol);
}
static void puan_yaz(int v) { if (v == PUAN_BOS) fputs("empty", stdout); else printf("%d", v); }
static void kunye(const Not *n) {
    int px = puan_x(n), py = puan_y(n);
    printf("%s  (x %d%s, y %d%s", M(n->ad), n->x, px > 10 ? "?" : "", n->y, py > 10 ? "?" : "");
    fputs(", success ", stdout); puan_yaz(px);
    fputs(", " Y_AD " ", stdout); puan_yaz(py);
    putchar(')');
    if (n->tarih[0]) printf("  %.10s", (const char *)n->tarih);
    printf("  %s%s", n->bayrak & DOGRU ? "verified" : "unverified", n->bayrak & ESKI ? ", OUTDATED" : "");
}
static void satir_yaz(const char *s, int n) {                 /* one line of up to n bytes ending at a character boundary */
    int i = 0; while (s[i] && s[i] != '\n' && i < n) i++;
    if (i == n) while (i && ((unsigned char)s[i] & 0xC0) == 0x80) i--;
    printf("%.*s%s\n", i, s, s[i] && s[i] != '\n' ? "…" : "");
}
static void baslik_yaz(int f, const Parca *p) {
    Parca b = { p->baslik, 0, 160, 0 }; char *s = (char *)satir; parca_oku(f, &b); s += strspn(s, "# \n"); satir_yaz(s, 90);
}
/* Identify chunks by heading or first line in the list. */
static void parca_tanit(int f, const Parca *p) {
    Parca b = { p->yer, 0, p->boy < 200 ? p->boy : 200, 0 }; char *s = (char *)satir;
    if (p->baslik >= p->yer) { baslik_yaz(f, p); return; }
    parca_oku(f, &b); s += strspn(s, " \t\r\n-*"); printf("… "); satir_yaz(s, 90);
}
/* 4 for an exact word, 2 for a prefix (rule/rules), 0 otherwise */
static int uyum(const char *t, int tb, const char *k, int kb) { int m = tb < kb ? tb : kb; if (strncmp(t, k, (size_t)m)) return 0; return tb == kb ? 4 : m >= 4 ? 2 : 0; }

#include "bul.c"
/* One chunk buffer. Leave the parser's line intact. */
typedef struct { uint32_t i,j,puan; Parca p; Not t; } Isabet;
#ifndef KART
static Isabet sec[6], aday[6];
#endif
_Static_assert(6 * sizeof(Isabet) <= 408, "RTC sec/aday");
static int aday_n;
#ifndef KART
static char ter[TERIM][32];
#endif
static int nt,asama,adet,liste;
static long istenen;
static uint32_t gecis[TERIM],parcalar;
static int govde_fd;
#ifndef KART
static unsigned char met[PARCA+1];
#endif
/* Isolate the 1.2 KB fallback so only chunk listing needs the extra stack. */
static void __attribute__((noinline)) parca_listele(const Parca *p) {
    unsigned char yedek[PARCA+1]; memcpy(yedek,satir,PARCA+1);
    off_t pos=lseek(govde_fd,0,SEEK_CUR); parca_tanit(govde_fd,p);
    if (lseek(govde_fd,pos,SEEK_SET)<0) son("cannot read chunk"); memcpy(satir,yedek,PARCA+1);
}
static void parca_isle(uint32_t i,const Parca *p) {
    uint32_t j=tek_not.parca;
    if (asama==0 && istenen && istenen!=j+1) return;
    uint32_t boy=p->boy;
    if (!pread_hepsi(govde_fd,met,boy,ofset+p->yer)) son("cannot read chunk");
    met[boy]=0;
    if (!asama) {
        if (liste) {
            printf("%u  %u bytes  ",j+1,boy);
            parca_listele(p);
        } else fwrite(met,1,boy,stdout);
        return;
    }
    if (tek_not.bayrak&GIZLI) return;
    uint8_t r[TERIM]={0};
    for (int ad=0;ad<2;ad++) {
        const unsigned char *q=ad?(unsigned char*)M(i|AD):met,*e=q+(ad?strlen((char*)q):boy);
        char k[32]; int b;
        while ((b=kelime(&q,e,k))) for (int a=0;a<nt;a++) {
            int u=esles(ter[a],strlen(ter[a]),k,b);
            if (u==1 && r[a]) continue; /* repeated aliases cannot outrank a literal hit */
            if (ad) u*=2;
            r[a]=r[a]+u>16?16:r[a]+u;
            if (nt==1 && (r[a]==16 || (asama==1 && r[a]))) goto eslesti;
        }
    }
eslesti: ;
    uint32_t v=0,g=0;
    for (int a=0;a<nt;a++) if (r[a]) {
        if (asama==1) gecis[a]++;
        else { g++; v+=(16+log16(r[a]))*(8+log16(parcalar*16/gecis[a])); }
    }
    v=v*g/nt/16;
    if (tek_not.bayrak&ESKI) v/=2;
    if (!v) return;
    int h=0;
    while (h<aday_n && aday[h].puan>=v) h++;
    if (h==6) return;
    if (aday_n<6) aday_n++;
    for (int a=aday_n-1;a>h;a--) aday[a]=aday[a-1];
    aday[h]=(Isabet){i,j,v,*p,tek_not};
}
static Not gez(uint32_t i) {
    islem=parca_isle; Not t=incele(i); islem=NULL; return t;
}
/* Match by record address even if sequence numbers change. */
static void koordinat_oku(int f,uint32_t sayi,uint32_t i,Not *t) {
    Damga d;
    if (damga_oku(f,i,&d) && d.yer==R(i)->yer) { t->x=d.x; t->y=d.y; }
    else if (sizeof ak>=sizeof d) {
        for (uint32_t k=0;k<sayi+EKLER;) {
            ssize_t u=pread(f,ak,sizeof ak,damga_yeri(k));
            if (u<(ssize_t)sizeof d) break;
            int bul=0;
            for (size_t j=0;j+sizeof d<=(size_t)u;j+=sizeof d) {
                memcpy(&d,ak+j,sizeof d); k++;
                if (d.yer==R(i)->yer && d.crc==crc_ekle(~0u,&d,sizeof d-4)) {
                    t->x=d.x; t->y=d.y; bul=1; break;
                }
            }
            if (bul) break;
        }
    } else {
        for (uint32_t k=0;k<sayi+EKLER;k++) if (damga_oku(f,k,&d) && d.yer==R(i)->yer) {
            t->x=d.x; t->y=d.y; break;
        }
    }
}
static void oku(const char *ad,const char *no) {
    uint32_t i=not_bul(ad); Not t=incele(i);
    int f=open(dizin_yol,O_RDONLY|O_NOFOLLOW); Bas b;
    if (bas_oku(f,&b)) {
        temel_son=sizeof(Bas)+2*KOVA+(off_t)b.bag*(b.not_<=2048?sizeof(KisaBag):sizeof(Bag));
        koordinat_oku(f,b.not_,i,&t);
    }
    if (f>=0) close(f);
    if (t.bayrak&GIZLI) son("no note named '%s'",ad);
    int hepsi=no&&!strcmp(no,"hepsi");
    if (no && !hepsi) {
        char *e; istenen=strtol(no,&e,10);
        if (*e || istenen<1 || istenen>t.parca) son("chunk must be between 1 and %u, or 'hepsi'",t.parca);
    }
    kunye(&t); putchar('\n'); liste=!no && t.parca>2;
    if (liste) printf("%u chunks. Use oku %s NUMBER or oku with hepsi for all chunks.\n",t.parca,M(t.ad));
    gez(i); putchar('\n');
}
static void ara(int c,char **v) {
    for (int i=0;i<c;i++) {
        const unsigned char *p=(unsigned char*)v[i],*e=p+strlen(v[i]); int b;
        while (nt<TERIM && (b=kelime(&p,e,ter[nt]))) if (b>1) nt++;
    }
    if (!nt) son("nothing to search for");
    sozluk();
    for (asama=1;asama<=2;asama++) {
        ikinci=asama==2; np=0;
        for (uint32_t i=0;i<nn;i++) {
            aday_n=0;
            Not t=gez(i);
            /* A note's next best chunk enters after the earlier selections.
             * Chunks beyond the sixth cannot make the top six. */
            for (int a=0;a<aday_n;a++) {
                aday[a].puan>>=a;
                if (!aday[a].puan) break;
                int h=0;
                while (h<adet && sec[h].puan>=aday[a].puan) h++;
                if (h==6) break;
                if (adet<6) adet++;
                for (int j=adet-1;j>h;j--) sec[j]=sec[j-1];
                sec[h]=aday[a]; sec[h].t=t;
            }
        }
        parcalar=np;
    }
    int f=open(dizin_yol,O_RDONLY|O_NOFOLLOW); Bas bas;
    if (bas_oku(f,&bas)) {
        temel_son=sizeof(Bas)+2*KOVA+(off_t)bas.bag*(bas.not_<=2048?sizeof(KisaBag):sizeof(Bag));
        for (int j=0;j<adet;j++) {
            koordinat_oku(f,bas.not_,sec[j].i,&sec[j].t);
        }
    }
    if (f>=0) close(f);
    for (int a=0;a<adet;a++) {
        Isabet h=sec[a]; Kart kart; int once=0;
        for (int j=0;j<a;j++) if (sec[j].i==h.i) once=1;
        if (once) continue;
        int var=kart_oku(h.i,&kart);
        Oku o; oku_ac(&o,&h.t);
        kunye(&h.t); printf("\n  chunk %u/%u, score %u: ",h.j+1,h.t.parca,h.puan);
        if (!var) baslik_yaz(o.f,&h.p);
        parca_oku(o.f,&h.p); if (o.f!=yol_fd) close(o.f);
        char *iyi=NULL; int en=0;
        for (char *l=(char*)satir;*l;l+=strcspn(l,"\n"),l+=*l=='\n') {
            const unsigned char *p=(unsigned char*)l,*e=p+strcspn(l,"\n"); char k[32]; int b,u=0;
            while ((b=kelime(&p,e,k))) for (int q=0;q<nt;q++) u+=esles(ter[q],strlen(ter[q]),k,b);
            if (u>en) { en=u; iyi=l; }
        }
        if (var) kart_yaz(&kart,iyi);
        else if (iyi) { printf("  "); satir_yaz(iyi,300); }
        for (int j=a+1;j<adet;j++) if (sec[j].i==h.i) printf("  chunk %u\n",sec[j].j+1);
    }
    soz_birak();
    if (!adet) puts("no results");
}
static void imza_al(uint32_t i,Imza *im) {
    Damga t;
    memset(im,0,sizeof *im);
    if (taze_imza) { imza_cikar(i,gor,im); return; }
    if (R(i)->hash && damga_oku(dizin_fd,R(i)->hash-1,&t) && t.yer==R(i)->yer) *im=t.s;
}
static void komsu_satir(uint32_t i,uint8_t *v) {
    memset(v,0,nn);
    for (uint32_t j=0;j<nb;j++) {
        Bag b=bag_al(j);
        if (b.a==i) v[b.b]=1;
        if (b.b==i) v[b.a]=1;
    }
}
static void komsu_kunye(uint32_t i) { Not t=incele(i); kunye(&t); }
static void komsular(const char *ad) {
    uint32_t i = (uint32_t)not_bul(ad); Dizi yon, t;
    dizi_ac(&yon, 1, nn); dizi_ac(&t, 1, nn); yon.sinir = t.sinir = nn;   /* one byte per note, avoid requesting a full page */
    for (uint32_t q = 0; q < nb; q++) {
        uint32_t j; Bag bag = bag_al(q);
        if (bag.a == i) { j = bag.b; AL(yon, uint8_t, j) |= 1; }
        else if (bag.b == i) { j = bag.a; AL(yon, uint8_t, j) |= 2; }
        else continue;
        if (bag.tur > AL(t, uint8_t, j)) AL(t, uint8_t, j) = (uint8_t)bag.tur;
    }
    komsu_kunye(i); puts("\nlinked notes:");
    for (uint32_t j = 0; j < nn; j++) if (AL(yon, uint8_t, j) && !(N(j)->bayrak & GIZLI)) {
        uint8_t y = AL(yon, uint8_t, j);
        printf("  %s %s ", y == 1 ? "->" : y == 2 ? "<-" : "<>", ISARET[AL(t, uint8_t, j)]); komsu_kunye(j); putchar('\n');
    }
    puts("close on the map but not linked:");
    for (int s = 0; s < 3; s++) {
        int64_t en = INT64_MAX; uint32_t e = 0;
        for (uint32_t j = 0; j < nn; j++) if (j != i && !AL(yon, uint8_t, j) && !(N(j)->bayrak & GIZLI)) { int64_t a = N(j)->x - N(i)->x, b = N(j)->y - N(i)->y; a = a * a + b * b; if (a < en) { en = a; e = j; } }
        if (en == INT64_MAX) break;
        AL(yon, uint8_t, e) = 1; printf("  "); komsu_kunye(e); putchar('\n');
    }
    dizi_kapat(&yon); dizi_kapat(&t);
}
/* Suggest links based on common neighbors and shared distinctive words. */
static void oner(const char *ad) {
    enum { IMZA_TAMP = 720 / sizeof(Imza) };
    struct { uint32_t p, a, b, ok, kel; } e[6]; int ne = 0; uint32_t tek = ad ? (uint32_t)not_bul(ad) : 0;

    for (uint32_t i=0;i<nn;i++) R(i)->hash=R(i)->derece;
    esle();
    for (uint32_t i=0;i<nn;i++) { uint16_t d=R(i)->hash; R(i)->hash=R(i)->derece; R(i)->derece=d; }
    Imza ia_buf,ib_buf; uint8_t *ka=ac(nn?2*nn:1),*kb=ka+nn;
    /* Keep one slice of signatures at a time. Break ties lexically
       so slice size cannot affect ranking. */
    uint32_t dilim=taze_imza && !ad ? (nn<=62?20:SAYFA/sizeof(Imza)) : nn;
    Imza *ara_imza=taze_imza && !ad && nn?ac(dilim*sizeof(Imza)):NULL;
    for (uint32_t ilk=0;ilk<nn;ilk+=dilim) {
      uint32_t son_=ilk+dilim<nn?ilk+dilim:nn;
      if (ara_imza) for (uint32_t j=ilk;j<son_;j++) imza_al(j,&ara_imza[j-ilk]);
      for (uint32_t a = ad ? tek : 0; a < (ad ? tek + 1 : son_); a++) {
        if (OZ(a)->bayrak & (GIZLI | ESKI)) continue;
        const Imza *ia; uint32_t ta = 1;
        imza_al(a,&ia_buf); ia=&ia_buf;
        komsu_satir(a,ka);
        for (int q = 0; q < IMZA; q++) ta += ia->w[q];
        for (uint32_t b = ad ? 0 : (a+1>ilk?a+1:ilk); b < son_; b++) {
            uint32_t w = 0, tb_ = 1, ok = 0, kp = 0, kel = 0, p; int i = 0, j = 0, s;
            if (a == b || ka[b] || (OZ(b)->bayrak & (GIZLI | ESKI))) continue;
            const Imza *ib;
            if (ara_imza) ib=&ara_imza[b-ilk]; else { imza_al(b,&ib_buf); ib=&ib_buf; }
            for (int q = 0; q < IMZA; q++) tb_ += ib->w[q];
            while (i < IMZA && j < IMZA && ia->w[i] && ib->w[j]) if (ia->k[i] < ib->k[j]) i++; else if (ia->k[i] > ib->k[j]) j++; else { w += ia->w[i] < ib->w[j] ? ia->w[i] : ib->w[j]; kel++; i++; j++; }
            if (OZ(a)->derece && OZ(b)->derece) {
                komsu_satir(b,kb);
                for (uint32_t c=0;c<nn;c++) if (ka[c] && kb[c] && !(OZ(c)->bayrak&GIZLI)) {
                    ok++; kp+=160/(16+log16(OZ(c)->derece+1));
                }
            }
            if (!kel && !ok) continue;
            p = w * 200 / (ta + tb_) + kp * 2 + (OZ(a)->grup == OZ(b)->grup && OZ(a)->grup ? 25 : 0);
            if (!kel) p /= 2;
            if (!p) continue;
            for (s = ne < 6 ? ne++ : 6; s > 0 && (e[s-1].p<p || (e[s-1].p==p && (e[s-1].a>a || (e[s-1].a==a && e[s-1].b>b)))); s--) if (s < 6) e[s] = e[s - 1];
            if (s < 6) { e[s].p = p; e[s].a = a; e[s].b = b; e[s].ok = ok; e[s].kel = kel; }
        }
    }

    }
    kapat(ara_imza,dilim*sizeof(Imza));
    dizi_kapat(&d_df); dizi_kapat(&d_say);
    puts("unlinked notes that may belong together (a suggestion, not evidence):");
    for (int s = 0; s < ne; s++) {
        printf("  %s ? %s  score %u: %u shared words, %u shared neighbors", M(AD|(e[s].a)), M(AD|(e[s].b)), (unsigned)e[s].p, (unsigned)e[s].kel, (unsigned)e[s].ok);
        komsu_satir(e[s].a,ka); komsu_satir(e[s].b,kb);
        int y = 0; for (uint32_t c = 0; c < nn && y < 3; c++) if (ka[c] && kb[c] && !(OZ(c)->bayrak & GIZLI)) printf("%s%s", y++ ? ", " : " (", M(AD|(c)));
        puts(y ? ")" : "");
    }
    if (!ne) puts("  no suggestions");
    kapat(ka,2*nn);
}
static void noktalar(void) {
    puts("x\ty\tscore\tchunks\tnote");
    for (uint32_t i = 0; i < nn; i++) if (!(N(i)->bayrak & GIZLI)) {
        Not v=incele(i); const Not *n=&v; int px = puan_x(n), py = puan_y(n);
        printf("%d%s\t%d%s\t", n->x, px > 10 ? "?" : "", n->y, py > 10 ? "?" : "");
        if (px == PUAN_BOS) putchar('-'); else printf("%d", px);     /* a lone '-' means no score */
        putchar('/');
        if (py == PUAN_BOS) putchar('-'); else printf("%d", py);
        printf("\t%u\t%s\n", n->parca, M(n->ad));
    }
}
/* Discovery uses class data and single-source shortest paths. */
enum { CELISKI, SONUC, SORU };
enum { YAKIN = 1 << KISMI, KARSIT = 1 << ZIT, IKISI = YAKIN | KARSIT };
typedef struct {
    uint16_t kok, once, kuyruk, uc, en_kucuk, uzaklik;
    uint16_t bozuk:1, iliski:4, komsu:4, zit:1, dogrudan:4;
} Kesif;
static Dizi d_kesif;
#define K(i) YER(d_kesif, Kesif, i)

static uint16_t sinif(uint16_t a) {
    while (K(a)->kok != a) {
        K(a)->kok = K(K(a)->kok)->kok;
        a = K(a)->kok;
    }
    return a;
}
static int gorunen_bag(const Bag *b) {
    return b->tur != BAG && !((OZ(b->a)->bayrak | OZ(b->b)->bayrak) & GIZLI);
}
static void siniflari_kur(void) {
    for (uint32_t i = 0; i < nn; i++) K(i)->kok = (uint16_t)i;
    for (uint32_t i = 0; i < nb; i++) {
        Bag bag = bag_al(i); const Bag *b = &bag;
        if (b->tur != ES || !gorunen_bag(b)) continue;
        uint16_t x = sinif(b->a), y = sinif(b->b);
        if (x < y) K(y)->kok = x;
        else K(x)->kok = y;
    }
    for (uint32_t i = 0; i < nn; i++) { uint16_t u=sinif((uint16_t)i); K(i)->kok=u; }
    for (uint32_t i = 0; i < nb; i++) {
        Bag bag = bag_al(i); const Bag *b = &bag;
        if (!gorunen_bag(b)) continue;
        K(b->a)->dogrudan |= 1 << b->tur;
        K(b->b)->dogrudan |= 1 << b->tur;
        if (b->tur == ZIT && K(b->a)->kok == K(b->b)->kok) K(K(b->a)->kok)->bozuk = 1;
    }
}
/* Relations to other classes. Questions also require ≠ links from the middle class. */
static void iliskiler(uint16_t x, int orta) {
    for (uint32_t i = 0; i < nn; i++) {
        if (orta) K(i)->zit = 0;
        else K(i)->iliski = 0;
    }
    for (uint32_t i = 0; i < nb; i++) {
        Bag bag = bag_al(i); const Bag *b = &bag;
        if (b->tur < KISMI || !gorunen_bag(b)) continue;
        uint16_t u = K(b->a)->kok, v = K(b->b)->kok;
        if (u != x && v != x) continue;
        Kesif *hedef = K(u == x ? v : u);
        if (orta) hedef->zit |= b->tur == ZIT;
        else hedef->iliski |= 1 << b->tur;
    }
}
/* Enqueue in note order. Leave the class via a single link. */
static void kanit_ara(uint16_t a, int kip) {
    uint16_t x = K(a)->kok, orta = UINT16_MAX;
    uint32_t sonu = 0;
    iliskiler(x, 0);
    for (uint32_t i = 0; i < nn; i++) {
        Kesif *p = K(i);
        p->once = p->uc = UINT16_MAX;
        if (kip == SORU ? p->kok == x : i == a) {
            K(sonu++)->kuyruk = p->once = (uint16_t)i;
            p->uzaklik = 0;
        }
    }
    for (uint32_t bas = 0; bas < sonu; bas++) {
        uint16_t u = K(bas)->kuyruk, y = K(u)->kok;
        if (kip == SORU && y != x && y != orta) {
            orta = y;
            iliskiler(y, 1);
        }
        for (uint32_t i = 0; i < nb; i++) {
            Bag bag = bag_al(i); const Bag *b = &bag;
            if ((b->a == u || b->b == u) && gorunen_bag(b))
                K(b->a == u ? b->b : b->a)->komsu |= 1 << b->tur;
        }
        for (uint32_t v = 0; v < nn; v++) {
            Kesif *p = K(v), *z = K(p->kok);
            int bag = p->komsu;
            p->komsu = 0;
            if (!bag || p->once != UINT16_MAX) continue;
            if (kip != CELISKI && z->bozuk) continue;
            if (p->kok == y) {
                if (!(bag & (1 << ES))) continue;
            } else if (y == x) {
                if (kip == CELISKI && (!(bag & YAKIN) || z->iliski != IKISI)) continue;
                if (kip == SONUC && (z->iliski == IKISI || !(bag & z->iliski))) continue;
                if (kip == SORU && z->iliski != YAKIN) continue;
            } else {
                if (kip != SORU || !(bag & YAKIN) || z->iliski || z->zit) continue;
                /* Choose the proof starting at the smaller endpoint across both directions. */
                if (z->uc == UINT16_MAX) z->uc = z->en_kucuk = (uint16_t)v;
                else if (K(z->uc)->uzaklik == K(u)->uzaklik + 1 && v < z->en_kucuk)
                    z->en_kucuk = (uint16_t)v;
                p->once = u;
                p->uzaklik = K(u)->uzaklik + 1;
                continue;
            }
            p->once = u;
            p->uzaklik = K(u)->uzaklik + 1;
            K(sonu++)->kuyruk = (uint16_t)v;
        }
    }
}
static int yazili_zit(uint16_t a, uint16_t c) {
    Bag b = { a, c, 0, 0 };
    for (int i = 0; i < 2; i++) {
        uint32_t j = bag_ara(b);
        if (j != UINT32_MAX && bag_al(j).tur == ZIT) return 1;
        b.a = c; b.b = a;
    }
    return 0;
}
static void kesfet(const char *ad) {
    static const char *const baslik[] = { "contradiction", "conclusion", "question" };
    uint32_t tek = ad ? (uint32_t)not_bul(ad) : nn, say = 0;

    dizi_ac(&d_kesif, sizeof(Kesif), nn);
    siniflari_kur();
    for (int kip = CELISKI; kip <= SORU; kip++) for (uint32_t a = 0; a < nn; a++) {
        uint16_t x = K(a)->kok;
        if (!K(a)->dogrudan || (kip != CELISKI && tek < a)) continue;
        if (kip == CELISKI && !(K(a)->dogrudan & KARSIT)) continue;
        if (kip != CELISKI && K(x)->bozuk) continue;
        if (kip == SORU && !(K(a)->dogrudan & YAKIN)) continue;
        kanit_ara((uint16_t)a, kip);
        for (uint32_t c = a + 1; c < nn; c++) {
            Kesif kayit = *K(K(c)->kok), *z=&kayit;
            /* A contradiction affects every note in the equality chain. */
            if (tek != nn && tek != a && tek != c
                && (kip != CELISKI || (K(tek)->kok != x && K(tek)->kok != K(c)->kok))) continue;
            if (K(c)->once == UINT16_MAX) continue;
            if (kip == CELISKI && !yazili_zit((uint16_t)a, (uint16_t)c)) continue;
            if (kip == SONUC && K(c)->once == a) continue;
            if (kip == SORU && (z->uc != c || z->en_kucuk < a)) continue;
            /* Reverse the path in the empty queue. */
            uint32_t n = 0, u = c;
            while (K(u)->once != u) { K(n++)->kuyruk = (uint16_t)u; u = K(u)->once; }
            if (u != a) continue;
            if (say++ == 200) { puts("..."); goto bitir; }
            int tur = x == K(c)->kok ? ES : z->iliski == KARSIT ? ZIT : KISMI;
            printf("%s\t%s\t%s\t%s\t| ", baslik[kip], M(AD|(a)),
                   kip == SORU ? "?" : ISARET[kip == CELISKI ? ZIT : tur], M(AD|(c)));
            while (n) {
                uint16_t v = K(--n)->kuyruk;
                printf("%s%s %s %s", u == a ? "" : " ; ", M(AD|(u)),
                       ISARET[K(u)->kok == K(v)->kok ? ES : tur], M(AD|(v)));
                u = v;
            }
            if (kip == CELISKI) printf(" ; %s ≠ %s", M(AD|(a)), M(AD|(c)));
            putchar('\n');
        }
    }
bitir:
    dizi_kapat(&d_kesif);
}

/* Gaps */
enum { BIR = 1000000000, ILK = 16 };
typedef struct {
    uint32_t toplam, arti, eksi;
    uint16_t ortak[3];
    uint8_t etki[3];
    int8_t bag;
} BoslukSatir;
typedef struct {
    uint64_t puan;
    uint32_t bosluk, gerilim;
    uint16_t a, c, ortak[3];
} Bosluk;

/* Keep each pair once in this command's temporary link array. */
static int tek_bag(uint32_t i,Bag *b) {
    *b=bag_al(i);
    if (!bag_adres) return 1;
    if ((R(b->a)->bayrak|R(b->b)->bayrak)&GIZLI) return 0;
    uint32_t j=ters(i);
    if (j!=UINT32_MAX) {
        if (j<i) return 0;
        Bag t=bag_al(j);
        if (guclu_mu(t.tur,b->tur)) b->tur=t.tur;
    }
    return 1;
}
static void tekil_baglar(Dizi *derece) {
    if (!bag_adres) {
    uint32_t n = 0;
    for (uint32_t i = 0; i < nb; i++) {
        Bag b = bag_al(i);
        if (b.a == b.b || ((OZ(b.a)->bayrak | OZ(b.b)->bayrak) & GIZLI)) continue;
        if (b.a > b.b) { uint16_t t = b.a; b.a = b.b; b.b = t; }
        bag_koy(n++, b);
    }
    if (n) dizi_sirala(&dB, n, bellek_bag_sira);
    nb = 0;
    for (uint32_t i = 0; i < n; i++) {
        Bag b = bag_al(i);
        if (nb) {
            Bag once = bag_al(nb - 1);
            if (!bag_sira(&once, &b)) {
                if (guclu_mu(b.tur, once.tur)) bag_koy(nb - 1, b);
                continue;
            }
        }
        bag_koy(nb++, b);
    }
    }
    for (uint32_t i = 0; i < nb; i++) {
        Bag b; if (!tek_bag(i,&b)) continue;
        int w = abs(agirlik[b.tur]);
        AL(*derece, uint32_t, b.a) += w;
        AL(*derece, uint32_t, b.b) += w;
    }
    for (uint32_t i = 0; i < nn; i++)
        if (AL(*derece, uint32_t, i) < 10) AL(*derece, uint32_t, i) = 10;
}

static void yol_kat(BoslukSatir *s, uint16_t ortak, int x, int y) {
    if (!x || s->bag) return;
    int etki = abs(x * y);
    s->toplam += etki;
    if (x != 4 && y != 4) {
        if (x * y > 0) s->arti += etki;
        else s->eksi += etki;
    }
    for (int i = 0; i < 3; i++) {
        if (etki < s->etki[i] || (etki == s->etki[i] && ortak > s->ortak[i])) continue;
        for (int j = 2; j > i; j--) {
            s->etki[j] = s->etki[j-1]; s->ortak[j] = s->ortak[j-1];
        }
        s->etki[i] = (uint8_t)etki; s->ortak[i] = ortak;
        break;
    }
}

/* Weights use tenths and path sums use hundredths. Scale the squared ratio
   by 18 decimal places before taking the square root. Intermediate products fit in 64 bits. */
static uint32_t bosluk_orani(uint64_t toplam, uint64_t derece_carpimi) {
    uint64_t kalan = toplam * toplam, payda = 100 * derece_carpimi, kare = 0;
    if (kalan >= payda) return BIR;
    for (int i = 0; i < 4; i++) {
        unsigned carpan = i == 3 ? 1000 : 100000;
        kalan *= carpan;
        kare = kare * carpan + kalan / payda;
        kalan %= payda;
    }
    return kok_al(kare);
}

static unsigned bosluk_yuzde(uint64_t puan) {
    /* Rounded sigmoid transitions after 8%
       10^6 * (2.5 + ln((p+0.5)/(99.5-p))). */
    static const uint32_t esik[] = {
        123727, 245942, 357137, 459344, 554090, 642545, 725632, 804088, 878514,
        949403, 1017168, 1082157, 1144668, 1204954, 1263237, 1319710, 1374540, 1427879,
        1479859, 1530599, 1580207, 1628778, 1676400, 1723154, 1769112, 1814343, 1858909,
        1902867, 1946272, 1989174, 2031621, 2073657, 2115326, 2156667, 2197719, 2238520,
        2279106, 2319512, 2359771, 2399917, 2439982, 2479999, 2520001, 2560018, 2600083,
        2640229, 2680488, 2720894, 2761480, 2802281, 2843333, 2884674, 2926343, 2968379,
        3010826, 3053728, 3097133, 3141091, 3185657, 3230888, 3276846, 3323600, 3371222,
        3419793, 3469401, 3520141, 3572121, 3625460, 3680290, 3736763, 3795046, 3855332,
        3917843, 3982832, 4050597, 4121486, 4195912, 4274368, 4357455, 4445910, 4540656,
        4642863, 4754058, 4876273, 5012306, 5166159,
    };
    unsigned i = 0;
    while (i < sizeof esik / sizeof *esik && puan >= 10000ULL * esik[i]) i++;
    return 8 + i;
}

static void bosluklar(const char *ad) {
    uint32_t tek = ad ? (uint32_t)not_bul(ad) : nn, say = 0;
    if (nn < 3 || nb < 2) return;
    Dizi derece, sat;

    /* Keep only the equality class for this command. */
    for (uint32_t i=0;i<nn;i++) R(i)->grup=i;
    for (uint32_t i=0;i<nb;i++) {
        Bag b=bag_al(i);
        if (b.tur!=ES || !gorunen_bag(&b)) continue;
        uint16_t x=R(b.a)->grup,y=R(b.b)->grup;
        if (x!=y) for (uint32_t j=0;j<nn;j++) if (R(j)->grup==y) R(j)->grup=x;
    }
    dizi_ac(&derece,sizeof(uint32_t),nn); derece.sinir=nn;
    tekil_baglar(&derece);
    enum { DILIM=SAYFA/sizeof(BoslukSatir) };
    dizi_ac(&sat,sizeof(BoslukSatir),DILIM);
    Bosluk ilk[ILK];
#define SAT(i) YER(sat, BoslukSatir, (i))
    for (uint32_t a = tek == nn ? 0 : tek; a < nn && a <= tek; a++) {
        if (OZ(a)->bayrak & GIZLI) continue;
        for (uint32_t i=0;i<nn;i++) { R(i)->hash=0; R(i)->derece=0; }
        for (uint32_t i=0;i<nb;i++) {
            Bag b; if (!tek_bag(i,&b)) continue;
            if (b.a==a) R(b.b)->hash=b.tur+1;
            if (b.b==a) R(b.a)->hash=b.tur+1;
            if (b.tur>=KISMI) {
                if (R(b.a)->grup==R(a)->grup) R(R(b.b)->grup)->derece=1;
                if (R(b.b)->grup==R(a)->grup) R(R(b.a)->grup)->derece=1;
            }
        }
        for (uint32_t l=tek==nn?a+1:0;l<nn;l+=DILIM) {
          dizi_sifirla(&sat);
          for (uint32_t i=0;i<nb;i++) {
            Bag b; if (!tek_bag(i,&b)) continue;
            uint16_t x=R(b.a)->hash,y=R(b.b)->hash;
            if (x && !y && b.b-l<DILIM) yol_kat(SAT(b.b-l),b.a,agirlik[x-1],agirlik[b.tur]);
            if (y && !x && b.a-l<DILIM) yol_kat(SAT(b.a-l),b.b,agirlik[y-1],agirlik[b.tur]);
          }
          for (uint32_t c=l;c<nn && c-l<DILIM;c++) {
            BoslukSatir *s = SAT(c-l);
            if (c == a || !s->toplam) continue;
            /* kesfet reports known and conflicting pairs. */
            if (R(c)->grup==R(a)->grup || R(R(c)->grup)->derece) continue;
            uint64_t d = (uint64_t)AL(derece, uint32_t, a) * AL(derece, uint32_t, c);
            uint32_t bos = bosluk_orani(s->toplam, d);
            /* S - ABS(T) = 2 * min(positive, negative). */
            uint64_t az = s->arti < s->eksi ? s->arti : s->eksi;
            uint64_t payda = 10000ULL * (s->arti + s->eksi) + 1;
            /* Calculate the last digit separately to avoid overflow at 65535 notes. */
            uint64_t pay = 20000 * az * (BIR / 10);
            uint32_t ger = (pay / payda) * 10 + (pay % payda) * 10 / payda;
            uint64_t puan = 28ULL * bos + 24ULL * ger;
            uint32_t k = 0;
            while (k < say && ilk[k].puan >= puan) k++;
            if (k == ILK) continue;
            if (say < ILK) say++;
            for (uint32_t j = say - 1; j > k; j--) ilk[j] = ilk[j-1];
            ilk[k] = (Bosluk){ puan, bos, ger, a < c ? a : c, a < c ? c : a, {0} };
            for (int j = 0; j < 3; j++) ilk[k].ortak[j] = s->etki[j] ? s->ortak[j] : UINT16_MAX;
        }
    }
    }
#undef SAT
    for (uint32_t i = 0; i < say; i++) {
        Bosluk *b = &ilk[i];
        unsigned x = (b->bosluk + 500000) / 1000000, y = (b->gerilim + 500000) / 1000000;
        printf("gap\t%s\t%s\t%u%%\t%u.%03u\t%u.%03u\t| ", M(AD|(b->a)), M(AD|(b->c)),
               bosluk_yuzde(b->puan), x/1000, x%1000, y/1000, y%1000);
        for (int j = 0; j < 3 && b->ortak[j] != UINT16_MAX; j++)
            printf("%s%s", j ? " ; " : "", M(AD|(b->ortak[j])));
        putchar('\n');
    }

    dizi_kapat(&sat); dizi_kapat(&derece); dizi_kapat(&d_kesif);
}
#undef K

static void cizgiler(void) {
    for (uint32_t i = 0; i < nb; i++) {
        Bag b = bag_al(i);
        if (!((N(b.a)->bayrak | N(b.b)->bayrak) & GIZLI))
            printf("%s\t%s\t%s\n", M(N(b.a)->ad), ISARET[b.tur], M(N(b.b)->ad));
    }
}
static void xml(const char *s, int harf_) {
    const unsigned char *p = (const unsigned char *)s, *e = p + strlen(s);
    while (p < e) {
        if (!harf_--) { fputs("…", stdout); return; }
        const unsigned char *q = p; uint32_t c = utf8(&p, e);
        if (c == UINT32_MAX || c == 0xFFFE || c == 0xFFFF || (c < 32 && c != 9 && c != 10 && c != 13)) fputs("�", stdout);
        else if (c == '&') fputs("&amp;", stdout); else if (c == '<') fputs("&lt;", stdout); else if (c == '>') fputs("&gt;", stdout);
        else fwrite(q, 1, (size_t)(p - q), stdout);
    }
}
static void ciz(void) {
    static const char *const RENK[] = { "a855f7", "f59e0b", "ec4899", "22c55e", "2dd4bf", "38bdf8", "facc15", "f87171" };
    int en, boy; Dizi say_, sira; uint32_t g = 0;
    dizi_ac(&say_, 4, nn); dizi_ac(&sira, 4, nn); say_.sinir = sira.sinir = nn;
    boyut(&en, &boy);
    for (uint32_t i = 0; i < nn; i++) if (!(N(i)->bayrak & GIZLI)) for (uint32_t j = 0; j <= i; j++) if (R(j)->grup == R(i)->grup) { AL(say_, uint32_t, j)++; break; }
    for (uint32_t i = 0; i < nn; i++) AL(sira, uint32_t, i) = 99;           /* color the eight largest groups, leaving root and groups under three gray */
    while (g < 8) { uint32_t e = 0, n = 0; for (uint32_t i = 0; i < nn; i++) if (AL(say_, uint32_t, i) > n && R(i)->grup) { n = AL(say_, uint32_t, i); e = i; } if (n < 3) break; AL(say_, uint32_t, e) = 0; for (uint32_t i = 0; i < nn; i++) if (R(i)->grup == R(e)->grup) AL(sira, uint32_t, i) = g; g++; }
    int x = en / 2 + 90, y = boy / 2 + 40;
#define PX(n) (x + (n)->x * en / 2000)
#define PY(n) (y - (n)->y * boy / 2000)
    printf("<svg xmlns=\"http://www.w3.org/2000/svg\" viewBox=\"0 0 %d %d\" font-family=\"system-ui,sans-serif\" font-size=\"11\" text-anchor=\"middle\">\n<rect width=\"100%%\" height=\"100%%\" fill=\"#1c1c1c\"/>\n"
           "<g stroke=\"#515151\">\n<line x1=\"%d\" y1=\"40\" x2=\"%d\" y2=\"%d\"/>\n<line x1=\"90\" y1=\"%d\" x2=\"%d\" y2=\"%d\"/>\n</g>\n<g fill=\"#858585\" font-size=\"12\">\n",
           en + 180, boy + 80, x, x, boy + 40, y, en + 90, y);
    printf("<rect x=\"%d\" y=\"%d\" width=\"4\" height=\"4\" fill=\"#aaa\"/>\n", x - 2, y - 2);
    for (int k = -10; k <= 10; k += 5) if (k) {
        printf("<text x=\"%d\" y=\"%d\">%d</text>\n", x + k * en / 20, y + 16, k);
        printf("<text x=\"%d\" y=\"%d\">%d</text>\n", x - 16, y - k * boy / 20 + 4, k);
    }
    printf("<text x=\"%d\" y=\"%d\">success</text>\n<text x=\"%d\" y=\"22\">%s</text>\n", en + 130, y + 4, x, Y_AD);
    puts("</g>\n<g stroke=\"#8a8a8a\" stroke-opacity=\".33\" stroke-width=\".8\">");
    for (uint32_t i = 0; i < nb; i++) { Bag bag = bag_al(i); uint32_t ti = ters(i); const Not *a = N(bag.a), *b = N(bag.b); if ((a->bayrak | b->bayrak) & GIZLI || (ti != UINT32_MAX && ti < i)) continue;
        printf("<path d=\"M%d %dL%d %d\"%s/>\n", PX(a), PY(a), PX(b), PY(b), bag.tur == ZIT || (ti != UINT32_MAX && bag_al(ti).tur == ZIT) ? " stroke=\"#f87171\" stroke-opacity=\".8\"" : ""); }
    puts("</g>");
    for (uint32_t i = 0; i < nn; i++) { const Not *n = N(i); uint32_t r = 40 + 2 * kok_al((uint64_t)n->derece * 100); if (n->bayrak & GIZLI) continue;   /* radius = 2 * (2 + sqrt(links)) */
        uint32_t si = AL(sira, uint32_t, i);
        const char *renk = si < 8 ? RENK[si] : n->grup ? "b4b4b4" : "e8edf3";
        int bos = puan_x(n) == PUAN_BOS || puan_y(n) == PUAN_BOS;
        if (bos)
            printf("<g opacity=\"0.5\"><circle cx=\"%d\" cy=\"%d\" r=\"%u.%u\" fill=\"#1c1c1c\" stroke=\"#%s\" stroke-width=\"1.8\"/>", PX(n), PY(n), (unsigned)(r / 10), (unsigned)(r % 10), renk);
        else
            printf("<circle cx=\"%d\" cy=\"%d\" r=\"%u.%u\" fill=\"#%s\"/>", PX(n), PY(n), (unsigned)(r / 10), (unsigned)(r % 10), renk);
        printf("<text x=\"%d\" y=\"%d\" fill=\"#a3a3a3\">", PX(n), PY(n) + (int)(r / 10) + 13);
        xml(kisa_ad(n), 26); puts(bos ? "</text></g>" : "</text>"); }
    puts("</svg>"); dizi_kapat(&say_); dizi_kapat(&sira);
}
/* Writing, history and undo */
enum { MAX_NOT = 1048576, SEG_SINIR = 32768, KAYIT_BAS = 71 };
enum { OP_YAZ = 1, OP_EKLE, OP_DEG, OP_SIL, OP_GERI };
static const char *const OP_AD[] = { "", "write", "append", "replace", "delete", "undo" };


#ifndef KART
static char gdir[YOL + 8], gyeni[YOL + 32], ga[YOL + 32], gb[YOL + 32], gseg[YOL + 32];
static char gnot[YOL], gkyol[YOL], gera[YOL], gtam[YOL * 2 + 16];
#endif
static int gfd = -1, gbozuk;

typedef struct {
    uint32_t no, onek, sonek, eski_boy, yeni_boy, crc;
    uint64_t zaman, eski_ozet, yeni_ozet;
    uint16_t yol_boy;
    uint8_t op;
    char kim[16];
} Kayit;
typedef struct { uint32_t ilk, boy; } Seg;
typedef struct { uint32_t no, ilk, yer, boy, bas; } Sinir;
typedef struct { uint32_t seg_ilk, yer, no; } KayitYer;

#ifdef SINAMA
static void kes_bak(int n) { const char *s = getenv("HAFIZA_KES"); if (s && atoi(s) == n) _exit(9); }
#else
static void kes_bak(int n) { (void)n; }
#endif

static void le16_yaz(unsigned char *p, uint16_t v) { p[0] = (unsigned char)v; p[1] = (unsigned char)(v >> 8); }
static void le32_yaz(unsigned char *p, uint32_t v) { for (int i = 0; i < 4; i++) p[i] = (unsigned char)(v >> (i * 8)); }
static void le64_yaz(unsigned char *p, uint64_t v) { for (int i = 0; i < 8; i++) p[i] = (unsigned char)(v >> (i * 8)); }
static uint16_t le16_oku(const unsigned char *p) { return (uint16_t)((unsigned)p[0] | ((unsigned)p[1] << 8)); }
static uint32_t le32_oku(const unsigned char *p) { uint32_t v = 0; for (int i = 0; i < 4; i++) v |= (uint32_t)p[i] << (i * 8); return v; }
static uint64_t le64_oku(const unsigned char *p) { uint64_t v = 0; for (int i = 0; i < 8; i++) v |= (uint64_t)p[i] << (i * 8); return v; }

static uint64_t fnv_ekle(uint64_t h, const void *p, size_t n) {
    const unsigned char *s = p;
    for (size_t i = 0; i < n; i++) h = (h ^ s[i]) * 1099511628211ULL;
    return h;
}
static uint64_t fnv_bitir(uint64_t h) { return h ? h : 1; }
static uint32_t crc_ekle(uint32_t c, const void *p, size_t n) {
    const unsigned char *s = p;
    /* Same record checksum with one table lookup per byte. */
    static const uint32_t tablo[256]={
        0x00000000u,0x77073096u,0xee0e612cu,0x990951bau,0x076dc419u,0x706af48fu,0xe963a535u,0x9e6495a3u,
        0x0edb8832u,0x79dcb8a4u,0xe0d5e91eu,0x97d2d988u,0x09b64c2bu,0x7eb17cbdu,0xe7b82d07u,0x90bf1d91u,
        0x1db71064u,0x6ab020f2u,0xf3b97148u,0x84be41deu,0x1adad47du,0x6ddde4ebu,0xf4d4b551u,0x83d385c7u,
        0x136c9856u,0x646ba8c0u,0xfd62f97au,0x8a65c9ecu,0x14015c4fu,0x63066cd9u,0xfa0f3d63u,0x8d080df5u,
        0x3b6e20c8u,0x4c69105eu,0xd56041e4u,0xa2677172u,0x3c03e4d1u,0x4b04d447u,0xd20d85fdu,0xa50ab56bu,
        0x35b5a8fau,0x42b2986cu,0xdbbbc9d6u,0xacbcf940u,0x32d86ce3u,0x45df5c75u,0xdcd60dcfu,0xabd13d59u,
        0x26d930acu,0x51de003au,0xc8d75180u,0xbfd06116u,0x21b4f4b5u,0x56b3c423u,0xcfba9599u,0xb8bda50fu,
        0x2802b89eu,0x5f058808u,0xc60cd9b2u,0xb10be924u,0x2f6f7c87u,0x58684c11u,0xc1611dabu,0xb6662d3du,
        0x76dc4190u,0x01db7106u,0x98d220bcu,0xefd5102au,0x71b18589u,0x06b6b51fu,0x9fbfe4a5u,0xe8b8d433u,
        0x7807c9a2u,0x0f00f934u,0x9609a88eu,0xe10e9818u,0x7f6a0dbbu,0x086d3d2du,0x91646c97u,0xe6635c01u,
        0x6b6b51f4u,0x1c6c6162u,0x856530d8u,0xf262004eu,0x6c0695edu,0x1b01a57bu,0x8208f4c1u,0xf50fc457u,
        0x65b0d9c6u,0x12b7e950u,0x8bbeb8eau,0xfcb9887cu,0x62dd1ddfu,0x15da2d49u,0x8cd37cf3u,0xfbd44c65u,
        0x4db26158u,0x3ab551ceu,0xa3bc0074u,0xd4bb30e2u,0x4adfa541u,0x3dd895d7u,0xa4d1c46du,0xd3d6f4fbu,
        0x4369e96au,0x346ed9fcu,0xad678846u,0xda60b8d0u,0x44042d73u,0x33031de5u,0xaa0a4c5fu,0xdd0d7cc9u,
        0x5005713cu,0x270241aau,0xbe0b1010u,0xc90c2086u,0x5768b525u,0x206f85b3u,0xb966d409u,0xce61e49fu,
        0x5edef90eu,0x29d9c998u,0xb0d09822u,0xc7d7a8b4u,0x59b33d17u,0x2eb40d81u,0xb7bd5c3bu,0xc0ba6cadu,
        0xedb88320u,0x9abfb3b6u,0x03b6e20cu,0x74b1d29au,0xead54739u,0x9dd277afu,0x04db2615u,0x73dc1683u,
        0xe3630b12u,0x94643b84u,0x0d6d6a3eu,0x7a6a5aa8u,0xe40ecf0bu,0x9309ff9du,0x0a00ae27u,0x7d079eb1u,
        0xf00f9344u,0x8708a3d2u,0x1e01f268u,0x6906c2feu,0xf762575du,0x806567cbu,0x196c3671u,0x6e6b06e7u,
        0xfed41b76u,0x89d32be0u,0x10da7a5au,0x67dd4accu,0xf9b9df6fu,0x8ebeeff9u,0x17b7be43u,0x60b08ed5u,
        0xd6d6a3e8u,0xa1d1937eu,0x38d8c2c4u,0x4fdff252u,0xd1bb67f1u,0xa6bc5767u,0x3fb506ddu,0x48b2364bu,
        0xd80d2bdau,0xaf0a1b4cu,0x36034af6u,0x41047a60u,0xdf60efc3u,0xa867df55u,0x316e8eefu,0x4669be79u,
        0xcb61b38cu,0xbc66831au,0x256fd2a0u,0x5268e236u,0xcc0c7795u,0xbb0b4703u,0x220216b9u,0x5505262fu,
        0xc5ba3bbeu,0xb2bd0b28u,0x2bb45a92u,0x5cb36a04u,0xc2d7ffa7u,0xb5d0cf31u,0x2cd99e8bu,0x5bdeae1du,
        0x9b64c2b0u,0xec63f226u,0x756aa39cu,0x026d930au,0x9c0906a9u,0xeb0e363fu,0x72076785u,0x05005713u,
        0x95bf4a82u,0xe2b87a14u,0x7bb12baeu,0x0cb61b38u,0x92d28e9bu,0xe5d5be0du,0x7cdcefb7u,0x0bdbdf21u,
        0x86d3d2d4u,0xf1d4e242u,0x68ddb3f8u,0x1fda836eu,0x81be16cdu,0xf6b9265bu,0x6fb077e1u,0x18b74777u,
        0x88085ae6u,0xff0f6a70u,0x66063bcau,0x11010b5cu,0x8f659effu,0xf862ae69u,0x616bffd3u,0x166ccf45u,
        0xa00ae278u,0xd70dd2eeu,0x4e048354u,0x3903b3c2u,0xa7672661u,0xd06016f7u,0x4969474du,0x3e6e77dbu,
        0xaed16a4au,0xd9d65adcu,0x40df0b66u,0x37d83bf0u,0xa9bcae53u,0xdebb9ec5u,0x47b2cf7fu,0x30b5ffe9u,
        0xbdbdf21cu,0xcabac28au,0x53b39330u,0x24b4a3a6u,0xbad03605u,0xcdd70693u,0x54de5729u,0x23d967bfu,
        0xb3667a2eu,0xc4614ab8u,0x5d681b02u,0x2a6f2b94u,0xb40bbe37u,0xc30c8ea1u,0x5a05df1bu,0x2d02ef8du,
    };
    for (size_t i=0;i<n;i++) c=(c>>8)^tablo[(c^s[i])&255];
    return c;
}

static void kim_al(char out[16]) {
    const char *s = getenv("HAFIZA_KIM");
    size_t n = 0;
    memset(out, 0, 16);
    if (s) for (; *s && n < 15; s++) {
        unsigned char c = (unsigned char)*s;
        if (c >= 32 && c != 127) out[n++] = (char)c;
    }
    if (!n) out[0] = '-';
}
static uint64_t gecmis_limit(void) {
    const char *s = getenv("HAFIZA_GECMIS");
    uint64_t kb = 256;
    if (s && s[0] >= '0' && s[0] <= '9') {
        char *e = NULL;
        unsigned long long v = strtoull(s, &e, 10);
        if (e && !*e) kb = v < 64 ? 64 : v > 65536 ? 65536 : (uint64_t)v;
    }
    return kb * 1024ULL;
}
static int sayi_mi(const char *s, uint32_t *out) {
    uint64_t v = 0;
    if (!s || !*s) return 0;
    for (const char *p = s; *p; p++) {
        if (*p < '0' || *p > '9') return 0;
        v = v * 10 + (uint64_t)(*p - '0');
        if (v > UINT32_MAX) { *out = 0; return 1; }
    }
    *out = (uint32_t)v;
    return 1;
}

/* Relative paths must be shorter than YOL-16, within DERIN directories and free of empty, dot, underscore and control components.
 * Check real parent directories with lstat. Target must be absent or a regular file. */
static int yol_denetle(const char *y) {
    size_t u = strlen(y);
    if (!u || u >= YOL - 16 || !md_mi(y)) return 0;
    int derin = 0;
    const char *p = y;
    for (;;) {
        if (!*p || *p == '/' || *p == '.' || *p == '_') return 0;
        const char *q = p;
        while (*q && *q != '/') {
            unsigned char c = (unsigned char)*q;
            if (c < 32 || c == 127) return 0;
            q++;
        }
        if (*q == '/') {
            if (++derin > DERIN) return 0;
            p = q + 1;
            if (!*p) return 0;
        } else break;
    }
    struct stat s;
    for (size_t i = 0; i < u; i++) {
        if (y[i] != '/') continue;
        memcpy(gera, y, i); gera[i] = 0;
        if (lstat(tam_yol(gera), &s) == 0) {
            if (!S_ISDIR(s.st_mode)) return 0;
        } else if (errno != ENOENT) return 0;
    }
    if (lstat(tam_yol(y), &s) == 0) {
        if (!S_ISREG(s.st_mode)) return 0;
    } else if (errno != ENOENT) return 0;
    return 1;
}

static int destek_yok(void) {
    return errno == EINVAL || errno == ENOSYS || errno == EOPNOTSUPP || errno == ENOTSUP;
}
static void esitle(int f) {
    if (fsync(f) < 0 && !destek_yok()) son("write error: %s", strerror(errno));
}
static void ust_esitle(const char *yol) {
    const char *s = strrchr(yol, '/');
    if (s) snprintf(yolb, sizeof yolb, "%.*s", s == yol ? 1 : (int)(s - yol), yol);
    int f = open(s ? yolb : ".", O_RDONLY | O_DIRECTORY);
    if (f < 0) son("cannot open directory: %s", strerror(errno));
    esitle(f); close(f);
}
static void klasor_fsync(const char *rel) {
    if (parcali && pfd>=0) { esitle(pfd); return; }
    snprintf(gtam, sizeof gtam, "%s/%s", kok, rel);
    ust_esitle(gtam);
}
static void kilitle(int f) {
    while (flock(f, LOCK_EX) < 0) {
        if (destek_yok() || errno == ENOLCK) break;
        if (errno != EINTR) son("cannot lock: %s", strerror(errno));
    }
}
static int ana_kilit=-1;
static int kok_kilitle(void) {
    if (ana_kilit>=0) {
        int k=dup(ana_kilit);
        if (k<0) son("cannot duplicate lock");
        return k;
    }
    int f = open(kok, O_RDONLY | O_DIRECTORY);
    if (f < 0) son("cannot open notes folder: %s (%s)", kok, strerror(errno));
    kilitle(f);
    return f;
}
static void dizin_sil(void) {
    if (!unlink(dizin_yol)) ust_esitle(dizin_yol);
    else if (errno != ENOENT) son("cannot delete index: %s", strerror(errno));
}
static void ust_klasor_kur(const char *rel) {
    size_t u = strlen(rel);
    for (size_t i = 0; i < u; i++) {
        if (rel[i] != '/') continue;
        memcpy(gera, rel, i); gera[i] = 0;
        const char *tam = tam_yol(gera);
        if (mkdir(tam, 0755) == 0) klasor_fsync(gera);
        else if (errno == EEXIST) {
            struct stat s;
            if (lstat(tam, &s) < 0 || !S_ISDIR(s.st_mode)) son("invalid folder: %s", gera);
        } else son("cannot create folder: %s (%s)", gera, strerror(errno));
    }
}

/* B16 uses a fixed header followed by [path length, text length, header CRC,
 * path, text, record CRC]. UINT32_MAX denotes deletion. Offsets are 32-bit.
 * Lock the root during pack changes. Truncate a partial append only when
 * history has a prepared transaction. Block writes until migration ends. */
static char paket[YOL+16], ara_ad[YOL+24], isaret[YOL+24];

enum { SINIF=16384, ADIM=2097152 };

static char parca_ad[YOL+48];
static const char *seg_isim(const char *dir,uint32_t i) {
    if (i>=2048) son("pack segment limit");
    snprintf(parca_ad,sizeof parca_ad,"%s/%04u",dir,i);
    return parca_ad;
}
static int seg_ac(uint32_t yer) {
    int f=open(seg_isim(paket,yer/ADIM),O_RDONLY|O_NOFOLLOW);
    if (f<0) son("cannot open pack segment");
    return f;
}


/* Packing leaves the note parser idle. Combine headers, short paths
 * and bodies in one write to reduce small JFFS2 records. */
static int toplu=-1;
static size_t dolu_bayt;
static void p_bosalt(void) {
    if (dolu_bayt && !yaz_hepsi(toplu,satir,dolu_bayt))
        son("cannot write pack: %s",strerror(errno));
    dolu_bayt=0;
}
static void p_yaz(int f,const void *p,size_t n) {
    if (toplu!=f) {
        if (!yaz_hepsi(f,p,n)) son("cannot write pack: %s",strerror(errno));
        return;
    }
    const unsigned char *q=p;
    while (n) {
        size_t b=1024-dolu_bayt;
        if (b>n) b=n;
        memcpy(satir+dolu_bayt,q,b); dolu_bayt+=b; q+=b; n-=b;
        if (dolu_bayt==1024) p_bosalt();
    }
}
static uint32_t aktar_crc(int f,uint32_t yer,uint32_t n,int hedef,uint32_t c) {
    while (n) {
        uint32_t k=n>sizeof ak ? sizeof ak : n;
        if (!pread_hepsi(f,ak,k,yer)) son("incomplete record");
        if (hedef>=0) p_yaz(hedef,ak,k);
        c=crc_ekle(c,ak,k); yer+=k; n-=k;
    }
    return c;
}
static void paket_kayit(int f,const char *y,int src,uint32_t yer,uint32_t n) {
    unsigned char h[12];
    uint32_t u=(uint32_t)strlen(y);
    if (!yol_denetle(y) || (n>MAX_NOT && n!=UINT32_MAX)) son("cannot pack: %s",y);
    le32_yaz(h,u); le32_yaz(h+4,n); le32_yaz(h+8,crc_ekle(~0u,h,8));
    p_yaz(f,h,12); p_yaz(f,y,u);
    uint32_t c=crc_ekle(crc_ekle(~0u,h,12),y,u);
    if (n!=UINT32_MAX) c=aktar_crc(src,yer,n,f,c);
    le32_yaz(h,c); p_yaz(f,h,4);
}
static void dogrula(int f,const Not *t) {
    char y[YOL]; unsigned char h[12],z[4];
    uint32_t yer=R(t->yol)->yer%ADIM;
    if (!pread_hepsi(f,h,12,yer)) son("missing record");
    uint32_t n=le32_oku(h);
    if (n>=YOL || !pread_hepsi(f,y,n,yer+12)) son("missing path");
    uint32_t c=aktar_crc(f,yer+12+n,t->boy,-1,crc_ekle(crc_ekle(~0u,h,12),y,n));
    if (!pread_hepsi(f,z,4,yer+12+n+t->boy) || c!=le32_oku(z)) son("bad pack record");
}
/* liste sorts all records and keeps the latest version per path.
 * aranan scans one path for history commands. */
static uint16_t __attribute__((noinline)) yol_ozeti(const char *y) {
    char ad[YOL],yalin[YOL];
    strcpy(ad,govde(y)); ad[strlen(ad)-3]=0;
    sade(ad,yalin,sizeof yalin);
    return (uint16_t)ozet(yalin);
}
static Not paket_tara(int liste,const char *aranan,int onar) {
    Not bulunan={0}; char son_yol[YOL]={0};
    int yarim=onar && !access(tam_yol(".gecmis/hazir"),F_OK);
    unsigned char h[12]; char y[YOL]; struct stat st;
    for (uint32_t no=0;;no++) {
        int fd=open(seg_isim(paket,no),(onar?O_RDWR:O_RDONLY)|O_NOFOLLOW);
        if (fd<0) {
            if (no && errno==ENOENT) break;
            son("missing pack segment");
        }
        tarama_fd=fd; tarama_no=no;
        uint32_t yer=8;
        if (fstat(fd,&st) || !S_ISREG(st.st_mode) || st.st_size>=ADIM ||
            !pread_hepsi(fd,h,8,0) || memcmp(h,"NOT16\r\n!",8)) son("bad pack header");
        uint32_t sonu=(uint32_t)st.st_size;
        while (yer<sonu) {
            if (sonu-yer<12) break;
            if (!pread_hepsi(fd,h,12,yer) || le32_oku(h+8)!=crc_ekle(~0u,h,8)) son("bad pack header");
            uint32_t u=le32_oku(h), n=le32_oku(h+4), b=n==UINT32_MAX?0:n;
            if (!u || u>=YOL || b>MAX_NOT) son("invalid pack size");
            if (sonu-yer<16+u+b) break;
            if (!pread_hepsi(fd,y,u,yer+12)) son("missing pack path");
            y[u]=0;
            if (strlen(y)!=u || !yol_denetle(y)) son("bad pack path");
            Not t={0}; t.zaman=yer+12+u; t.boy=n;
            t.zaman+=no*ADIM;
            if (aranan && !strcmp(y,aranan)) bulunan=t;
            if (tam_kontrol || (aranan && !strcmp(aranan,y)) || n==UINT32_MAX || yarim) {
                uint32_t crc=aktar_crc(fd,yer+12+u,b,-1,crc_ekle(crc_ekle(~0u,h,12),y,u));
                if (!pread_hepsi(fd,h,4,yer+12+u+b) || crc!=le32_oku(h)) son("bad pack record");
            }
            if (liste) {
                /* Ordered migration is linear. A change replaces the prior address
                 * so RAM usage stays independent of history length. */
                uint32_t a=nn,r=nn;
                if (nn && strcmp(y,son_yol)<=0) a=0;
                while (a<r) {
                    uint32_t k=(a+r)/2;
                    if (strcmp(M(k),y)<0) a=k+1; else r=k;
                }
                int var=a<nn && !strcmp(M(a),y);
                if (n==UINT32_MAX) {
                    if (var) {
                        nn--;
                        for (uint32_t k=a;k<nn;k++) *R(k)=*R(k+1);
                        if (nn && a==nn) strcpy(son_yol,M(nn-1));
                    }
                } else {
                    if (!var) {
                        if (nn>=65535) son("compact the pack");
                        dizi_buyut(&dN,nn+1);
                        for (uint32_t k=nn++;k>a;k--) *R(k)=*R(k-1);
                    }
                    if (a+1==nn) strcpy(son_yol,y);
                    *R(a)=(Sat){.yer=no*ADIM+yer,.hash=yol_ozeti(y)};
                }
            }
            yer+=16+u+b;
        }
        if (yer!=sonu) {
            if (!onar || access(tam_yol(".gecmis/hazir"),F_OK) || ftruncate(fd,yer))
                son("incomplete pack");
            esitle(fd);
        }
        paket_son=yer; son_seg=no; tarama_fd=-1; close(fd);
    }
    return bulunan;
}

static int bolum_yeni(const char *ad) {
    int f=open(ad,O_WRONLY|O_CREAT|O_EXCL,0600);
    if (f<0) son("cannot create segment: %s",strerror(errno));
    toplu=f;
    p_yaz(f,"NOT16\r\n!",8);
    return f;
}
static void bitir_fd(int f) {
    if (toplu==f) { p_bosalt(); toplu=-1; }
    esitle(f); if (close(f)) son("cannot close file");
}
/* Use available space as reported by the filesystem and try to reserve
 * three erase blocks for undo and deletion. */
static void alan_koru(uint64_t istek) {
    struct statvfs v;
    if (!statvfs(kok,&v) && v.f_frsize && (uint64_t)v.f_bavail*v.f_frsize<istek+49152)
        son("notes full, compact or delete");
}
static void paket_ekle(const char *y,int var) {
    once_son=son_konum();
    Not eski=paket_tara(0,y,0);
    if (eski.zaman && eski.boy!=UINT32_MAX) once_yer=eski.zaman-12-strlen(y);
    int f=var?open(gyeni,O_RDONLY|O_NOFOLLOW):-1;
    struct stat st;
    if (var && (f<0 || fstat(f,&st))) son("cannot open new note");
    uint32_t n=var?(uint32_t)st.st_size:0;
    int yeni=paket_son>8 && paket_son+16+strlen(y)+n>SINIF;
    if (yeni) unlink(ara_ad);
    int out=yeni?bolum_yeni(ara_ad):open(seg_isim(paket,son_seg),O_WRONLY|O_APPEND|O_NOFOLLOW);
    if (out<0) son("cannot open pack");
    toplu=out;
    paket_kayit(out,y,f,0,var?n:UINT32_MAX);
    bitir_fd(out);
    if (yeni) {
        if (rename(ara_ad,seg_isim(paket,son_seg+1))) son("cannot append segment: %s",strerror(errno));
        esitle(pfd);
    }
    if (var) { close(f); unlink(gyeni); }
}
static void paket_ac(int yaz) {
    snprintf(paket,sizeof paket,"%s/.not16",kok);
    snprintf(ara_ad,sizeof ara_ad,"%s/.not16.yeni",kok);
    snprintf(isaret,sizeof isaret,"%s/.not16.gecis",kok);
    pfd=open(paket,O_RDONLY|O_DIRECTORY|O_NOFOLLOW);
    if (pfd<0 && errno!=ENOENT) son("cannot open pack");
    if (pfd>=0 && (!pencereli || yaz)) paket_tara(0,NULL,yaz);
}
/* The pack is append-only. Cleanup and migration remove the index first.
 * Checking hash validity requires no full text scan. */
static int ozet_gecerli(uint32_t son) {
    struct stat st;
    uint32_t son_no=son/ADIM;
    if (son%ADIM<8) return 0;
    for (uint32_t j=0;j<=son_no;j++) {
        if (lstat(seg_isim(paket,j),&st) || !S_ISREG(st.st_mode) || st.st_size<8) return 0;
    }
    if (st.st_size!=son%ADIM) return 0;
    return son_no==2047 || (lstat(seg_isim(paket,son_no+1),&st)<0 && errno==ENOENT);
}
static void bolumleri_sil(const char *dir) {
    uint32_t i=0;
    while (!access(seg_isim(dir,i),F_OK)) i++;
    while (i) if (unlink(seg_isim(dir,--i))) son("cannot remove temporary segment");
    if (rmdir(dir) && errno!=ENOENT) son("cannot remove temporary directory");
}
static int konum_sira(const void *a,const void *b) {
    uint32_t x=((const Sat*)a)->yer,y=((const Sat*)b)->yer;
    return (x>y)-(x<y);
}
static void paket_temizle(void) {
    listele(); dizi_sirala(&dN,nn,konum_sira);
    uint32_t j=0;
    for (uint32_t no=0;no<=son_seg;no++) {
        uint32_t ilk=j,boy=8;
        while (j<nn && R(j)->yer/ADIM==no) {
            Not t=*N(j); boy+=16+strlen(M(j))+t.boy; j++;
        }
        int f=seg_ac(no*ADIM); struct stat st;
        if (fstat(f,&st)) son("cannot read segment");
        if (boy!=st.st_size) {
            unlink(ara_ad); int out=bolum_yeni(ara_ad);
            for (uint32_t i=ilk;i<j;i++) {
                Not t=*N(i); paket_kayit(out,M(i),f,t.zaman%ADIM,t.boy);
            }
            bitir_fd(out); close(f); yol_kapat();
            if (rename(ara_ad,seg_isim(paket,no))) son("compaction failed");
            esitle(pfd);
        } else close(f);
    }
}
static void aktarim(int tur) {
    /* 1 pack, 2 unpack, 3 compact. Repeat the command to resume. */
    int kilit=kok_kilitle();
    paket_ac(1);
    char gec[YOL+32]; snprintf(gec,sizeof gec,"%s/.not16.tasi",kok);
    int m=open(isaret,O_RDONLY|O_NOFOLLOW);
    char kip='0'+tur, eski;
    if (m>=0) {
        if (read(m,&eski,1)!=1 || kip!=eski) son("finish interrupted migration first");
        close(m);
    } else {
        if (errno==ENOENT && tur==1 && pfd>=0) { close(kilit); return; }
        if (errno!=ENOENT || ((tur==1)!=(pfd<0))) son("invalid pack state");
        if (tur!=3) {
            if (tur==2) { listele(); uint64_t b=0; for (uint32_t i=0;i<nn;i++) b+=N(i)->boy+512; alan_koru(b); }
            struct stat st;
            if (!lstat(gec,&st) || errno!=ENOENT) son("migration directory exists");
            if (tur==1) {
                listele(); uint64_t gereken=0;
                for (uint32_t i=0;i<nn;i++) {
                    Not t=*N(i);
                    if (!yol_denetle(M(t.yol)) || t.boy>MAX_NOT) son("invalid note: %s",M(t.yol));
                    gereken+=t.boy+strlen(M(t.yol))+16;
                }
                alan_koru(gereken+gereken/10);
            }
            unlink(ara_ad); m=open(ara_ad,O_WRONLY|O_CREAT|O_EXCL,0600);
            if (m<0) son("cannot start migration");
            p_yaz(m,&kip,1); bitir_fd(m); if (rename(ara_ad,isaret)) son("cannot write marker"); esitle(kilit);
        }
    }
    dizin_sil();

    if (tur==3) paket_temizle();
    if (tur==1 && pfd<0) {
        if (!dN.b) listele();
        bolumleri_sil(gec);
        if (mkdir(gec,0700)) son("cannot create migration directory");
        uint32_t no=0,boy=8;
        int f=bolum_yeni(seg_isim(gec,no));
        for (uint32_t i=0;i<nn;i++) {
            Not t=*N(i); const char *y=M(t.yol);
            uint32_t b=16+strlen(y)+t.boy;
            if (boy>8 && boy+b>SINIF) {
                bitir_fd(f); f=bolum_yeni(seg_isim(gec,++no)); boy=8;
            }
            cekirdek_birak();
            int src=open(tam_yol(y),O_RDONLY|O_NOFOLLOW);
            if (src<0) son("cannot open note");
            paket_kayit(f,y,src,0,t.boy); close(src); boy+=b;
        }
        bitir_fd(f); ust_esitle(seg_isim(gec,no));
        if (rename(gec,paket)) son("cannot move pack");
        esitle(kilit); paket_ac(1);
    }
    if (tur!=3 && pfd>=0) {
        listele();
        for (uint32_t i=0;i<nn;i++) {
            Not t=*N(i); const char *y=M(t.yol);
            int src=seg_ac(t.zaman); t.zaman%=ADIM;
            cekirdek_birak();
            int f=open(tam_yol(y),O_RDONLY|O_NOFOLLOW);
            if (f>=0) {
                struct stat st;
                if (fstat(f,&st) || st.st_size!=t.boy) son("file differs: %s",y);
                for (uint32_t k=0;k<t.boy;) {
                    size_t b=t.boy-k<AKB/2?t.boy-k:AKB/2;
                    if (!pread_hepsi(src,ak,b,t.zaman+k) || !oku_hepsi(f,ak+AKB/2,b) ||
                        memcmp(ak,ak+AKB/2,b)) son("file differs: %s",y);
                    k+=b;
                }
                close(f);
                if (tur==1 && unlink(tam_yol(y))) son("cannot remove source");
            } else if (errno!=ENOENT) son("cannot open file");
            else if (tur==2) {
                ust_klasor_kur(y); unlink(ara_ad);
                f=open(ara_ad,O_WRONLY|O_CREAT|O_EXCL,0600);
                if (f<0) son("cannot create note");
                aktar_crc(src,t.zaman,t.boy,f,~0u);
                esitle(f);
                if (close(f) || rename(ara_ad,tam_yol(y))) son("cannot move note");
            }
            close(src); klasor_fsync(y);
        }
        if (tur==2) {
            yol_kapat(); close(pfd); pfd=-1;
            if (rename(paket,gec)) son("cannot remove pack");
            esitle(kilit);
        }
    }
    if (tur==2) bolumleri_sil(gec);
    if (tur!=3 && unlink(isaret)) son("cannot remove migration marker");
    esitle(kilit); close(kilit);
}

static void yol_listesi(void) { listele(); }
static void not_coz(const char *x, int yaz_mi, char out[YOL]) {
    char q[YOL], a[YOL], b[YOL];
    size_t u = strlen(x);
    if (!u || u >= YOL - 16) son("invalid note path: %s", x);
    if (strchr(x, '/') || md_mi(x)) {                          /* .md implies a full path so README.md cannot resolve to inbox/README */
        if (md_mi(x)) snprintf(q, sizeof q, "%s", x);
        else {
            if (u + 3 >= YOL - 16) son("invalid note path: %s", x);
            snprintf(q, sizeof q, "%s.md", x);
        }
        if (!yol_denetle(q)) son("invalid note path: %s", x);
        if (yaz_mi) { snprintf(out, YOL, "%s", q); return; }
        yol_listesi();
        for (uint32_t i = 0; i < nn; i++)
            if (!strcmp(M(i), q)) { snprintf(out, YOL, "%s", M(i)); return; }
        sade(q, a, sizeof a);
        for (uint32_t i = 0; i < nn; i++) {
            sade(M(i), b, sizeof b);
            if (!strcmp(a, b)) {
                snprintf(out, YOL, "%s", M(i));
                if (!yol_denetle(out)) son("invalid note path: %s", out);
                return;
            }
        }
        son("no note named '%s'", x);
    }
    if (md_mi(x)) { memcpy(q, x, u - 3); q[u - 3] = 0; }
    else snprintf(q, sizeof q, "%s", x);
    yol_listesi();
    int idx = bag_bul(q);
    if (idx >= 0) {
        snprintf(out, YOL, "%s", M(N((uint32_t)idx)->yol));
        if (!yol_denetle(out)) son("invalid note path: %s", out);
        return;
    }
    if (!yaz_mi) son("no note named '%s'", x);
    if (md_mi(x)) snprintf(out, YOL, "%s", x);
    else {
        if (u + 3 >= YOL - 16) son("invalid note path: %s", x);
        snprintf(out, YOL, "%s.md", x);
    }
    if (!yol_denetle(out)) son("invalid note path: %s", x);
}

static int kurtar(void);
static void gecmis_ac(int oku) {
    struct stat s;
    snprintf(gdir, sizeof gdir, "%s/.gecmis", kok);
    snprintf(gyeni, sizeof gyeni, "%s/yeni", gdir);
    snprintf(ga, sizeof ga, "%s/a", gdir);
    snprintf(gb, sizeof gb, "%s/b", gdir);
    /* Avoid opening mid-move. If moved while waiting for the lock, open the new directory. */
    for (;;) {
        int kilit = kok_kilitle();
        if (!oku && mkdir(gdir, 0700) < 0 && errno != EEXIST) son("cannot create .gecmis: %s", strerror(errno));
        gfd = open(gdir, O_RDONLY | O_DIRECTORY | O_NOFOLLOW);
        if (gfd < 0 && oku && errno == ENOENT) { close(kilit); return; }
        if (gfd < 0) son("cannot open .gecmis: %s", strerror(errno));
        close(kilit);
        kilitle(gfd);
        struct stat st;
        if (fstat(gfd, &st)) son("cannot read .gecmis: %s", strerror(errno));
        if (!lstat(gdir, &s)) {
            if (s.st_dev == st.st_dev && s.st_ino == st.st_ino) break;
        } else if (errno != ENOENT) son("cannot read .gecmis: %s", strerror(errno));
        close(gfd);
    }
    if (oku && access(gdir, W_OK)) return;
    gbozuk = !kurtar();
    if (oku) return;
    unlink(ga); unlink(gb); unlink(gyeni);
}
static const char *seg_yol(uint32_t ilk) { snprintf(gseg, sizeof gseg, "%s/%010u", gdir, (unsigned)ilk); return gseg; }
static int seg_ad_mi(const char *a, uint32_t *no) {
    uint64_t v = 0;
    for (int i = 0; i < 10; i++) { if (a[i] < '0' || a[i] > '9') return 0; v = v * 10 + (uint64_t)(a[i] - '0'); }
    if (a[10] || !v || v > UINT32_MAX) return 0;
    *no = (uint32_t)v; return 1;
}
static int seg_sira(const void *a, const void *b) { uint32_t x = ((const Seg *)a)->ilk, y = ((const Seg *)b)->ilk; return (x > y) - (x < y); }
static uint32_t seg_boy(const struct stat *s) {
    if (!S_ISREG(s->st_mode) || s->st_nlink != 1 || s->st_size < 0
        || (uint64_t)s->st_size > SEG_SINIR + KAYIT_BAS + YOL + MAX_NOT) return 0;
    return (uint32_t)s->st_size;
}

static void kayit_paketle(unsigned char h[KAYIT_BAS], const Kayit *k) {
    memcpy(h, "HGC1", 4);
    le32_yaz(h + 4, k->no); le64_yaz(h + 8, k->zaman); h[16] = k->op;
    memcpy(h + 17, k->kim, 16); le16_yaz(h + 33, k->yol_boy);
    le32_yaz(h + 35, k->onek); le32_yaz(h + 39, k->sonek);
    le32_yaz(h + 43, k->eski_boy); le32_yaz(h + 47, k->yeni_boy);
    le64_yaz(h + 51, k->eski_ozet); le64_yaz(h + 59, k->yeni_ozet);
    le32_yaz(h + 67, k->crc);
}
static int kayit_coz(const unsigned char h[KAYIT_BAS], Kayit *k) {
    if (memcmp(h, "HGC1", 4)) return 0;
    k->no = le32_oku(h + 4); k->zaman = le64_oku(h + 8); k->op = h[16];
    memcpy(k->kim, h + 17, 16); k->kim[15] = 0;
    if (!k->kim[0]) k->kim[0] = '-';
    k->yol_boy = le16_oku(h + 33);
    k->onek = le32_oku(h + 35); k->sonek = le32_oku(h + 39);
    k->eski_boy = le32_oku(h + 43); k->yeni_boy = le32_oku(h + 47);
    k->eski_ozet = le64_oku(h + 51); k->yeni_ozet = le64_oku(h + 59);
    k->crc = le32_oku(h + 67);
    if (!k->no || k->op < OP_YAZ || k->op > OP_GERI || !k->yol_boy || k->yol_boy >= YOL - 16) return 0;
    if ((uint64_t)k->onek + k->sonek + k->eski_boy > MAX_NOT) return 0;
    if ((uint64_t)k->onek + k->sonek + k->yeni_boy > MAX_NOT) return 0;
    if ((!k->eski_ozet && !k->yeni_ozet) || (k->op == OP_SIL && k->yeni_ozet)
        || (k->op != OP_SIL && k->op != OP_GERI && !k->yeni_ozet)
        || ((k->op == OP_EKLE || k->op == OP_DEG) && !k->eski_ozet)) return 0;
    if (!k->eski_ozet && (k->onek || k->sonek || k->eski_boy)) return 0;
    if (!k->yeni_ozet && (k->onek || k->sonek || k->yeni_boy)) return 0;
    return 1;
}
static int kayit_oku(int f, uint32_t seg_boy, uint32_t yer, Kayit *k, char yol[YOL]) {
    unsigned char h[KAYIT_BAS];
    if (yer > seg_boy || seg_boy - yer < KAYIT_BAS) return 0;
    if (lseek(f, (off_t)yer, SEEK_SET) < 0 || !oku_hepsi(f, h, KAYIT_BAS)) return 0;
    if (!kayit_coz(h, k)) return 0;
    uint64_t top = (uint64_t)KAYIT_BAS + k->yol_boy + k->eski_boy;
    if (top > (uint64_t)(seg_boy - yer)) return 0;
    if (!oku_hepsi(f, yol, k->yol_boy)) return 0;
    yol[k->yol_boy] = 0;
    if (memchr(yol, 0, k->yol_boy)) return 0;
    uint32_t crc = crc_ekle(0xFFFFFFFFu, h, KAYIT_BAS - 4);
    crc = crc_ekle(crc, yol, k->yol_boy);
    uint32_t kal = k->eski_boy;
    while (kal) {
        uint32_t n = kal < sizeof ak ? kal : (uint32_t)sizeof ak;
        if (!oku_hepsi(f, ak, n)) return 0;
        crc = crc_ekle(crc, ak, n);
        kal -= n;
    }
    return (crc ^ 0xFFFFFFFFu) == k->crc;
}
static uint64_t fnv_dosya(int f, uint32_t *boy) {
    uint64_t h = 14695981039346656037ULL; uint32_t t = 0; ssize_t r;
    if (lseek(f, 0, SEEK_SET) < 0) son("read error: %s", strerror(errno));
    for (;;) {
        r = read(f, ak, sizeof ak);
        if (r < 0) { if (errno == EINTR) continue; son("read error: %s", strerror(errno)); }
        if (!r) break;
        if ((uint32_t)r > MAX_NOT - t) son("note is larger than 1 MB");
        h = fnv_ekle(h, ak, (size_t)r); t += (uint32_t)r;
    }
    *boy = t; return fnv_bitir(h);
}
static int eski_ac(const char *rel, uint32_t *boy, uint64_t *ozet, int sart) {
    struct stat s;
    snprintf(gtam, sizeof gtam, "%s/%s", kok, rel);
    int f;
    if (pfd>=0) {
        Not t=paket_tara(0,rel,0);
        if (!t.zaman || t.boy==UINT32_MAX) { errno=ENOENT; f=-1; }
        else {
            int src=seg_ac(t.zaman); f=gecici();
            aktar_crc(src,t.zaman%ADIM,t.boy,f,~0u); close(src);
        }
    } else f = open(gtam, O_RDONLY | O_NOFOLLOW);
    if (f < 0) {
        if (!sart && errno == ENOENT) { *boy = 0; *ozet = 0; return -1; }
        son("cannot open note: %s (%s)", rel, strerror(errno));
    }
    if (fstat(f, &s) < 0 || !S_ISREG(s.st_mode)) { close(f); son("not a regular file: %s", rel); }
    if (s.st_size < 0 || s.st_size > (off_t)MAX_NOT) { close(f); son("note is larger than 1 MB: %s", rel); }
    *ozet = fnv_dosya(f, boy);
    return f;
}
/* bekle means appending, hazır means durable append, son means durable note too.
 * Truncate only the partial append identified by bekle and preserve completed records. */
enum { SINIR_BOY = 24 };
static int sinir_oku(const char *ad, Sinir *s) {
    int f = openat(gfd, ad, O_RDONLY | O_NOFOLLOW | O_NONBLOCK);
    if (f < 0 && errno == ENOENT) return 0;
    unsigned char *h = satir;
    if (f < 0) return -1;
    if (!oku_hepsi(f, h, SINIR_BOY) || read(f, h + SINIR_BOY, 1) != 0
        || crc_ekle(0, h, 20) != le32_oku(h + 20)) { close(f); return -1; }
    close(f);
    *s = (Sinir){ le32_oku(h), le32_oku(h + 4), le32_oku(h + 8), le32_oku(h + 12), le32_oku(h + 16) };
    if (!s->bas || s->bas > s->ilk || s->ilk > s->no || s->yer >= s->boy
        || (!s->yer != (s->ilk == s->no))) return -1;
    return 1;
}
static void sinir_yaz(uint32_t no, uint32_t ilk, uint32_t yer, uint32_t boy, uint32_t bas) {
    unsigned char *h = satir;
    le32_yaz(h, no); le32_yaz(h + 4, ilk); le32_yaz(h + 8, yer);
    le32_yaz(h + 12, boy); le32_yaz(h + 16, bas); le32_yaz(h + 20, crc_ekle(0, h, 20));
    int f = open(ga, O_WRONLY | O_CREAT | O_EXCL | O_NOFOLLOW, 0600);
    if (f < 0 || !yaz_hepsi(f, h, SINIR_BOY) || fsync(f) || close(f) || renameat(gfd, "a", gfd, "bekle")) {
        int e = errno; unlink(gyeni); unlink(ga); son("cannot write history: %s", strerror(e));
    }
    esitle(gfd);
}
static void sinir_tasi(const char *eski, const char *yeni) {
    if (renameat(gfd, eski, gfd, yeni)) son("cannot write history: %s", strerror(errno));
    esitle(gfd);
}
static int kurtar(void) {
    Sinir b, s; struct stat st;
    int hazir = sinir_oku("hazir", &b);
    int bekle = sinir_oku("bekle", hazir ? &s : &b);
    if (hazir < 0 || bekle < 0 || (hazir && bekle)) return 0;
    if (!hazir && !bekle) return 1;
    int var = sinir_oku("son", &s);
    if (var < 0 || (var && (s.no == UINT32_MAX || s.no + 1 != b.no || (b.yer && (b.ilk != s.ilk || b.yer != s.boy)))))
        return 0;
    const char *y = seg_yol(b.ilk);
    int f = open(y, O_RDWR | O_NOFOLLOW | O_NONBLOCK);
    if (f < 0) {
        if (errno != ENOENT || b.yer || hazir) return 0;
    } else {
        if (fstat(f, &st)) son("cannot read history segment");
        uint32_t boy = seg_boy(&st);
        if (!S_ISREG(st.st_mode) || st.st_nlink != 1 || (!boy && st.st_size) || boy < b.yer || boy > b.boy) { close(f); return 0; }
        if (hazir) {
            Kayit k; uint64_t h; uint32_t n;
            if (boy != b.boy || !kayit_oku(f, boy, b.yer, &k, gkyol) || k.no != b.no || !yol_denetle(gkyol)
                || b.yer + KAYIT_BAS + k.yol_boy + k.eski_boy != boy) { close(f); return 0; }
            int nf = eski_ac(gkyol, &n, &h, 0);
            if (nf >= 0) close(nf);
            if (h == k.yeni_ozet) {
                close(f); klasor_fsync(gkyol); sinir_tasi("hazir", "son"); return 1;
            }
            sinir_tasi("hazir", "bekle");  /* truncation itself can be interrupted */
        }
        if (b.yer) {
            if (ftruncate(f, (off_t)b.yer)) son("cannot repair partial segment: %s", strerror(errno));
            if (fsync(f)) son("write error: %s", strerror(errno));
        } else if (unlink(y)) son("cannot repair partial segment: %s", strerror(errno));
        close(f);
    }
    esitle(gfd);
    kes_bak(5);
    if (unlinkat(gfd, "bekle", 0)) son("cannot repair partial segment: %s", strerror(errno));
    esitle(gfd);
    return 1;
}
static void seg_sil(uint32_t ilk) {
    if (unlink(seg_yol(ilk))) son("cannot delete old segment: %s", strerror(errno));
}
/* Ignore corrupt record lengths. Verify the next header by checksum too. */
static int kayit_bul(int f, uint32_t boy, uint32_t *yer, Kayit *k) {
    while (*yer < boy) {
        if (kayit_oku(f, boy, *yer, k, gkyol)) return 1;
        gbozuk = 1;
        (*yer)++;
        while (*yer < boy) {
            uint32_t n = boy - *yer < sizeof ak ? boy - *yer : (uint32_t)sizeof ak;
            if (!pread_hepsi(f, ak, n, *yer)) son("cannot read history segment");
            uint32_t i = 0;
            while (i + 4 <= n && memcmp(ak + i, "HGC1", 4)) i++;
            if (i + 4 <= n) { *yer += i; break; }
            *yer += i ? i : n;
        }
    }
    return 0;
}
static uint32_t seg_listele(Dizi *ds, uint32_t *ns, int temizle) {
    dizi_hazirla(ds, sizeof(Seg)); *ns = 0;
    if (gfd < 0) return 0;
    DIR *d = opendir(gdir); struct dirent *e; struct stat st; Sinir s;
    int var = sinir_oku("son", &s);
    if (var < 0) { gbozuk = 1; var = 0; }
    if (!d) son("cannot read .gecmis: %s", strerror(errno));
    while (errno = 0, (e = readdir(d))) {
        uint32_t ilk;
        if (!seg_ad_mi(e->d_name, &ilk)) continue;
        if (lstat(seg_yol(ilk), &st)) son("cannot read history segment");
        uint32_t boy = seg_boy(&st);
        if (!boy) { gbozuk = 1; continue; }
        dizi_buyut(ds, *ns + 1);
        *YER(*ds, Seg, (*ns)++) = (Seg){ ilk, boy };
    }
    if (errno || closedir(d)) son("cannot read .gecmis: %s", strerror(errno));
    dizi_sirala(ds, *ns, seg_sira);
    uint32_t no = 0, n = 0, son_yer = 0;
    for (uint32_t i = 0; i < *ns; i++) {
        Seg sg = AL(*ds, Seg, i);
        if (var && sg.ilk < s.bas) continue;
        if (sg.ilk != (n ? no + 1 : var ? s.bas : sg.ilk)) gbozuk = 1;
        int f = open(seg_yol(sg.ilk), O_RDONLY | O_NOFOLLOW);
        if (f < 0) son("cannot read history segment");
        uint32_t yer = 0; Kayit k;
        while (kayit_bul(f, sg.boy, &yer, &k)) {
            if (k.no != (yer ? no + 1 : sg.ilk)) gbozuk = 1;
            if (k.no > no) no = k.no;
            son_yer = yer;
            yer += KAYIT_BAS + k.yol_boy + k.eski_boy;
        }
        close(f); n++;
    }
    if (var && (!n || s.no != no || s.yer != son_yer || s.ilk != AL(*ds, Seg, *ns - 1).ilk || s.boy != AL(*ds, Seg, *ns - 1).boy))
        gbozuk = 1;
    if (n < *ns && temizle && !gbozuk) {
        esitle(gfd);
        for (uint32_t i = 0; i < *ns - n; i++) seg_sil(AL(*ds, Seg, i).ilk);
        esitle(gfd);
    }
    if (n < *ns) {
        for (uint32_t i = 0; i < n; i++) AL(*ds, Seg, i) = AL(*ds, Seg, *ns - n + i);
        *ns = n;
    }
    /* On undo, never reuse the number of a corrupt final record. */
    if (gbozuk && var && !temizle && s.no > no) no = s.no;
    return no;
}
/* Recover the number from backup if interrupted between a move and the first record. */
static uint32_t yedek(int sil) {
    const char *y = tam_yol(".gecmis-bozuk");
    int fd = open(y, O_RDONLY | O_DIRECTORY | O_NOFOLLOW);
    if (fd < 0 && (errno == ENOENT || !sil)) return 0;
    DIR *d = fd < 0 ? NULL : fdopendir(fd);
    if (!d) son("cannot open .gecmis-bozuk: %s", strerror(errno));
    struct dirent *e; struct stat st; uint32_t no = 0;
    for (int tur = 0; tur <= sil; tur++) {
        while (errno = 0, (e = readdir(d))) {
            const char *a = e->d_name; uint32_t ilk;
            if (!strcmp(a, ".") || !strcmp(a, "..")) continue;
            int seg = seg_ad_mi(a, &ilk);
            if (sil && ((!seg && strcmp(a, "son") && strcmp(a, "bekle") && strcmp(a, "hazir")
                && strcmp(a, "a") && strcmp(a, "b") && strcmp(a, "yeni"))
                || fstatat(fd, a, &st, AT_SYMLINK_NOFOLLOW) || !S_ISREG(st.st_mode) || st.st_nlink != 1))
                son("unexpected file in .gecmis-bozuk");
            if (tur && unlinkat(fd, a, 0)) son("cannot delete backup: %s", strerror(errno));
            if (sil || !seg) continue;
            int f = openat(fd, a, O_RDONLY | O_NOFOLLOW | O_NONBLOCK);
            if (f < 0) continue;
            uint32_t yer = 0, boy = fstat(f, &st) ? 0 : seg_boy(&st); Kayit k;
            while (kayit_bul(f, boy, &yer, &k)) {
                if (k.no > no) no = k.no;
                yer += KAYIT_BAS + k.yol_boy + k.eski_boy;
            }
            close(f);
        }
        if (errno) son("cannot read backup: %s", strerror(errno));
        rewinddir(d);
    }
    closedir(d);
    if (sil && rmdir(y)) son("cannot delete backup: %s", strerror(errno));
    return no;
}
static void gecmis_ayir(int yeni) {
    yedek(1);
    int kilit = kok_kilitle();
    if (rename(gdir, tam_yol(".gecmis-bozuk"))) son("cannot move history: %s", strerror(errno));
    ust_esitle(gdir);
    kes_bak(7);
    int eski = gfd;
    if (mkdir(gdir, 0700) || (gfd = open(gdir, O_RDONLY | O_DIRECTORY | O_NOFOLLOW)) < 0)
        son("cannot create .gecmis: %s", strerror(errno));
    kilitle(gfd);
    close(kilit); gbozuk = 0;
    if (yeni && renameat(eski, "yeni", gfd, "yeni")) son("cannot move temporary file: %s", strerror(errno));
    close(eski);
    fprintf(stderr, "memory: warning: history was damaged and moved to .gecmis-bozuk\n");
}
static int yeni_ac(void) {
    unlink(gyeni);
    int f = open(gyeni, O_RDWR | O_CREAT | O_EXCL | O_NOFOLLOW, 0644);
    if (f < 0) son("cannot open temporary file: %s", strerror(errno));
    return f;
}
static void ak_kopyala(int src, int dst, uint32_t adet, int tumu, uint32_t *boy, uint64_t *h, int sil_kip) {
    uint32_t kal = adet;
    while (tumu || kal) {
        size_t iste = (!tumu && kal < sizeof ak) ? (size_t)kal : sizeof ak;
        ssize_t r = read(src, ak, iste);
        if (r < 0) {
            if (errno == EINTR) continue;
            if (sil_kip & 1) unlink(gyeni);
            if (sil_kip & 2) { unlink(ga); unlink(gb); }
            son("read error: %s", strerror(errno));
        }
        if (!r) {
            if (tumu) break;
            if (sil_kip & 1) unlink(gyeni);
            if (sil_kip & 2) { unlink(ga); unlink(gb); }
            son("unexpected end of file");
        }
        if ((uint32_t)r > MAX_NOT - *boy) {
            if (sil_kip & 1) unlink(gyeni);
            if (sil_kip & 2) { unlink(ga); unlink(gb); }
            son("note is larger than 1 MB");
        }
        if (!yaz_hepsi(dst, ak, (size_t)r)) {
            if (sil_kip & 1) unlink(gyeni);
            if (sil_kip & 2) { unlink(ga); unlink(gb); }
            son("write error: %s", strerror(errno));
        }
        *h = fnv_ekle(*h, ak, (size_t)r);
        *boy += (uint32_t)r;
        if (!tumu) kal -= (uint32_t)r;
    }
}
static int kayit_yaz_parca(int fd, const void *p, size_t n, uint32_t *yazilan, uint32_t kes_yer) {
#ifdef SINAMA
    if (kes_yer && *yazilan < kes_yer && *yazilan + n >= kes_yer) {
        size_t ilk = (size_t)(kes_yer - *yazilan);
        if (ilk && !yaz_hepsi(fd, p, ilk)) return 0;
        _exit(9);
    }
#else
    (void)kes_yer;
#endif
    if (n && !yaz_hepsi(fd, p, n)) return 0;
    *yazilan += (uint32_t)n;
    return 1;
}

static void degisiklik_bitir(const char *rel, uint8_t op, int eski_fd, uint32_t eski_tam, uint64_t eski_ozet,
                             int yeni_fd, uint32_t yeni_tam, uint64_t yeni_ozet) {
    uint32_t onek = 0, sonek = 0, eski_boy = 0, yeni_boy = 0;
    if (!eski_ozet && !yeni_ozet) { puts("unchanged"); return; }
    if (eski_ozet && yeni_ozet) {
        uint32_t mn = eski_tam < yeni_tam ? eski_tam : yeni_tam;
        if (lseek(eski_fd, 0, SEEK_SET) < 0 || lseek(yeni_fd, 0, SEEK_SET) < 0) {
            close(yeni_fd); unlink(gyeni); close(eski_fd); son("read error");
        }
        while (onek < mn) {
            uint32_t n = mn - onek < AKB / 2 ? mn - onek : AKB / 2, i;
            if (!oku_hepsi(eski_fd, ak, n) || !oku_hepsi(yeni_fd, ak + AKB / 2, n)) {
                close(yeni_fd); unlink(gyeni); close(eski_fd); son("read error");
            }
            for (i = 0; i < n && ak[i] == ak[AKB / 2 + i]; i++) {}
            onek += i;
            if (i < n) break;
        }
        if (onek == eski_tam && onek == yeni_tam) {
            close(yeni_fd); unlink(gyeni); close(eski_fd); puts("unchanged"); return;
        }
        uint32_t en_son = mn - onek;
        while (sonek < en_son) {
            uint32_t n = en_son - sonek < AKB / 2 ? en_son - sonek : AKB / 2, i = n;
            if (lseek(eski_fd, (off_t)(eski_tam - sonek - n), SEEK_SET) < 0
                || lseek(yeni_fd, (off_t)(yeni_tam - sonek - n), SEEK_SET) < 0
                || !oku_hepsi(eski_fd, ak, n) || !oku_hepsi(yeni_fd, ak + AKB / 2, n)) {
                close(yeni_fd); unlink(gyeni); close(eski_fd); son("read error");
            }
            while (i && ak[i - 1] == ak[AKB / 2 + i - 1]) i--;
            sonek += n - i;
            if (i) break;
        }
        eski_boy = eski_tam - onek - sonek;
        yeni_boy = yeni_tam - onek - sonek;
    } else if (!eski_ozet) {
        yeni_boy = yeni_tam;
    } else {
        eski_boy = eski_tam;
    }
    kes_bak(1);

    uint16_t yol_boy = (uint16_t)strlen(rel);
    uint64_t rec_boy = (uint64_t)KAYIT_BAS + yol_boy + eski_boy;
    uint64_t lim = gecmis_limit();
    if (rec_boy + SINIR_BOY > lim) {
        if (yeni_fd >= 0) { close(yeni_fd); unlink(gyeni); }
        if (eski_fd >= 0) close(eski_fd);
        son("change (%lu bytes) is larger than the history limit (%lu bytes), nothing written",
            (unsigned long)rec_boy, (unsigned long)(lim - SINIR_BOY));
    }

    if (pfd<0 && yeni_ozet) ust_klasor_kur(rel);

    Dizi ds; uint32_t ns, bas = 0, son_no = seg_listele(&ds, &ns, op != OP_GERI);
    if (gbozuk && op != OP_GERI) {
        gecmis_ayir(yeni_fd >= 0); ns = 0;
    } else if (!ns && !gbozuk) { son_no = yedek(0); gbozuk = 0; }
    else if (gbozuk && ns && AL(ds, Seg, ns - 1).ilk > son_no) son_no = AL(ds, Seg, ns - 1).ilk;
    if (son_no == UINT32_MAX) son("history numbers exhausted");
    uint32_t no = son_no + 1;
    uint64_t top_boy = rec_boy + SINIR_BOY;
    for (uint32_t i = 0; i < ns; i++) top_boy += AL(ds, Seg, i).boy;
    if (pfd>=0 && yeni_ozet && op!=OP_GERI) {
        uint64_t hedef=lim<65536?lim:65536;
        uint64_t pay=hedef>top_boy?hedef-top_boy:0;
        alan_koru(rec_boy+yeni_tam+4096+sizeof(Damga)+pay+3ULL*(eski_tam>yeni_tam?eski_tam:yeni_tam));
    }
    while (top_boy > lim) { top_boy -= AL(ds, Seg, bas).boy; bas++; }
    int yeni_seg = gbozuk || bas == ns || AL(ds, Seg, ns - 1).boy >= SEG_SINIR;
    uint32_t seg_ilk = yeni_seg ? no : AL(ds, Seg, ns - 1).ilk;
    uint32_t orig_off = yeni_seg ? 0 : AL(ds, Seg, ns - 1).boy;

    Kayit k; unsigned char ham[KAYIT_BAS];
    memset(&k, 0, sizeof k);
    k.no = no; k.zaman = (uint64_t)time(NULL); k.op = op; kim_al(k.kim);
    k.yol_boy = yol_boy; k.onek = onek; k.sonek = sonek; k.eski_boy = eski_boy; k.yeni_boy = yeni_boy;
    k.eski_ozet = eski_ozet; k.yeni_ozet = yeni_ozet;
    kayit_paketle(ham, &k);
    uint32_t crc = crc_ekle(0xFFFFFFFFu, ham, KAYIT_BAS - 4);
    crc = crc_ekle(crc, rel, yol_boy);
    if (eski_boy) {
        if (lseek(eski_fd, (off_t)onek, SEEK_SET) < 0) {
            if (yeni_fd >= 0) { close(yeni_fd); unlink(gyeni); }
            close(eski_fd); son("read error");
        }
        uint32_t kal = eski_boy;
        while (kal) {
            uint32_t n = kal < sizeof ak ? kal : (uint32_t)sizeof ak;
            if (!oku_hepsi(eski_fd, ak, n)) {
                if (yeni_fd >= 0) { close(yeni_fd); unlink(gyeni); }
                close(eski_fd); son("read error");
            }
            crc = crc_ekle(crc, ak, n); kal -= n;
        }
    }
    k.crc = crc ^ 0xFFFFFFFFu;
    le32_yaz(ham + 67, k.crc);

    if (yeni_fd >= 0 && close(yeni_fd)) son("write error: %s", strerror(errno));
    ust_esitle(gdir);
    sinir_yaz(no, seg_ilk, orig_off, orig_off + (uint32_t)rec_boy, bas == ns ? no : AL(ds, Seg, bas).ilk);
    const char *sy = seg_yol(seg_ilk);
    int sfd = yeni_seg ? open(sy, O_WRONLY | O_CREAT | O_EXCL | O_NOFOLLOW, 0600)
                       : open(sy, O_WRONLY | O_NOFOLLOW);
    if (sfd < 0) {
        int e = errno; unlink(gyeni);
        if (unlinkat(gfd, "bekle", 0) == 0) esitle(gfd);
        son("cannot write history: %s", strerror(e));
    }
    int iyi = yeni_seg || lseek(sfd, (off_t)orig_off, SEEK_SET) >= 0;
    uint32_t yazilan = 0, kes_yer = 0;
#ifdef SINAMA
    { const char *ks = getenv("HAFIZA_KES"); if (ks && atoi(ks) == 2) kes_yer = (uint32_t)(rec_boy / 2); }
#endif
    if (iyi) iyi = kayit_yaz_parca(sfd, ham, KAYIT_BAS, &yazilan, kes_yer)
                && kayit_yaz_parca(sfd, rel, yol_boy, &yazilan, kes_yer);
    if (iyi && eski_boy) {
        iyi = lseek(eski_fd, (off_t)onek, SEEK_SET) >= 0;
        uint32_t kal = eski_boy;
        while (iyi && kal) {
            uint32_t n = kal < sizeof ak ? kal : (uint32_t)sizeof ak;
            iyi = oku_hepsi(eski_fd, ak, n) && kayit_yaz_parca(sfd, ak, n, &yazilan, kes_yer);
            kal -= n;
        }
    }
    if (iyi && fsync(sfd)) iyi = 0;
    if (close(sfd)) iyi = 0;
    if (!iyi) {
        int e = errno;
        unlink(gyeni); kurtar();
        son("cannot write history: %s", strerror(e));
    }
    if (eski_fd >= 0) close(eski_fd);
    int kilit = kok_kilitle();
    uint32_t boy; uint64_t h;
    int f = eski_ac(rel, &boy, &h, 0);
    if (f >= 0) close(f);
    if (boy != eski_tam || h != eski_ozet) {
        unlink(gyeni); kurtar(); son("note was changed by another program meanwhile, nothing written");
    }
    sinir_tasi("bekle", "hazir");
    kes_bak(3);
    if (pfd<0) dizin_sil();
    snprintf(gtam, sizeof gtam, "%s/%s", kok, rel);
    if (pfd>=0) paket_ekle(rel,yeni_ozet!=0);
    else if (yeni_ozet) {
        if (rename(gyeni, gtam) < 0) son("cannot update note: %s", strerror(errno));
    } else {
        if (unlink(gtam) < 0) son("cannot delete note: %s", strerror(errno));
    }
    klasor_fsync(rel);
    kes_bak(4);

    sinir_tasi("hazir", "son");
    kes_bak(6);
    for (uint32_t i = 0; i < bas; i++) seg_sil(AL(ds, Seg, i).ilk);
    if (bas) esitle(gfd);
    dizi_kapat(&ds); close(kilit);
    printf("change %u: %s (undo number: %u)\n", (unsigned)no, rel, (unsigned)no);
}

static void yaz_komut(const char *ad) {
    gecmis_ac(0); not_coz(ad, 1, gnot);
    dizi_kapat(&dN); dizi_kapat(&dM); nn = nm = 0; /* Reuse name pages for history. */
    uint32_t eboy = 0, yboy = 0; uint64_t eoz = 0, yoz = 14695981039346656037ULL;
    int ef = eski_ac(gnot, &eboy, &eoz, 0), yf = yeni_ac();
    ak_kopyala(STDIN_FILENO, yf, 0, 1, &yboy, &yoz, 1);
    yoz = fnv_bitir(yoz);
    if (fsync(yf) < 0) { close(yf); unlink(gyeni); if (ef >= 0) close(ef); son("write error: %s", strerror(errno)); }
    degisiklik_bitir(gnot, OP_YAZ, ef, eboy, eoz, yf, yboy, yoz);
}
static void ekle_komut(const char *ad) {
    gecmis_ac(0); not_coz(ad, 0, gnot);
    uint32_t eboy = 0, yboy = 0; uint64_t eoz = 0, yoz = 14695981039346656037ULL;
    int ef = eski_ac(gnot, &eboy, &eoz, 1), yf = yeni_ac();
    if (lseek(ef, 0, SEEK_SET) < 0) { close(yf); unlink(gyeni); close(ef); son("read error"); }
    ak_kopyala(ef, yf, eboy, 0, &yboy, &yoz, 1);
    ak_kopyala(STDIN_FILENO, yf, 0, 1, &yboy, &yoz, 1);
    yoz = fnv_bitir(yoz);
    if (fsync(yf) < 0) { close(yf); unlink(gyeni); close(ef); son("write error: %s", strerror(errno)); }
    degisiklik_bitir(gnot, OP_EKLE, ef, eboy, eoz, yf, yboy, yoz);
}
static void degistir_komut(const char *ad, const char *eski_s, const char *yeni_s) {
    gecmis_ac(0); not_coz(ad, 0, gnot);
    size_t elen = strlen(eski_s), ylen = strlen(yeni_s);
    if (!elen) son("old text cannot be empty");
    uint32_t eboy = 0, yboy = 0, say = 0, yer = 0; uint64_t eoz = 0, yoz = 14695981039346656037ULL;
    int ef = eski_ac(gnot, &eboy, &eoz, 1);
    if (elen > eboy) { close(ef); son("old text occurs 0 times, must occur exactly once"); }
    Dizi pi; dizi_ac(&pi, 4, (uint32_t)elen);
    for (uint32_t i = 1, j = 0; i < (uint32_t)elen; i++) {
        while (j && (unsigned char)eski_s[i] != (unsigned char)eski_s[j]) j = AL(pi, uint32_t, j - 1);
        if ((unsigned char)eski_s[i] == (unsigned char)eski_s[j]) j++;
        AL(pi, uint32_t, i) = j;
    }
    if (lseek(ef, 0, SEEK_SET) < 0) { dizi_kapat(&pi); close(ef); son("read error"); }
    uint32_t j = 0, pos = 0;
    for (;;) {
        ssize_t r = read(ef, ak, sizeof ak);
        if (r < 0) { if (errno == EINTR) continue; dizi_kapat(&pi); close(ef); son("read error"); }
        if (!r) break;
        for (ssize_t q = 0; q < r; q++, pos++) {
            while (j && ak[q] != (unsigned char)eski_s[j]) j = AL(pi, uint32_t, j - 1);
            if (ak[q] == (unsigned char)eski_s[j]) j++;
            if (j == (uint32_t)elen) { say++; yer = pos + 1 - (uint32_t)elen; j = AL(pi, uint32_t, j - 1); }
        }
    }
    dizi_kapat(&pi);
    if (say != 1) { close(ef); son("old text occurs %u times, must occur exactly once", (unsigned)say); }
    if ((uint64_t)eboy - elen + ylen > MAX_NOT) { close(ef); son("note is larger than 1 MB"); }
    int yf = yeni_ac();
    if (lseek(ef, 0, SEEK_SET) < 0) { close(yf); unlink(gyeni); close(ef); son("read error"); }
    ak_kopyala(ef, yf, yer, 0, &yboy, &yoz, 1);
    if (ylen) {
        if (!yaz_hepsi(yf, yeni_s, ylen)) { close(yf); unlink(gyeni); close(ef); son("write error"); }
        yoz = fnv_ekle(yoz, yeni_s, ylen); yboy += (uint32_t)ylen;
    }
    if (lseek(ef, (off_t)(yer + (uint32_t)elen), SEEK_SET) < 0) { close(yf); unlink(gyeni); close(ef); son("read error"); }
    ak_kopyala(ef, yf, eboy - yer - (uint32_t)elen, 0, &yboy, &yoz, 1);
    yoz = fnv_bitir(yoz);
    if (fsync(yf) < 0) { close(yf); unlink(gyeni); close(ef); son("write error: %s", strerror(errno)); }
    degisiklik_bitir(gnot, OP_DEG, ef, eboy, eoz, yf, yboy, yoz);
}
/* Send spaced text on standard input as old text, a zero byte and new text. */
static void degistir_girdi(const char *ad) {
    enum { SINIR = 4096 };
    char *b=mmap(NULL,SINIR,PROT_READ|PROT_WRITE,MAP_PRIVATE|MAP_ANONYMOUS,-1,0);
    if (b==MAP_FAILED) son("out of memory");
    size_t n=0; ssize_t r=0;
    while (n<SINIR && ((r=read(0,b+n,SINIR-n))>0 || (r<0 && errno==EINTR))) if (r>0) n+=(size_t)r;
    if (r<0) son("read error");
    if (n==SINIR) son("old and new text together exceed 4 KB");
    char *y=memchr(b,0,n);
    if (!y || memchr(y+1,0,n-(size_t)(y+1-b))) son("cannot separate old and new text");
    degistir_komut(ad,b,y+1);
}
#ifdef LUA_KART
#include "lua_kart.c"
#endif
#include "kaydet.c"
static void sil_komut(const char *ad) {
    gecmis_ac(0); not_coz(ad, 0, gnot);
    uint32_t eboy = 0; uint64_t eoz = 0;
    int ef = eski_ac(gnot, &eboy, &eoz, 1);
    degisiklik_bitir(gnot, OP_SIL, ef, eboy, eoz, -1, 0, 0);
}

static int gecmis_esles(const char *yol, int kip, const char *tam, const char *sade_h) {
    char a[YOL];
    if (!kip) return 1;
    if (kip == 1) return !strcmp(yol, tam);
    sade(yol, a, sizeof a);
    size_t u = strlen(a); if (u > 3 && !strcmp(a + u - 3, ".md")) a[u - 3] = 0;
    if (!strcmp(a, sade_h)) return 1;
    return kip == 3 && !strcmp(govde(a), sade_h);
}
static void gecmis_komut(const char *arg) {
    gecmis_ac(1);
    Dizi ds; uint32_t ns = 0, hedef = 0;
    seg_listele(&ds, &ns, access(gdir, W_OK) == 0);
    if (gbozuk) fprintf(stderr, "hafiza: warning: damaged history record\n");
    if (arg && sayi_mi(arg, &hedef)) {
        if (!hedef) { dizi_kapat(&ds); son("change %s is not in the history", arg); }
        for (uint32_t i = ns; i--; ) {
            Seg *sg = YER(ds, Seg, i);
            if (sg->ilk > hedef) continue;
            int f = open(seg_yol(sg->ilk), O_RDONLY | O_NOFOLLOW);
            if (f < 0) son("cannot read history segment");
            uint32_t yer = 0; Kayit k;
            while (kayit_bul(f, sg->boy, &yer, &k)) {
                if (k.no == hedef) {
                    if (lseek(f, (off_t)(yer + KAYIT_BAS + k.yol_boy), SEEK_SET) < 0) { close(f); dizi_kapat(&ds); son("read error"); }
                    uint32_t kal = k.eski_boy;
                    while (kal) {
                        uint32_t n = kal < sizeof ak ? kal : (uint32_t)sizeof ak;
                        if (!oku_hepsi(f, ak, n)) { close(f); dizi_kapat(&ds); son("read error"); }
                        fwrite(ak, 1, n, stdout); kal -= n;
                    }
                    close(f); dizi_kapat(&ds); return;
                }
                yer += (uint32_t)KAYIT_BAS + k.yol_boy + k.eski_boy;
            }
            close(f);
        }
        dizi_kapat(&ds); son("change %u is not in the history", (unsigned)hedef);
    }

    char tam_h[YOL], sade_h[YOL], q[YOL];
    int kip = 0;
    if (arg) {
        size_t u = strlen(arg);
        if (!u || u >= YOL - 16) { dizi_kapat(&ds); son("invalid note name: %s", arg); }
        listele();
        if (strchr(arg, '/') || md_mi(arg)) {
            if (md_mi(arg)) snprintf(q, sizeof q, "%s", arg);
            else snprintf(q, sizeof q, "%s.md", arg);
            int bul = -1;
            for (uint32_t i = 0; i < nn; i++) if (!strcmp(M(i), q)) { bul = (int)i; break; }
            if (bul >= 0) { snprintf(tam_h, sizeof tam_h, "%s", M(N((uint32_t)bul)->yol)); kip = 1; }
            else {
                sade(q, sade_h, sizeof sade_h);
                size_t su = strlen(sade_h); if (su > 3 && !strcmp(sade_h + su - 3, ".md")) sade_h[su - 3] = 0;
                kip = 2;
            }
        } else {
            if (md_mi(arg)) { memcpy(q, arg, u - 3); q[u - 3] = 0; }
            else snprintf(q, sizeof q, "%s", arg);
            int idx = bag_bul(q);
            if (idx >= 0) { snprintf(tam_h, sizeof tam_h, "%s", M(N((uint32_t)idx)->yol)); kip = 1; }
            else { sade(q, sade_h, sizeof sade_h); kip = 3; }
        }
    }

    Dizi sr; dizi_hazirla(&sr, sizeof(uint32_t));
    int kalan = 30, yaz = 0;
    for (uint32_t i = ns; i-- && kalan; ) {
        Seg *sg = YER(ds, Seg, i);
        int f = open(seg_yol(sg->ilk), O_RDONLY | O_NOFOLLOW);
        if (f < 0) son("cannot read history segment");
        uint32_t m = 0, yer = 0; Kayit k;
        while (kayit_bul(f, sg->boy, &yer, &k)) {
            if (gecmis_esles(gkyol, kip, tam_h, sade_h)) {
                dizi_buyut(&sr, m + 1); AL(sr, uint32_t, m++) = yer;
            }
            yer += (uint32_t)KAYIT_BAS + k.yol_boy + k.eski_boy;
        }
        for (uint32_t j = m; j-- && kalan; ) {
            if (!kayit_oku(f, sg->boy, AL(sr, uint32_t, j), &k, gkyol)) son("damaged history record");
            time_t tt = (time_t)k.zaman; struct tm *tm = tt < 0 || (uint64_t)tt != k.zaman ? NULL : localtime(&tt);
            printf("%u\t", (unsigned)k.no);
            if (tm && tm->tm_year >= -1900 && tm->tm_year <= 8099) printf("%04d-%02d-%02d %02d:%02d:%02d", tm->tm_year + 1900, tm->tm_mon + 1, tm->tm_mday, tm->tm_hour, tm->tm_min, tm->tm_sec);
            else fputs("0000-00-00 00:00:00", stdout);
            printf("\t%s\t%s\t%s\t-%u +%u\n", k.kim, OP_AD[k.op], gkyol, (unsigned)k.eski_boy, (unsigned)k.yeni_boy);
            kalan--; yaz++;
        }
        close(f);
    }
    dizi_kapat(&sr); dizi_kapat(&ds);
    if (!yaz) puts("history is empty");
}

static void geri_komut(const char *arg) {
    gecmis_ac(0);
    uint32_t hedef = 0;
    if (arg) {
        if (!sayi_mi(arg, &hedef) || !hedef) son("invalid change number: %s", arg);
    }
    Dizi ds, zincir; uint32_t ns = 0, nz = 0;
    uint32_t son_no = seg_listele(&ds, &ns, 0);
    dizi_hazirla(&zincir, sizeof(KayitYer));
    if (!hedef) {
        int bul = 0; KayitYer son_ky = {0, 0, 0};
        for (uint32_t i = ns; i-- && !bul; ) {
            Seg *sg = YER(ds, Seg, i);
            int f = open(seg_yol(sg->ilk), O_RDONLY | O_NOFOLLOW);
            if (f < 0) son("cannot read history segment");
            uint32_t yer = 0; Kayit k;
            while (kayit_bul(f, sg->boy, &yer, &k)) {
                bul = 1; son_ky = (KayitYer){ sg->ilk, yer, k.no };
                snprintf(gnot, sizeof gnot, "%s", gkyol);
                yer += (uint32_t)KAYIT_BAS + k.yol_boy + k.eski_boy;
            }
            close(f);
        }
        if (gbozuk && (!bul || son_ky.no != son_no)) son("cannot undo damaged history record");
        if (!bul) { dizi_kapat(&ds); dizi_kapat(&zincir); son("nothing to undo"); }
        dizi_buyut(&zincir, 1); *YER(zincir, KayitYer, nz++) = son_ky;
    } else {
        int bul = 0;
        for (uint32_t i = 0; i < ns; i++) {
            Seg *sg = YER(ds, Seg, i);
            int f = open(seg_yol(sg->ilk), O_RDONLY | O_NOFOLLOW);
            if (f < 0) son("cannot read history segment");
            uint32_t yer = 0; Kayit k;
            while (kayit_bul(f, sg->boy, &yer, &k)) {
                if (!bul && k.no == hedef) {
                    bul = 1; snprintf(gnot, sizeof gnot, "%s", gkyol);
                    dizi_buyut(&zincir, nz + 1); *YER(zincir, KayitYer, nz++) = (KayitYer){ sg->ilk, yer, k.no };
                } else if (bul && !strcmp(gkyol, gnot)) {
                    dizi_buyut(&zincir, nz + 1); *YER(zincir, KayitYer, nz++) = (KayitYer){ sg->ilk, yer, k.no };
                }
                yer += (uint32_t)KAYIT_BAS + k.yol_boy + k.eski_boy;
            }
            close(f);
        }
        if (!bul && gbozuk) son("cannot undo damaged history record");
        if (!bul) { dizi_kapat(&ds); dizi_kapat(&zincir); son("change %u is not in the history", (unsigned)hedef); }
    }
    dizi_kapat(&ds);

    if (!yol_denetle(gnot)) { dizi_kapat(&zincir); son("invalid note path: %s", gnot); }
    unlink(ga); unlink(gb);

    uint32_t eboy = 0; uint64_t eoz = 0;
    int ef = eski_ac(gnot, &eboy, &eoz, 0);
    const char *cur_yol = eoz ? gtam : NULL;
    uint64_t h = eoz; uint32_t boy = eboy;
    int var = eoz != 0, hangi = 0;

    for (uint32_t idx = nz; idx--; ) {
        KayitYer *ky = YER(zincir, KayitYer, idx);
        struct stat st;
        int sf = open(seg_yol(ky->seg_ilk), O_RDONLY | O_NOFOLLOW);
        if (sf < 0 || fstat(sf, &st) < 0) {
            if (sf >= 0) close(sf);
            unlink(ga); unlink(gb); if (ef >= 0) close(ef); dizi_kapat(&zincir);
            son("cannot read history segment");
        }
        uint32_t sboy = seg_boy(&st);
        Kayit k;
        if (!kayit_oku(sf, sboy, ky->yer, &k, gkyol) || k.no != ky->no || strcmp(gkyol, gnot)) {
            close(sf); unlink(ga); unlink(gb); if (ef >= 0) close(ef); dizi_kapat(&zincir);
            son("damaged history record");
        }
        if (k.yeni_ozet == h) {
            if (!k.eski_ozet) {
                var = 0; boy = 0; h = 0; cur_yol = NULL;
            } else {
                if ((uint64_t)k.onek + k.yeni_boy + k.sonek != boy || var != (k.yeni_ozet != 0)) {
                    close(sf); unlink(ga); unlink(gb); if (ef >= 0) close(ef); dizi_kapat(&zincir);
                    son(gbozuk ? "cannot undo damaged history record" : "note was changed by another program meanwhile, not undone");
                }
                const char *hedef_f = hangi ? gb : ga; hangi ^= 1;
                unlink(hedef_f);
                int nf = open(hedef_f, O_WRONLY | O_CREAT | O_EXCL | O_NOFOLLOW, 0600);
                if (nf < 0) { close(sf); unlink(ga); unlink(gb); if (ef >= 0) close(ef); dizi_kapat(&zincir); son("cannot open temporary file"); }
                int cf = -1;
                if (k.onek || k.sonek) {
                    cf = pfd>=0 && cur_yol==gtam ? dup(ef) : open(cur_yol, O_RDONLY | O_NOFOLLOW);
                    if (cf>=0 && lseek(cf,0,SEEK_SET)<0) son("cannot read intermediate file");
                    if (cf < 0) { close(nf); close(sf); unlink(ga); unlink(gb); if (ef >= 0) close(ef); dizi_kapat(&zincir); son("cannot open intermediate file"); }
                }
                uint32_t nboy = 0; uint64_t nh = 14695981039346656037ULL;
                if (k.onek) ak_kopyala(cf, nf, k.onek, 0, &nboy, &nh, 2);
                if (k.eski_boy) {
                    if (lseek(sf, (off_t)(ky->yer + KAYIT_BAS + k.yol_boy), SEEK_SET) < 0) {
                        if (cf >= 0) close(cf);
                        close(nf); close(sf); unlink(ga); unlink(gb); if (ef >= 0) close(ef); dizi_kapat(&zincir); son("read error");
                    }
                    ak_kopyala(sf, nf, k.eski_boy, 0, &nboy, &nh, 2);
                }
                if (k.sonek) {
                    if (lseek(cf, (off_t)(boy - k.sonek), SEEK_SET) < 0) {
                        close(cf); close(nf); close(sf); unlink(ga); unlink(gb); if (ef >= 0) close(ef); dizi_kapat(&zincir); son("read error");
                    }
                    ak_kopyala(cf, nf, k.sonek, 0, &nboy, &nh, 2);
                }
                if (cf >= 0) close(cf);
                close(nf);
                nh = fnv_bitir(nh);
                if (nh != k.eski_ozet || nboy != k.onek + k.eski_boy + k.sonek) {
                    close(sf); unlink(ga); unlink(gb); if (ef >= 0) close(ef); dizi_kapat(&zincir);
                    son("undo verification failed, no changes made");
                }
                cur_yol = hedef_f; var = 1; boy = nboy; h = nh;
            }
        } else {
            close(sf); unlink(ga); unlink(gb); if (ef >= 0) close(ef); dizi_kapat(&zincir);
            son(gbozuk ? "cannot undo damaged history record" : "note was changed by another program meanwhile, not undone");
        }
        close(sf);
    }
    dizi_kapat(&zincir);

    if (!var) {
        unlink(ga); unlink(gb);
        degisiklik_bitir(gnot, OP_GERI, ef, eboy, eoz, -1, 0, 0);
        return;
    }
    int cf = pfd>=0 && cur_yol==gtam ? dup(ef) : open(cur_yol, O_RDONLY | O_NOFOLLOW);
                    if (cf>=0 && lseek(cf,0,SEEK_SET)<0) son("cannot read intermediate file");
    if (cf < 0) { unlink(ga); unlink(gb); if (ef >= 0) close(ef); son("cannot open intermediate file"); }
    int yf = yeni_ac();
    uint32_t yboy = 0; uint64_t yoz = 14695981039346656037ULL;
    ak_kopyala(cf, yf, boy, 0, &yboy, &yoz, 3);
    close(cf); unlink(ga); unlink(gb);
    yoz = fnv_bitir(yoz);
    if (yoz != h) { unlink(gyeni); son("undo verification failed, no changes made"); }
    if (fsync(yf) < 0) { close(yf); unlink(gyeni); if (ef >= 0) close(ef); son("write error: %s", strerror(errno)); }
    degisiklik_bitir(gnot, OP_GERI, ef, eboy, eoz, yf, yboy, yoz);
}

static void yardim(void) {
    fputs("hafiza [-d FOLDER] COMMAND\n  paketle | ac | temizle  pack, unpack or compact notes\n  skala               show scoring scale\n  ara WORD...         search chunks\n  bul [KEY=VALUE ...] [WORD ...]  find cards or list keys\n  oku NOTE [N|hepsi]  list or read chunks\n"
          "  komsular NOTE       linked and nearby notes\n  oner [NOTE]         suggest links\n  noktalar | cizgiler map points or edges\n  ciz > graph.svg     render the graph\n"
          "  kesfet [NOTE]       show conflicts, conclusions and questions\n"
          "  bosluklar [NOTE]    rank unlinked pairs with shared neighbors\n"
          "  dizin [gerekirse]   rebuild index and map (gerekirse only if changed)\n  durum               show status\n"
          "  kaydet NOTE         card, values, links, score and text from short lines\n  yaz NOTE            write from stdin\n  ekle NOTE           append from stdin\n"
          "  degistir NOTE A B   replace a single occurrence of A with B\n  sil NOTE            delete note\n"
          "  gecmis [NOTE|N]     show history or earlier text\n  geri [N]            undo a change\n"
          "Folder from -d, HAFIZA_DIR or /notlar. Index from HAFIZA_DIZIN or FOLDER/.hafiza\n"
          "History in FOLDER/.gecmis, limit HAFIZA_GECMIS (KB, default 256), author HAFIZA_KIM\n", stderr);
    exit(2);
}
int main(int c, char **v) {
    static char k[32];
#ifdef KART
    memset(RTC, 0, sizeof *RTC);
#else
    static char cikis[1024];
#endif
    const char *d = getenv("HAFIZA_DIR"), *z = getenv("HAFIZA_DIZIN"); int i = 1;
    setvbuf(stdout, cikis, _IOFBF, sizeof cikis);
    if (c > 2 && !strcmp(v[1], "-d")) { d = v[2]; i = 3; }
    if (i >= c) yardim();
    sade(v[i++], k, sizeof k); snprintf(kok, sizeof kok, "%s", d && *d ? d : "/notlar");
    if (z && *z) snprintf(dizin_yol, sizeof dizin_yol, "%s", z); else snprintf(dizin_yol, sizeof dizin_yol, "%s/.hafiza", kok);
    int ek = c - i, sk = !strcmp(k, "skala"), ar = !strcmp(k, "ara"), ok = !strcmp(k, "oku"), ko = !strcmp(k, "komsular"), on = !strcmp(k, "oner"),
        no = !strcmp(k, "noktalar"), ci = !strcmp(k, "cizgiler"), re = !strcmp(k, "ciz"), di = !strcmp(k, "dizin"), du = !strcmp(k, "durum"),
        yz = !strcmp(k, "yaz"), el = !strcmp(k, "ekle"), dg = !strcmp(k, "degistir"), sl = !strcmp(k, "sil"),
        gc = !strcmp(k, "gecmis"), gr = !strcmp(k, "geri"), ke = !strcmp(k, "kesfet"), bo = !strcmp(k, "bosluklar"),
        bu = !strcmp(k,"bul"), kd = !strcmp(k, "kaydet") || !strcmp(k, "save");
    int tur=!strcmp(k,"paketle")?1:!strcmp(k,"ac")?2:!strcmp(k,"temizle")?3:0;
    if ((tur && ek) || !(tur || sk || ar || ok || ko || on || no || ci || re || di || du || yz || el || dg || sl || gc || gr || ke || bo || kd || bu)
        || (sk && ek) || ((ar || ok) && !ek) || ((ko || yz || el || sl || kd) && ek != 1) || (dg && ek != 3 && ek != 1) || ((gc || gr || ke || bo) && ek > 1)) yardim();
    sade(dizin_yol, yolb, sizeof yolb);
    if (!sk && ((d && strlen(d) >= sizeof kok) || (z && strlen(z) >= sizeof dizin_yol)
        || md_mi(yolb) || strstr(yolb, ".gecmis/") || strstr(yolb, ".gecmis-bozuk/"))) son("invalid path");
    if (!sk && (strlen(kok)>=YOL || strstr(dizin_yol,"/.not16"))) son("invalid path");
    tam_kontrol=di || tur;
    if (!sk) ana_kilit=kok_kilitle();
    if (!sk) {
        snprintf(yolb,sizeof yolb,"%s.yeni",dizin_yol); unlink(yolb);
        unlink(tam_yol(".not16.yeni"));
        unlink(tam_yol(".not16.eski"));
        int f=open(tam_yol(".gecmis"),O_RDONLY|O_DIRECTORY|O_NOFOLLOW);
        if (f>=0) {
            unlinkat(f,"yeni",0); unlinkat(f,"a",0); unlinkat(f,"b",0); close(f);
        }
    }
    oneriliyor=on;
    pencereli=bu || ar || ok || du;
    if (tur) aktarim(tur);
    else if (!sk) {
        parcali=1;
        paket_ac(yz || el || dg || sl || gr || kd || !access(tam_yol(".gecmis/hazir"),F_OK));
        if (pfd>=0 && pencereli) pencere=ac(SAYFA);   /* unused without a pack */
        if (!access(isaret,F_OK) && (yz || el || dg || sl || gr || di || kd))
            son("repeat the same command to resume migration");
    }
    if (sl && pfd>=0) {
        struct statvfs v;
        if (!statvfs(kok,&v) && (uint64_t)v.f_bavail*v.f_frsize<49152) dizin_sil();
    }
    if (tur) {
        if (tur==1) { listele(); kur(1,0); }
    }
    else if (sk) fputs(SKALA, stdout);
    else if (yz) yaz_komut(v[i]);
    else if (el) ekle_komut(v[i]);
    else if (kd) kaydet_komut(v[i]);
    else if (dg && ek == 1) degistir_girdi(v[i]);
    else if (dg) degistir_komut(v[i], v[i + 1], v[i + 2]);
    else if (sl) sil_komut(v[i]);
    else if (gc) gecmis_komut(ek ? v[i] : NULL);
    else if (gr) geri_komut(ek ? v[i] : NULL);
    else {
        int kilit = kok_kilitle();
        int ozet_var=0;
        if (di && ek && !strcmp(v[i],"gerekirse")) {      /* while idle, skip writes if the map is current */
            int f=open(dizin_yol,O_RDONLY|O_NOFOLLOW); Bas b;
            ozet_var=pfd<0 || (bas_oku(f,&b) && b.son==son_konum() && b.guncel==b.son);
            if (f>=0) close(f);
            if (ozet_var) di=0;
        }
        if (du && pfd>=0) {

            int f=open(dizin_yol,O_RDONLY|O_NOFOLLOW); Bas b;
            if (bas_oku(f,&b) && ozet_gecerli(b.guncel)) {
                gor=b.toplam; np=b.parca; toplam_bag=b.gbag; bayt=b.metin;
                ozet_var=1;
            }
            if (f>=0) close(f);
        }
        if (!ozet_var) {
            listele();
            if (du) { kapat(pencere,SAYFA); pencere=NULL; }
            if (!bu && !ar && !ok) kur(di,!(du||di));
        }
        if (ko || no || re) {
            int f=open(dizin_yol,O_RDONLY|O_NOFOLLOW); Bas b;
            if (bas_oku(f,&b)) konum_oku(f,b,0);
            if (f>=0) close(f);
        }
        if (bu) bul(ek,v+i); else if (ar) ara(ek, v + i);
        else if (ok) {
            oku(v[i], ek > 1 ? v[i + 1] : NULL);
#ifdef LUA_KART
            lk_goster((uint32_t)not_bul(v[i]));
#endif
        }
        else if (ko) komsular(v[i]);
        else if (on) oner(ek ? v[i] : NULL);
        else if (no) noktalar();
        else if (ke) {
#ifdef LUA_KART
            lk_kosullar();
#endif
            kesfet(ek ? v[i] : NULL);
#ifdef LUA_KART
            lk_kesfet(ek ? (uint32_t)not_bul(v[i]) : nn);
#endif
        }
        else if (bo) bosluklar(ek ? v[i] : NULL);
        else if (ci) cizgiler();
        else if (re) ciz();
        else if (du||di) bildirim();
        close(kilit);
    }
    if (pfd>=0 && (yz||el||dg||gr||sl||kd) && !strcmp(v[0],"hizli")) {
        /* The edit is durable. A zero byte tells the caller to answer now. The rest only refreshes the index and may be killed. */
        putchar(0); fflush(stdout); close(1); close(2);
    }
    if (pfd>=0 && (yz||el||dg||gr||kd)) ek_yaz(gnot);
    if (pfd>=0 && (yz||el||dg||gr||sl||kd)) guncelle(gnot);
    if (pfd>=0) close(pfd);
    if (gfd >= 0) close(gfd);
    if (ana_kilit>=0) close(ana_kilit);
    if (dizin_fd >= 0) close(dizin_fd);
    if (getenv("HAFIZA_OLC")) fprintf(stderr, "memory: peak %lu bytes\nlargest block: %lu bytes\n", (unsigned long)tepe, (unsigned long)enbuyuk);
    dizi_kapat(&konum); kapat(pencere,SAYFA); dizi_kapat(&kaynaklar); yol_kapat(); dizi_kapat(&dN); dizi_kapat(&dM); dizi_kapat(&dB);
    return fflush(stdout) || ferror(stdout);
}
