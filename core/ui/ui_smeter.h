// SPDX-License-Identifier: MIT
// Copyright (c) 2026 The RadioFoundry Authors
// The receive signal meter in S units (Settings > Display > Signal meter, docs/spec/ui.md): S9 = -93 dBm, the IARU
// region 1 level for VHF and UHF, 6 dB per S unit below it (S1 = -141 dBm), then S9+10, S9+20 ... in 10 dB steps.
// Pure, so the host tests run it. The radio's dBm is only as good as its calibration, and so is its S value
#ifndef UI_SMETER_H
#define UI_SMETER_H

#include <stdint.h>

#define SMETER_S9_DBM		(-93)
#define SMETER_S0_DBM		(SMETER_S9_DBM - 9 * 6)	// -147: S1 starts 6 dB above it
#define SMETER_OVER_MAX		60			// S9+60 is the most it shows

// dB over S9, rounded to the nearest 10 dB: 0 at S9 or below and less than 5 dB over it, else 10, 20 ... 60
static inline int smeter_over(int16_t dbm)
{
	int over = dbm - SMETER_S9_DBM;
	if (over < 5) {
		return 0;
	}
	over = (over + 5) / 10 * 10;
	return over > SMETER_OVER_MAX ? SMETER_OVER_MAX : over;
}

// The S unit, 0 below S1 .. 9 (S9 and over)
static inline int smeter_s(int16_t dbm)
{
	int d = dbm - SMETER_S0_DBM;
	if (d < 0) {
		return 0;
	}
	return d / 6 > 9 ? 9 : d / 6;
}

// The meter's lit segments out of 10: one an S unit, S1..S9, the tenth over S9 (from S9+10)
static inline int smeter_segments(int16_t dbm)
{
	return smeter_over(dbm) > 0 ? 10 : smeter_s(dbm);
}

#endif
