// SPDX-License-Identifier: GPL-2.0-only
/* This build never starts neighbor scans or roaming. */
#include "station.h"

void sta_roam_reset(station_t *s)
{
	s->roam = (roam_scan_t){0};
	s->candidates = (sta_candidates_t){0};
}

void sta_rrm_reset(station_t *s) { s->rrm = (sta_rrm_t){0}; }
void sta_btm_reset(station_t *s) { s->btm = (sta_btm_t){0}; }
void sta_roam_signal(station_t *s, int8_t rssi) {}
void sta_roam_receive(station_t *s, const uint8_t *f, size_t n, int8_t rssi, int64_t t) {}
void sta_btm_request(station_t *s, const uint8_t *body, size_t n, int64_t t) {}
void sta_rrm_response(station_t *s, const uint8_t *body, size_t n, int64_t t, int8_t rssi) {}
