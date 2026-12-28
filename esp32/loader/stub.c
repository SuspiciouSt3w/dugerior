/* SPDX-License-Identifier: Apache-2.0 */
/* Classic ESP32 second stage. The Espressif bootloader loads this as an app at 0x10000, then it jumps to Linux.
 * The PLL, flash mode and serial speed are already set. This version runs chip diagnostics before Linux. */
#include <stdint.h>
#define REG(a) (*(volatile uint32_t *)(a))
#define memw() asm volatile("memw" ::: "memory")
uint32_t boot_tags[4] = { 0x00007b0b, 0x00007e0b };
volatile uint32_t kayit[4];
static void koy(char c) { while (((REG(0x3FF4001C) >> 16) & 0xff) >= 120) ; REG(0x3FF40000) = c; }
static void put(const char *s) { for (; *s; s++) koy(*s); }
static void hex(uint32_t v) { koy(' '); for (int i = 28; i >= 0; i -= 4) { uint32_t d = v >> i & 15; koy(d < 10 ? '0' + d : 'a' + d - 10); } }
static uint32_t ccount(void) { uint32_t c; asm volatile("rsr.ccount %0" : "=a"(c)); return c; }
/* Each probe reports name, return value, exception cause (ff for none), address and final memory contents */
#define DENE(ad, adres, kod, ilk) do { uint32_t v = (ilk), p = (adres); kayit[1] = 0xff; kayit[2] = 0; memw(); \
	asm volatile(kod "\n nop\n nop\n memw" : "+a"(v) : "a"(p) : "memory"); \
	put("\r\n" ad); hex(v); hex(kayit[1]); hex(kayit[2]); hex(REG(p & ~3u)); } while (0)
static void bellek(uint32_t a, uint32_t b)
{
	uint32_t hata = 0, ilk = 0, i;
	for (i = a; i < b; i += 4) REG(i) = i ^ 0xA5A55A5A;
	memw();
	for (i = a; i < b; i += 4) { if (REG(i) != (i ^ 0xA5A55A5A)) { if (!hata++) ilk = i; } REG(i) = 0; }
	put("\r\nmemory"); hex(a); hex(b); hex(hata); hex(ilk);
}
/* Test flash writes on the spare sector at 0x28F000. Run from SRAM0 without accessing flash while the cache is off. */
#define S1(o) REG(0x3FF42000 + (o))
static void spi_komut(uint32_t c) { S1(0) = c; while (S1(0)) ; }
static uint32_t spi_durum(void) { S1(0x10) = 0; spi_komut(1u << 27); return S1(0x10); }
static int spi_is(uint32_t adr, uint32_t *w)
{
	int i, r = 0;
	REG(0x3FF00040) &= ~8u; memw();
	while (S1(0xf8) & 7) ;
	while (REG(0x3FF430F8) & 7) ;
	S1(0x20) = (S1(0x20) & 0x03ffffff) | 23u << 26;
	for (i = 0; i < 1000 && !(spi_durum() & 2); i++) spi_komut(1u << 30);
	if (i == 1000) r = 1;
	else {
		if (w) for (i = 0; i < 8; i++) S1(0x80 + 4 * i) = w[i];
		S1(4) = adr | (w ? 32u << 24 : 0);
		spi_komut(w ? 1u << 25 : 1u << 24);
		for (i = 0; i < 4000000 && (spi_durum() & 1); i++) ;
		if (i == 4000000) r = 2;
	}
	REG(0x3FF00040) &= ~0x10u; memw(); REG(0x3FF00040) |= 0x10; memw();
	while (!(REG(0x3FF00040) & 0x20)) ;
	REG(0x3FF00040) &= ~0x10u; REG(0x3FF00040) |= 8; memw();
	return r;
}
static void flash_yaz(const char *ad)
{
	uint32_t w[8], i, *p = (uint32_t *)0x3F68F000;
	for (i = 0; i < 8; i++) w[i] = 0x01020304 * (i + 1) + 0x5a;
	put("\r\nflash "); put(ad); hex(S1(8)); hex(S1(0x18)); hex(S1(0x1c)); hex(S1(0x20)); hex(S1(0x24)); hex(spi_durum());
	put("\r\n erase"); hex(spi_is(0x28F000, 0)); for (i = 0; i < 1024 && REG(p + i) == ~0u; i++) ; hex(i);
	put(" write"); hex(spi_is(0x28F020, w)); for (i = 7; i < 17; i++) hex(REG(p + i));
	put(" erase"); hex(spi_is(0x28F000, 0)); for (i = 0; i < 1024 && REG(p + i) == ~0u; i++) ; hex(i);
}
static void sinamalar(void)
{
	uint32_t s0 = 0x40085000, t, i, x = 0, y = 0;
	bellek(0x40078000, 0x40090000); bellek(0x40094000, 0x400A0000);
	bellek(0x3FFB0000, 0x3FFE0000); bellek(0x3FFE1000, 0x40000000); bellek(0x3FF80000, 0x3FF82000);
	REG(s0) = 0x44332211; REG(s0 + 4) = 0x88776655; REG(0x3FF80000) = 0x44332211; REG(0x3FFB4000) = 0x44332211; REG(0x3FFB4004) = 0x88776655; memw();
	DENE("l32i sram0", s0, "l32i %0, %1, 0", 0);
	DENE("l8ui sram0+1", s0 + 1, "l8ui %0, %1, 0", 0);
	DENE("l16ui sram0+2", s0 + 2, "l16ui %0, %1, 0", 0);
	DENE("l16ui sram0+1", s0 + 1, "l16ui %0, %1, 0", 0);
	DENE("l32i sram0+2", s0 + 2, "l32i %0, %1, 0", 0);
	DENE("s8i sram0+1", s0 + 1, "s8i %0, %1, 0", 0xEE);
	DENE("s16i sram0+2", s0 + 2, "s16i %0, %1, 0", 0xEEDD);
	DENE("s32ri sram0", s0, "s32ri %0, %1, 0", 0x1234);
	DENE("l32ai sram0", s0, "l32ai %0, %1, 0", 0);
	DENE("s32e sram0", s0 + 16, "s32e %0, %1, -16", 0x5678);
	DENE("l32e sram0", s0 + 16, "l32e %0, %1, -16", 0);
	asm volatile("wsr.scompare1 %0; rsync" :: "a"(REG(s0)));
	DENE("s32c1i sram0", s0, "s32c1i %0, %1, 0", 0x99);
	asm volatile("wsr.scompare1 %0; rsync" :: "a"(REG(0x3FFB4000)));
	DENE("s32c1i dram", 0x3FFB4000, "s32c1i %0, %1, 0", 0x99);
	DENE("l32i dram+2", 0x3FFB4002, "l32i %0, %1, 0", 0);
	DENE("l8ui rtc+1", 0x3FF80001, "l8ui %0, %1, 0", 0);
	DENE("s8i rtc+1", 0x3FF80001, "s8i %0, %1, 0", 0xEE);
	/* The kernel can save floating-point registers to SRAM0 on a task switch. */
	asm volatile("movi a8, 1; wsr.cpenable a8; rsync; wfr f0, %0" :: "a"(0x40400000) : "a8");
	REG(s0) = 0;
	DENE("ssi sram0", s0, "ssi f0, %1, 0", 0);
	REG(s0) = 0x3F800000; memw();
	DENE("lsi sram0", s0, "lsi f0, %1, 0", 0);
	asm volatile("rfr %0, f0; movi a8, 0; wsr.cpenable a8; rsync" : "=a"(i) :: "a8"); hex(i);
	DENE("l32i flash", 0x400D0004, "l32i %0, %1, 0", 0);
	DENE("l8ui flash+5", 0x400D0005, "l8ui %0, %1, 0", 0);
	DENE("l16ui flash+6", 0x400D0006, "l16ui %0, %1, 0", 0);
	DENE("l32i flash+6", 0x400D0006, "l32i %0, %1, 0", 0);
	for (i = 0; i < 0x1C0000; i += 4) { x = (x << 1 | x >> 31) ^ REG(0x400D0000 + i); y = (y << 1 | y >> 31) ^ REG(0x3F4D0000 + i); }
	put("\r\nflash sum"); hex(x); hex(y);
	for (x = 0, i = 0; i < 0xf0000; i += 4) x = (x << 1 | x >> 31) ^ REG(0x40290000 + i);
	put("\r\nroot sum"); hex(x);
	while ((REG(0x3FF4001C) >> 16) & 0xff) ;
	t = ccount(); for (i = 0; i < 100; i++) REG(0x3FF40000) = '.';
	while ((REG(0x3FF4001C) >> 16) & 0xff) ;
	t = ccount() - t; put(" 100 chars"); hex(t);
	put("\r\ndport"); hex(REG(0x3FF0003C)); hex(REG(0x3FF00040)); hex(REG(0x3FF00044)); hex(REG(0x3FF0007C)); hex(REG(0x3FF0002C)); hex(REG(0x3FF00030));
	asm volatile("rsr.interrupt %0" : "=a"(i)); hex(i);
	flash_yaz("as is");
	S1(0x18) = 0x70c7;	/* At 40 MHz the response is one cycle late. Use 10 MHz. */
	flash_yaz("10 MHz");
	S1(0x18) = 0x1001;	/* the kernel must set its own clock */
	put("\r\nchecks done\r\n");
}
uint32_t rom(uint32_t islev, uint32_t a, uint32_t b, uint32_t c, uint32_t d, uint32_t e, uint32_t f);
static void yazmaclar(const char *ad)
{
	static const uint32_t y[] = { 0x3FF43050, 0x3FF430F8, 0x3FF00040, 0x3FF00044, 0x3FF003F0, 0x3FF43008, 0x3FF43018, 0x3FF4301C, 0x3FF43020, 0x3FF43024,
		0x3FF10000, 0x3FF10004, 0x3FF10000 + 4 * 77, 0x3FF10000 + 4 * 78 };
	put("\r\n"); put(ad);
	for (uint32_t i = 0; i < sizeof(y) / 4; i++) hex(REG(y[i]));
}
static void bekle(void) { while ((REG(0x3FF4001C) >> 16) & 0xff) ; }
/* On a hang the RTC watchdog restarts the board to try the next path. RTC slow memory holds the counter. */
static void bekci(int ac)
{
	REG(0x3FF480A4) = 0x50D83AA1;
	REG(0x3FF48090) = 300000;		/* ~2 s, 150 kHz */
	REG(0x3FF480A0) = 1u << 31;
	REG(0x3FF4808C) = ac ? 1u << 31 | 3u << 28 | 7u << 14 | 7u << 11 : 0;
	REG(0x3FF480A4) = 0;
}
static void harita_eski(int istek)
{
	REG(0x3FF00040) &= ~8u; memw();
	while (REG(0x3FF430F8)) ;
	for (uint32_t i = 0; i < 64; i++) { REG(0x3FF10000 + 4 * i) = i; REG(0x3FF10000 + 4 * (64 + i)) = i; }
	memw();
	REG(0x3FF00040) &= ~0x10u; memw(); REG(0x3FF00040) |= 0x10; memw();
	while (!(REG(0x3FF00040) & 0x20)) ;
	REG(0x3FF00040) &= ~0x10u;
	REG(0x3FF00044) &= ~((1u << 4) | 7u); memw();
	if (istek) REG(0x3FF43050) |= 1;
	REG(0x3FF00040) |= 8; memw();
}
static void harita_rom(void)
{
	rom(0x40009ab8, 0, 0, 0, 0, 0, 0);				/* Cache_Read_Disable */
	rom(0x40009a14, 0, 0, 0, 0, 0, 0);				/* Cache_Flush */
	rom(0x400095a4, 0, 0, 0, 0, 0, 0);				/* mmu_init */
	hex(rom(0x400095e0, 0, 0, 0x3F400000, 0, 64, 64));		/* cache_flash_mmu_set */
	hex(rom(0x400095e0, 0, 0, 0x400D0000, 0xD0000, 64, 0x33));
	REG(0x3FF00044) &= ~((1u << 4) | 1u); memw();
	rom(0x40009a84, 0, 0, 0, 0, 0, 0);				/* Cache_Read_Enable */
}
int main(void)
{
	volatile uint32_t *say = (void *)0x50000000;
	REG(0x3FF480A4) = 0x50D83AA1; REG(0x3FF4808C) = 0; REG(0x3FF480A4) = 0;	/* RTC WDT */
	REG(0x3FF5F064) = 0x50D83AA1; REG(0x3FF5F048) = 0; REG(0x3FF5F064) = 0;	/* TIMG0 WDT */
	/* CPU 80 -> 160 MHz as expected by the kernel. PLL stays at 320, APB at 80 and voltage at 1.10 V. */
	REG(0x3FF0003C) = (REG(0x3FF0003C) & ~3u) | 1; memw();
	put("\r\nDugerior classic ESP32 loader 3, no FreeRTOS");
	if (say[0] != 0x53594E41 || (REG(0x3FF48034) & 63) == 1) { say[0] = 0x53594E41; say[1] = 0; }
	uint32_t yol = say[1]++;
	put("\r\npath"); hex(yol); hex(REG(0x3FF48034));
	yazmaclar("before ");
	if (yol > 2) { put("\r\nall paths failed, halted\r\n"); for (;;) ; }
	bekle(); bekci(1);
	if (yol == 0) harita_rom(); else harita_eski(yol == 1);
	yazmaclar("after");
	put("\r\ndata bus"); bekle(); hex(REG(0x3F4D0004));
	put("\r\ninstruction bus"); bekle(); hex(REG(0x400D0004));
#ifdef TAKIL
	if (yol < TAKIL) for (;;) ;
#endif
	bekci(0); say[1] = 0;
	sinamalar();
	bekle();
	return 0;
}
