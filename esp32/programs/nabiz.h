/* SPDX-License-Identifier: Apache-2.0 */
/* Link health decisions, kept free of I/O so test/nabiz.c can run them on any host. Times in seconds. */
#define NABIZ 5		/* probe interval */
#define ISIK_SURE 7	/* oldest accepted pong */
#define ISIK_OMUR (NABIZ + ISIK_SURE + 1)
#define KOPUK 25	/* drop the relay socket when it stays unanswered this long */
#define TAZELE 60	/* first reconnect after this long with an address but no traffic, then doubled */
static int isik_yanar(int hat, int adres, long cevapsiz) { return hat && adres && cevapsiz >= 0 && cevapsiz <= ISIK_SURE; }
static int nabiz_vakti(long son_yoklama) { return son_yoklama >= NABIZ; }
static int tazele_vakti(int adres, long cansiz, int kademe) { return adres && cansiz >= (long)TAZELE << (kademe > 3 ? 3 : kademe); }
