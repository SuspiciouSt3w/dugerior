/* SPDX-License-Identifier: GPL-2.0-only */
#pragma once
void cedar_key_result(bool group, unsigned slot, bool ok);
void cedar_rekey_complete(personal_t *p, bool acked);
bool cedar_rekey_pending(const personal_t *p);
enum cedar_rule {
	CEDAR_OK, BAD_ELEMENT, NO_RSN, BAD_VERSION, GROUP_CIPHER, PAIR_CIPHER,
	KEY_MGMT, RSN_CAPS, HIDDEN_NAME, NO_PRIVACY, BAD_HEADER, BSS_CAPS,
	WRONG_CHANNEL, WEAKER, BAD_FRAME, NO_NAME
};
enum cedar_rule cedar_rsn_rule(const personal_ies_t *ies);
unsigned cedar_rsn_rank(const personal_ies_t *ies);
#ifdef __KERNEL__
void cedar_eapol_log(unsigned msg, bool ok);
#else
static inline void cedar_eapol_log(unsigned msg, bool ok) { (void)msg; (void)ok; }
#endif
