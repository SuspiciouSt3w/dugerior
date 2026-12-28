/* SPDX-License-Identifier: GPL-2.0-only */
#pragma once
#include "ie.h"

/* Inspect only discarded beacons. A visible unrelated name stays silent.
 * Input includes the four-byte FCS. Never return a pointer into a frame. */
static enum cedar_rule beacon_rule(const u8 *f, size_t len, const char *part,
				   const u8 *exact, size_t size, unsigned channel,
				   const u8 *mac, const join_offer_t *offer,
				   enum cedar_rule early)
{
	const u8 *name = NULL, *ie;
	enum cedar_rule bad = BAD_ELEMENT;

	if (len < 40)
		return BAD_FRAME;
	ie_reader_t reader = { f+36, len-40 };
	while ((ie = ie_next(&reader))) {
		if (!ie[0]) {
			if (name)
				return BAD_ELEMENT;
			name = ie;
		}
		if (((ie[0] == 3 && ie[1] == 1) || (ie[0] == 61 && ie[1] == 22)) &&
		    ie[2] != channel)
			bad = WRONG_CHANNEL;
	}
	if (!name)
		return reader.left ? BAD_ELEMENT : NO_NAME;
	if (name[1] > 32)
		return BAD_ELEMENT;
	if (!name[1] || memchr(name+2, 0, name[1]))
		return HIDDEN_NAME;
	if (part) {
		size_t n = strlen(part), i;
		for (i = 0; i+n <= name[1]; i++)
			if (!strncasecmp((const char *)name+2+i, part, n))
				break;
		if (i+n > name[1])
			return CEDAR_OK;
	} else if (size != name[1] || memcmp(name+2, exact, size)) {
		return CEDAR_OK;
	}
	if (early)
		return early;
	if (!offer) {
		if ((f[10] & 1) || memcmp(f+10, f+16, 6) || !memcmp(f+10, mac, 6) ||
		    !memcmp(f+10, (const u8[6]){0}, 6) ||
		    !is_broadcast(f+4))
			return BAD_HEADER;
		return (f[34] & 3) != 1 ? BSS_CAPS : bad;
	}
	return offer->privacy ? cedar_rsn_rule(&offer->security) : NO_PRIVACY;
}

static bool first_reject(u16 *seen, unsigned attempt, enum cedar_rule rule)
{
	if (!attempt || attempt > 3 || !rule || (*seen & (1u << rule)))
		return false;
	*seen |= 1u << rule;
	return true;
}
