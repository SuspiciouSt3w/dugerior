/* SPDX-License-Identifier: Apache-2.0 */
/* Trace that survives a reset: RTC slow memory keeps the last uptime and command, the RTC watchdog ends a freeze.
 * At boot both are appended to ACILIS with the chip's reset code (1 power or button, 3 own restart, 4 7 8 9 16 watchdog, 15 low voltage). */
#define ACILIS NOTLAR "/acilis.txt"
#define BEKCI 300	/* s without a sign of life */
#ifdef __XTENSA__
#define IZ ((volatile unsigned *)0x50000040)
#define RTCK(o) (*(volatile unsigned *)(0x3ff48000 + (o)))
#else
static unsigned iz_ram[8], iz_yazmac[64];
#define IZ iz_ram
#define RTCK(o) iz_yazmac[(o) / 4]
#endif
#define IZ_SIHIR 0x495a3031
static void iz_at(void)
{
	IZ[1] = simdi();
	RTCK(0xa4) = 0x50D83AA1; RTCK(0xa0) = 1u << 31; RTCK(0xa4) = 0;
}
static void iz_is(const char *s)
{
	unsigned w[2] = { 0 }; memcpy(w, s, strnlen(s, 8)); IZ[2] = w[0]; IZ[3] = w[1];
}
static void iz_ac(void)
{
	char t[96], ad[9] = "-"; unsigned w[2] = { IZ[2], IZ[3] }, once = 0; struct stat st;
	int f, k = stat(ACILIS, &st) || st.st_size > 2000 ? O_TRUNC : O_APPEND;
	if (IZ[0] != IZ_SIHIR) IZ[4] = 0;	/* resets caused by a deaf radio, in a row */
	if (IZ[0] == IZ_SIHIR) { once = IZ[1]; memcpy(ad, w, 8); for (char *p = ad; *p; p++) if (*p < 'a' || *p > 'z') *p = '-'; }
	snprintf(t, sizeof t, "reset %u, previous run %u s, last %s\n", RTCK(0x34) & 63, once, ad); yaz(1, "TRACE "); yaz(1, t);
	if ((f = open(ACILIS, O_WRONLY | O_CREAT | k | O_CLOEXEC, 0644)) >= 0) { yaz(f, t); close(f); }
	IZ[0] = IZ_SIHIR; IZ[1] = 0; iz_is("acilis");
	RTCK(0xa4) = 0x50D83AA1; RTCK(0x90) = BEKCI * 150000u; RTCK(0xa0) = 1u << 31;
	RTCK(0x8c) = 1u << 31 | 3u << 28 | 7u << 14 | 7u << 11; RTCK(0xa4) = 0;
}
