// SPDX-License-Identifier: MIT
// Copyright (c) 2026 The RadioFoundry Authors
// The receive signal meter in S units (core/ui/ui_smeter.h): S9 = -93 dBm, 6 dB an S unit, over S9 rounded to 10 dB,
// and the bar's segments, at each unit's edges and the rounding points
#include <stdio.h>
#include "ui/ui_smeter.h"

static int failures;

#define CHECK(cond) do { if (!(cond)) { printf("FAIL %s:%d: %s\n", __FILE__, __LINE__, #cond); failures++; } } while (0)

int main(void)
{
	// The S unit: S1 from -141 dBm, one more every 6 dB, S9 from -93
	CHECK(smeter_s(-160) == 0);
	CHECK(smeter_s(-142) == 0);
	CHECK(smeter_s(-141) == 1);
	CHECK(smeter_s(-136) == 1);
	CHECK(smeter_s(-135) == 2);
	CHECK(smeter_s(-100) == 7);
	CHECK(smeter_s(-94) == 8);
	CHECK(smeter_s(-93) == 9);
	CHECK(smeter_s(-40) == 9);	// over S9 the unit stays 9; the rest is smeter_over

	// Over S9: nearest 10 dB, from 5 dB over; capped at 60
	CHECK(smeter_over(-93) == 0);
	CHECK(smeter_over(-89) == 0);	// 4 dB over: still S9
	CHECK(smeter_over(-88) == 10);	// 5 dB over rounds up
	CHECK(smeter_over(-83) == 10);
	CHECK(smeter_over(-79) == 10);	// 14 dB
	CHECK(smeter_over(-78) == 20);	// 15 dB
	CHECK(smeter_over(-73) == 20);
	CHECK(smeter_over(-33) == 60);
	CHECK(smeter_over(0) == 60);	// far over: the cap

	// The bar: one segment an S unit, the tenth over S9
	CHECK(smeter_segments(-150) == 0);
	CHECK(smeter_segments(-141) == 1);
	CHECK(smeter_segments(-100) == 7);
	CHECK(smeter_segments(-93) == 9);
	CHECK(smeter_segments(-89) == 9);
	CHECK(smeter_segments(-88) == 10);
	CHECK(smeter_segments(-50) == 10);

	printf("smeterTest: %s\n", failures ? "FAILED" : "ok");
	return failures != 0;
}
