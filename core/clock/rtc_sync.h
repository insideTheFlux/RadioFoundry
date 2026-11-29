// SPDX-License-Identifier: MIT
// Copyright (c) 2026 The RadioFoundry Authors
// Keeps the software clock (wallclock.h) and a board's hardware clock (hal_rtc.h) in step: the hardware clock gives
// the time at power-on, and a GPS fix writes it back (docs/spec/radio-features.md 5.6). With no hardware clock
// (board.rtc NULL) every call does nothing. Call from one task (the UI task), as the software clock is.
#ifndef RFOUNDRY_CLOCK_RTC_SYNC_H
#define RFOUNDRY_CLOCK_RTC_SYNC_H

#include <stdint.h>
#include "hal_rtc.h"

// The earliest time taken as real: a hardware clock that never held a time can read a date near 1970, and a time
// before this is refused (2020-01-01)
#define RTC_SYNC_MIN_UNIX	1577836800
// A fix writes the hardware clock at most this often, in milliseconds
#define RTC_SYNC_PERIOD_MS	(60u * 60u * 1000u)

// What the sync did, for the debug link (the hardware clock is not read for it: its bus has one user)
typedef struct {
	uint8_t boot;		// 0 not tried or no hardware clock, 1 its time was taken, 2 it held none (or an implausible one)
	uint32_t writes;	// writes that succeeded
	uint32_t failures;	// writes that failed
	int64_t last_unix_s;	// the time of the latest write that succeeded, 0 before one
} rtc_sync_status_t;

// Forget what was written (start-up)
void rtc_sync_reset(void);
void rtc_sync_status(rtc_sync_status_t *out);
// At power-on: when the software clock has no time yet and the hardware clock holds a plausible one, set the software
// clock from it. Returns true when it did
bool rtc_sync_boot(const hal_rtc_t *rtc, uint32_t now_ms);
// After a GPS fix: fix_unix_s was the UTC time at fix_ms (the millisecond counter) and now_ms is now. Writes the
// hardware clock with the time as of now, for the first fix after power-on and then once per RTC_SYNC_PERIOD_MS.
// Returns true when it wrote
bool rtc_sync_fix(const hal_rtc_t *rtc, int64_t fix_unix_s, uint32_t fix_ms, uint32_t now_ms);

#endif
