/* SPDX-License-Identifier: Apache-2.0 */
/* Slot zero is always SAG1. Keep the last good extra slot first. */
#define AGLAR NOTLAR "/aglar.bin"
struct ag { char ad[33], parola[65]; };
struct aglar { struct ag a[6]; };
static int secili;
static long gecis;
static int ag_oku(struct aglar *g)
{
	int f = open(AGLAR, O_RDONLY);
	if (f < 0) return errno == ENOENT ? 0 : -1;
	int n = read(f, g, sizeof *g); close(f);
	if (n < 0 || n % sizeof(struct ag)) return -1;
	n /= sizeof(struct ag);
	for (int i=0;i<n;i++) if (g->a[i].ad[32] || g->a[i].parola[64]) return -1;
	return n;
}
static int ag_yaz(struct aglar *g, int n)
{
	int f = open(AGLAR ".new", O_CREAT|O_TRUNC|O_WRONLY, 0600);
	if (f < 0) return 1;
	int b = n * sizeof(struct ag), bad = write(f,g,b)!=b || fsync(f);
	bad |= close(f);
	if (!bad && !rename(AGLAR ".new",AGLAR)) return 0;
	unlink(AGLAR ".new"); return 1;
}
static void ag_tur(long t, int online)
{
	static int hatirla;
	if (!gecis) gecis = t+45;
	if (online) gecis = t+45;
	if (online ? !hatirla : t < gecis) return;
	struct aglar g = {0}; int n = ag_oku(&g);
	gecis = t+45;
	if (n < 0) goto son;
	if (online) {
		if (secili > 1 && secili <= n) {
			struct ag x = g.a[0]; g.a[0]=g.a[secili-1]; g.a[secili-1]=x;
			if (!ag_yaz(&g,n)) secili=1;
		}
		hatirla=0;
	} else if (n || secili) {
		int i = secili >= n ? 0 : secili+1;
		struct ifreq r = { .ifr_name = AG_ADI };
		struct ag x = {0};
		if (i) x=g.a[i-1];
		else {
			unsigned w[25];
			for (int j=0;j<25;j++) w[j]=((volatile unsigned *)KAYIT)[j];
			memcpy(x.ad,w+1,31); memcpy(x.parola,w+9,64); crypto_wipe(w,sizeof w);
		}
		r.ifr_data=(void *)&x;
		if (!ioctl(D.ag,SIOCDEVPRIVATE,&r)) { secili=i; hatirla=1; D.bas=D.durum=D.an=0; }
		crypto_wipe(&x,sizeof x);
	}
son:	crypto_wipe(&g,sizeof g);
}
static int ag_komut(int c,char **a,int n,int k)
{
	struct aglar g={0}; int m=ag_oku(&g), i, d=1;
	char *ad=(char *)hat+3, *p;
	if (m<0) goto son;
	if (!strcmp(a[3],"liste") && n==4) {
		for(i=0;i<m;i++) { metin(c,g.a[i].ad); metin(c,"\n"); }
		d=0;
	} else if (!strcmp(a[3],"ekle") && n==4 && k>0 && k<=97 && !memchr(ad,0,k)) {
		ad[k]=0; p=strchr(ad,'\n'); if(!p) goto son; *p++=0;
		if (!*ad || strlen(ad)>32 || strpbrk(ad,"\r\t") || strpbrk(p,"\r\n") || strlen(p)<8 || strlen(p)>64 ||
		    (strlen(p)==64 && strspn(p,"0123456789abcdefABCDEF")!=64)) goto son;
		for(i=0;i<m && strcmp(ad,g.a[i].ad);i++);
		if (i==6) goto son;
		memset(&g.a[i],0,sizeof(struct ag)); strcpy(g.a[i].ad,ad); strcpy(g.a[i].parola,p);
		d=ag_yaz(&g,m+(i==m));
	} else if (!strcmp(a[3],"sil") && n>=5) {
		for(i=5;i<n;i++) a[i][-1]=' ';
		for(i=0;i<m && strcmp(a[4],g.a[i].ad);i++);
		if(i==m) goto son;
		memmove(g.a+i,g.a+i+1,(m-i-1)*sizeof(struct ag));
		d=ag_yaz(&g,m-1);
		if(!d && secili>i) secili=secili==i+1 ? 7 : secili-1;
	}
son:	crypto_wipe(hat,sizeof hat); crypto_wipe(&g,sizeof g); return d;
}
