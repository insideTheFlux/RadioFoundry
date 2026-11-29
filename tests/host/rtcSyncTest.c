// SPDX-License-Identifier: MIT
// Copyright (c) 2026 The RadioFoundry Authors
// core/clock/rtc_sync: the software clock takes a plausible hardware time at power-on and only then; a GPS fix writes
// the hardware clock once, then once an hour, with the fix's age added; no hardware clock does nothing
#include <stdio.h>
#include <string.h>
#include "config.h"
#include "clock/rtc_sync.h"
#include "clock/wallclock.h"

static int failures, checks;

#define CHECK(cond) do { checks++; if (!(cond)) { printf("FAIL %s:%d: %s\n", __FILE__, __LINE__, #cond); failures++; } } while (0)

static struct {
	bool valid, read_ok, set_ok;
	int64_t held;
	int reads, sets;
	int64_t last_set;
} fake;

static bool fake_read(int64_t *t)
{
	fake.reads++;
	if (!fake.read_ok || !fake.valid) {
		return false;
	}
	*t = fake.held;
	return true;
}

static bool fake_set(int64_t t)
{
	fake.sets++;
	fake.last_set = t;
	if (!fake.set_ok) {
		return false;
	}
	fake.held = t;
	fake.valid = true;
	return true;
}

static const hal_rtc_t rtc = { .read = fake_read, .set = fake_set };

static void reset(void)
{
	memset(&fake, 0, sizeof fake);
	fake.read_ok = fake.set_ok = true;
	wc_clear();
	rtc_sync_reset();
}

int main(void)
{
	const int64_t T = 1795600000;	// a time in November 2026
	int64_t u;

	rtc_sync_status_t st;
	// Power-on with a valid hardware time: the software clock takes it
	reset();
	fake.valid = true;
	fake.held = T;
	CHECK(rtc_sync_boot(&rtc, 1000));
	CHECK(wc_now_utc(1000, &u) && u == T);
	CHECK(wc_now_utc(6000, &u) && u == T + 5);	// and runs on from it
	rtc_sync_status(&st);
	CHECK(st.boot == 1 && st.writes == 0 && st.failures == 0);

	// Not valid, unreadable, or a date before 2020 (a never-set clock): nothing taken
	reset();
	CHECK(!rtc_sync_boot(&rtc, 1000) && !wc_now_utc(1000, &u));
	reset();
	fake.valid = true;
	fake.held = T;
	fake.read_ok = false;
	CHECK(!rtc_sync_boot(&rtc, 1000) && !wc_now_utc(1000, &u));
	reset();
	fake.valid = true;
	fake.held = RTC_SYNC_MIN_UNIX - 1;
	CHECK(!rtc_sync_boot(&rtc, 1000) && !wc_now_utc(1000, &u));
	rtc_sync_status(&st);
	CHECK(st.boot == 2);
	reset();
	fake.valid = true;
	fake.held = 12345LL * 86400 + 37230;		// the bench marker of an empty clock loaded for a test: 2003
	CHECK(!rtc_sync_boot(&rtc, 1000));

	// A software clock that already has a time is not replaced by the hardware one
	reset();
	wc_set_utc(T + 100, 500);
	fake.valid = true;
	fake.held = T;
	int before = fake.reads;
	CHECK(!rtc_sync_boot(&rtc, 1000));
	CHECK(fake.reads == before);			// and the bus is not touched
	CHECK(wc_now_utc(1000, &u) && u == T + 100);	// 500 ms later, still rounds down to the same second

	// A fix writes the hardware clock: the first one, with its age added (rounded to a second), then not for an hour
	reset();
	CHECK(rtc_sync_fix(&rtc, T, 10000, 10400));	// 400 ms old: rounds to 0
	CHECK(fake.sets == 1 && fake.last_set == T);
	CHECK(!rtc_sync_fix(&rtc, T + 30, 40000, 40000));
	CHECK(!rtc_sync_fix(&rtc, T + 3599, 10400 + RTC_SYNC_PERIOD_MS - 1, 10400 + RTC_SYNC_PERIOD_MS - 1));
	CHECK(fake.sets == 1);
	uint32_t hour = 10400 + RTC_SYNC_PERIOD_MS;	// an hour after the first write
	CHECK(rtc_sync_fix(&rtc, T + 3600, hour - 1600, hour));	// 1.6 s old: rounds to 2
	CHECK(fake.sets == 2 && fake.last_set == T + 3602);
	rtc_sync_status(&st);
	CHECK(st.writes == 2 && st.failures == 0 && st.last_unix_s == T + 3602);

	// A write that fails waits for the next period too: the bus is not hammered
	reset();
	fake.set_ok = false;
	CHECK(!rtc_sync_fix(&rtc, T, 1000, 1000));
	CHECK(!rtc_sync_fix(&rtc, T + 1, 2000, 2000));
	CHECK(fake.sets == 1);
	rtc_sync_status(&st);
	CHECK(st.writes == 0 && st.failures == 1 && st.last_unix_s == 0);
	fake.set_ok = true;
	CHECK(rtc_sync_fix(&rtc, T + 4000, 4000000, 4000000 + 1));
	CHECK(fake.sets == 2);

	// The millisecond counter wraps: the hour is counted across it
	reset();
	CHECK(rtc_sync_fix(&rtc, T, 0xFFFFF000u, 0xFFFFF000u));
	CHECK(!rtc_sync_fix(&rtc, T + 100, 0x00001000u, 0x00001000u));	// 8 s later
	CHECK(fake.sets == 1);

	// No hardware clock: nothing happens
	reset();
	CHECK(!rtc_sync_boot(NULL, 1000));
	CHECK(!rtc_sync_fix(NULL, T, 1000, 1000));
	hal_rtc_t none = { 0 };
	CHECK(!rtc_sync_boot(&none, 1000));
	CHECK(!rtc_sync_fix(&none, T, 1000, 1000));

	printf("# rtcSyncTest: %d checks, %s\n", checks, failures ? "FAILED" : "PASSED");
	return failures != 0;
}
