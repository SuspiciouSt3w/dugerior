// SPDX-License-Identifier: GPL-2.0-only
#pragma once

/* Ethernet before STA encapsulation. IPv4 options move the UDP header. */
static inline int cedar_critical(const unsigned char *p, unsigned n)
{
	unsigned h;

	if (n < 14)
		return 0;
	if (p[12] == 0x88 && p[13] == 0x8e)
		return 1;
	if (n < 34 || p[12] != 8 || p[13] || p[14] >> 4 != 4 ||
	    p[23] != 17 || (p[20] & 31) || p[21])
		return 0;
	h = (p[14] & 15) * 4;
	if (h < 20 || n < 14 + h + 8)
		return 0;
	p += 14 + h;
	return !p[0] && !p[2] && p[1] == 68 && p[3] == 67;
}

/* Control queue carries management and EAPOL. Extend only data-type frames. */
static inline unsigned cedar_limit(unsigned base, unsigned char fc)
{
	return base + ((fc & 0x0c) == 8 ? 3 : 0);
}

static inline int cedar_basic(int control, int critical, unsigned attempt)
{
	return control || critical || attempt >= 2;
}

/* Retry is bit 11 of the little-endian frame control word. */
static inline void cedar_mark_retry(unsigned char *frame, unsigned attempt)
{
	if (attempt)
		frame[1] |= 0x08;
}
