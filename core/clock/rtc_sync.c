// SPDX-License-Identifier: MIT
// Copyright (c) 2026 The RadioFoundry Authors
// See rtc_sync.h
#include "config.h"

#if CONFIG_CLOCK && CONFIG_RTC
#include <stdbool.h>
#include "clock/rtc_sync.h"
#include "clock/wallclock.h"

static bool tried;
static uint32_t tried_ms;
static rtc_sync_status_t st;

void rtc_sync_reset(void)
{
	tried = false;
	tried_ms = 0;
	st = (rtc_sync_status_t){ 0 };
}

void rtc_sync_status(rtc_sync_status_t *out)
{
	*out = st;
}

bool rtc_sync_boot(const hal_rtc_t *rtc, uint32_t now_ms)
{
	int64_t t;
	int64_t cur;
	if (rtc == NULL || rtc->read == NULL || wc_now_utc(now_ms, &cur)) {
		return false;		// no hardware clock, or the software clock already has a time
	}
	if (!rtc->read(&t) || t < RTC_SYNC_MIN_UNIX) {
		st.boot = 2;
		return false;
	}
	wc_set_utc(t, now_ms);
	st.boot = 1;
	return true;
}

bool rtc_sync_fix(const hal_rtc_t *rtc, int64_t fix_unix_s, uint32_t fix_ms, uint32_t now_ms)
{
	if (rtc == NULL || rtc->set == NULL) {
		return false;
	}
	if (tried && (uint32_t)(now_ms - tried_ms) < RTC_SYNC_PERIOD_MS) {
		return false;
	}
	tried = true;		// a failed write waits for the next period too: the bus is not hammered
	tried_ms = now_ms;
	// The fix was stamped fix_ms: add what passed since, rounded to a second
	int64_t t = fix_unix_s + (int64_t)((uint32_t)(now_ms - fix_ms) + 500u) / 1000;
	if (!rtc->set(t)) {
		st.failures++;
		return false;
	}
	st.writes++;
	st.last_unix_s = t;
	return true;
}

#endif
