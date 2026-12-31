/* SPDX-License-Identifier: Apache-2.0 */
/* Merge overlapping lines once. Never follow references during a search. */
typedef struct { char s[33]; uint16_t grup; } Soz;
static Dizi soz;
#define SOZ(i) AL(soz,Soz,i)
static int nsoz;
static uint32_t soz_ilk; /* First bytes in use. Both match kinds need an equal first byte. */
#define SOZ_BIT(c) (1u<<((c)&31))
static int kavram(const char *s,int ek) {
    int r=0;
    if (!(soz_ilk&SOZ_BIT(*s))) return 0;
    for (int i=0;i<nsoz;i++) {
        if (!strcmp(s,SOZ(i).s)) return SOZ(i).grup;
        if (ek && !r && uyum(s,strlen(s),SOZ(i).s,strlen(SOZ(i).s))) r=SOZ(i).grup;
    }
    return r;
}
static void sozluk(void) {
    uint32_t i=0;
    while (i<nn && strcmp(M(i|AD),"kavramlar")) i++;
    Oku o; if (i==nn || !oku_ac(&o,N(i))) return;
    dizi_hazirla(&soz,sizeof(Soz));
    while (satir_al(&o)) {
        char *l=(char*)satir,*p=strchr(l,'=');
        if (!p || strchr(p+1,'=')) continue;
        *p++=0; int g=0;
        while (l) {
            char *q=g?strchr(l,','):NULL,b[34];
            if (q) *q++=0;
            l+=strspn(l," \t"); l[strcspn(l," \t\r\n")]=0;
            sade(l,b,sizeof b);
            if (*b && strlen(b)<=32) {
                int h=kavram(b,0);
                if (!g) g=h?h:nsoz+1;
                if (!h) {
                    dizi_buyut(&soz,nsoz+1);
                    strcpy(SOZ(nsoz).s,b); SOZ(nsoz).grup=g; nsoz++; soz_ilk|=SOZ_BIT(*b);
                } else if (h && h!=g) {
                    for (int j=0;j<nsoz;j++) if (SOZ(j).grup==h) SOZ(j).grup=g;
                }
            }
            if (!g) break;
            l=p?p:q; p=NULL;
        }
    }
    if (o.f!=yol_fd) close(o.f);
}
static void soz_birak(void) {
    dizi_kapat(&soz); nsoz=0; soz_ilk=0;
}
static int esles(const char *a,int m,const char *b,int n) {
    int r=uyum(a,m,b,n);
    if (r || !nsoz) return r;
    int g=kavram(b,1); /* The text word is usually no alias, so look it up first. */
    return g && g==kavram(a,1);
}
/* Read only the leading card, without evaluating Lua. */
static int ku_sayi_gecerli(const char *);
static int ku_ad_gecerli(const char *,size_t);
static int etiket(const char *s) {
    if (!*s || strlen(s)>24 || (*s>='0' && *s<='9')) return 0;
    for (;*s;s++) {
        if ((*s>='a' && *s<='z') || *s=='_' || (*s>='0' && *s<='9')) continue;
        if ((unsigned char)*s<192 || !s[1] || !strstr("çğıöşü",(char[3]){*s,s[1],0})) return 0;
        s++;
    }
    return 1;
}
typedef struct { char ad[33],v[25]; } Deger;
typedef struct { char s[161]; int n; Deger d[24]; } Kart;
static int kart_oku(uint32_t i,Kart *k) {
    Oku o; char *l=(char*)satir; int ok=0;
    k->n=0; *k->s=0;
    if (!oku_ac(&o,N(i))) return 0;
    if (!satir_al(&o)) goto sonu;
    if (ust_mu()) {
        while (satir_al(&o) && !ust_mu()) if (!strncmp(l,"type: dashboard",15)) goto sonu;
        if (!satir_al(&o)) goto sonu;
    }
    while (l[strspn(l," \n")]==0) if (!satir_al(&o)) goto sonu;
    if (strcmp(l+strspn(l," "),"```lua dugerior\n") || !satir_al(&o) || strcmp(l,"return {\n")) goto sonu;
    while (satir_al(&o)) {
        if (!strcmp(l,"}\n")) { ok=*k->s && satir_al(&o) && !strncmp(l,"```",3); break; }
        char *a=l+strspn(l," "),*q=strchr(a,'=');
        if (!q) continue;
        char *v=q+1; while (q>a && q[-1]==' ') q--; *q=0;
        v+=strspn(v," "); q=v+strlen(v);
        while (q>v && strchr(", \r\n",q[-1])) *--q=0;
        if (q-v>=2 && *v=='"' && q[-1]=='"') {
            v++; *--q=0;
            if (!strcmp(a,"summary")) { if (q-v<=160) strcpy(k->s,v); continue; }
            if (!etiket(v)) continue;
        } else if (!ku_sayi_gecerli(v)) continue;
        if (k->n<24 && ku_ad_gecerli(a,strlen(a))) {
            strcpy(k->d[k->n].ad,a); strcpy(k->d[k->n++].v,v);
        }
    }
sonu:
    if (o.f!=yol_fd) close(o.f);
    return ok;
}
static int ortak_soz(const char *a,const char *b) {
    const unsigned char *p=(const unsigned char*)a,*e=p+strcspn(a,"\n"); char x[32],y[32]; int m,n;
    while ((m=kelime(&p,e,x))) {
        const unsigned char *q=(const unsigned char*)b,*z=q+strlen(b);
        while ((n=kelime(&q,z,y))) if (esles(x,m,y,n)) return 1;
    }
    return 0;
}
static void kart_yaz(Kart *k,const char *iyi) {
    char b[224]; size_t n=strlen(strcpy(b,k->s));
    for (int j=0;j<k->n && n<sizeof b;j++)
        n+=snprintf(b+n,sizeof b-n,"%s%s=%s",j?" ":" | ",k->d[j].ad,k->d[j].v);
    satir_yaz(b,215);
    if (!iyi || ortak_soz(iyi,k->s)) return;
    for (int j=0;j<k->n;j++) if (ortak_soz(iyi,k->d[j].ad) || ortak_soz(iyi,k->d[j].v)) return;
    printf("  "); satir_yaz(iyi,115);
}
/* The save format allows nine whole and six fractional digits. */
static int64_t milyon(const char *v) {
    int neg=*v=='-', scale=1000000; int64_t x=0;
    if (neg) v++;
    while (*v && *v!='.') x=x*10+*v++-'0';
    x*=scale;
    if (*v) while (*++v) { scale/=10; x+=(*v-'0')*scale; }
    return neg?-x:x;
}
static int karsilastir(const char *a,const char *b) {
    int x=ku_sayi_gecerli(a),y=ku_sayi_gecerli(b);
    if (x!=y) return y-x;
    if (!x) return strcmp(a,b);
    int64_t d=milyon(a)-milyon(b);
    return (d>0)-(d<0);
}
typedef struct { char ad[33],az[25],cok[25]; uint32_t n; } Aralik;
/* Repeat only when the distinct keys fill a page. */
static void anahtarlar(void) {
    Aralik *r=ac(BLOK); char sonad[33]=""; int devam;
    do {
        int n=0; devam=0;
        for (uint32_t i=0;i<nn;i++) {
            Kart k; if (!kart_oku(i,&k)) continue;
            for (int j=0;j<k.n;j++) {
                char *a=k.d[j].ad,*v=k.d[j].v; int h=0;
                if (strcmp(a,sonad)<=0) continue;
                while (h<n && strcmp(r[h].ad,a)<0) h++;
                if (h==n || strcmp(r[h].ad,a)) {
                    if (n==(int)(BLOK/sizeof *r)) { devam=1; if (h==n) continue; n--; }
                    memmove(r+h+1,r+h,(n-h)*sizeof *r); n++;
                    strcpy(r[h].ad,a); strcpy(r[h].az,v); strcpy(r[h].cok,v); r[h].n=0;
                }
                if (karsilastir(v,r[h].az)<0) strcpy(r[h].az,v);
                if (karsilastir(v,r[h].cok)>0) strcpy(r[h].cok,v);
                r[h].n++;
            }
        }
        for (int j=0;j<n;j++) printf("%s %u notes min=%s max=%s\n",r[j].ad,r[j].n,r[j].az,r[j].cok);
        if (n) strcpy(sonad,r[n-1].ad);
    } while (devam);
    kapat(r,BLOK);
}
static void bul(int c,char **v) {
    struct { char *ad,*v; int maske; } t[13];
    static const char *const op[]={"<","=","<=",">","!=",">="};
    int n=0,top=0,var=0; uint32_t ilk[11];
    ikinci=1;
    if (!c) { anahtarlar(); return; }
    sozluk();
    for (;n<c;n++) {
        char *a=v[n],*p=strpbrk(a,"<>=!");
        if (!p) break;
        int u=1+(p[1]=='='),j=0; char *d=p+u;
        while (j<6 && (strlen(op[j])!=(size_t)u || strncmp(op[j],p,u))) j++;
        if (n>=13 || j==6 || !ku_ad_gecerli(a,p-a) || !(ku_sayi_gecerli(d) || ((j==1 || j==4) && etiket(d)))) son("bad condition: %s",a);
        *p=0; t[n].ad=a; t[n].v=d; t[n].maske=j+1;
    }
    if (!n) son("expected key=value");
    for (int j=n;j<c;j++) if (!*v[j] || strpbrk(v[j],"<>=!")) son("bad word: %s",v[j]);
    for (uint32_t i=0;i<nn;i++) {
        Kart k; if (!kart_oku(i,&k)) continue;
        int j,ok=1;
        for (j=0;j<n;j++) {
            int h=0; while (h<k.n && strcmp(k.d[h].ad,t[j].ad)) h++;
            if (h==k.n) break;
            char *d=k.d[h].v;
            int r=karsilastir(d,t[j].v);
            if (r && nsoz && !ku_sayi_gecerli(d)) {
                char a[33],b[33]; sade(d,a,sizeof a); sade(t[j].v,b,sizeof b);
                int g=kavram(a,1); if (g && g==kavram(b,1)) r=0;
            }
            if (ku_sayi_gecerli(d)!=ku_sayi_gecerli(t[j].v) || !(t[j].maske & (r<0?1:r?4:2))) ok=0;
        }
        if (j<n) continue;
        var++;
        for (;j<c;j++) if (!ortak_soz(v[j],k.s) && !ortak_soz(v[j],M(i|AD))) ok=0;
        if (ok) { if (top<11) ilk[top]=i; top++; }
    }
    soz_birak();
    printf("%d matches, %d notes with keys\n",top,var);
    for (int j=0;j<top && j<11;j++) {
        Kart k; if (!kart_oku(ilk[j],&k)) continue;
        printf("%s",M(ilk[j]|AD));
        for (int h=0;h<k.n;h++) for (int a=0;a<n;a++) if (!strcmp(k.d[h].ad,t[a].ad)) {
            printf(" %s=%s",k.d[h].ad,k.d[h].v); break;
        }
        printf(" | %s\n",k.s);
    }
}
static void kok_ad(char *b,const char *a) {
    sade(a,b,33); int n=0;
    for (int i=0;b[i];i++) if (b[i]!='_') b[n++]=b[i];
    b[n]=0;
    if (n>3 && (!strcmp(b+n-3,"lar") || !strcmp(b+n-3,"ler"))) b[n-3]=0;
    else if (n>1 && b[n-1]=='s') b[n-1]=0;
}
static void __attribute__((noinline)) ipucu(int n,const char **ad) {
    struct { char ad[33]; int say; } r[24]={0};
    sozluk();
    for (uint32_t i=0;i<nn;i++) {
        Kart k; if (!kart_oku(i,&k)) continue;
        for (int j=0;j<n;j++) for (int h=0;h<k.n && r[j].say>=0;h++) {
            char *a=k.d[h].ad,b[33],c[33];
            if (!strcmp(a,ad[j])) { r[j].say=-1; break; }
            if (r[j].say) { if (!strcmp(a,r[j].ad)) r[j].say++; continue; }
            kok_ad(b,a); kok_ad(c,ad[j]); char aa[33],ab[33]; sade(a,aa,sizeof aa); sade(ad[j],ab,sizeof ab); int g=kavram(aa,0);
            if (!strcmp(b,c) || (g && g==kavram(ab,0))) {
                strcpy(r[j].ad,a); r[j].say=1;
            }
        }
    }
    for (int j=0;j<n;j++) if (r[j].say>0)
        printf("key: \"%s\" is new, existing \"%s\" in %d notes\n",ad[j],r[j].ad,r[j].say);
    soz_birak();
}
