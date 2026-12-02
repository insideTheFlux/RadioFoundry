<!-- SPDX-License-Identifier: MIT -->
<!-- Copyright (c) 2026 The RadioFoundry Authors -->

# Showcase: Home clock, RTC, Scan pulse and Heartbeat, S-meter, and the Cryo / Ember Cryo themes

Screenshots of RadioFoundry UI work that is not in `main`. The sheet below is **screen grabs from a DM-32UV**, taken over
the debug link from a test build (the Home clock, RTC, Scan pulse and Heartbeat, and the Ember Cryo theme together). The two
S-meter grabs are from the same radio. Every other image on this page is a **simulator render** (the host UI gallery in
`docs/ux/screens`) with test data. The radio
grabs sit on a NOAA weather channel.

![Screen grabs from a DM-32UV: Home with the clock, the menus and the Display settings in Ember Cryo](sheet-radio-ember-cryo.png)

| Feature | State |
|---|---|
| Home clock | In the branch `feat/clock-plus-themes` of this fork. No pull request. |
| Cryo and Ember Cryo themes | Same branch. No pull request. |
| Hardware clock (RTC) driver | [RadioFoundry #1136](https://github.com/RadioFoundry/RadioFoundry/pull/1136): open, not merged yet. |
| Scan pulse and Heartbeat (LED) | [RadioFoundry #1090](https://github.com/RadioFoundry/RadioFoundry/pull/1090): open, under review. |
| S-meter (signal in S units) | In a local branch, not published. No pull request. Running on a DM-32UV (grabs below), not yet checked against a calibrated signal level. |

## Home clock

Settings > Display > **Clock** (Off, 24 hour, 12 hour) and **Time zone** (UTC-12 to UTC+14). The time of day shows in the
top status line, from the GPS time. Nothing is drawn until the time is known, and only where the line has room.

| | |
|---|---|
| ![24 hour clock on Home](clock/home_clock.png) | ![12 hour clock on Home](clock/home_clock_12h.png) |
| 24 hour, idle | 12 hour (shown as `2:32P`) |
| ![Clock while receiving](clock/home_clock_rx.png) | ![Dual watch with the clock](clock/home_dual_clock.png) |
| Receiving a call | Dual watch |
| ![Clock set, time not known yet](clock/home_clock_unset.png) | |
| Clock on, time not known yet: nothing drawn | |

Small screens use a smaller font for the time where the usual one does not fit, and there may still be no room. This is the 128x64 screen (no room, so no time) and the 160x128 dual watch screen:

| 128x64 | 160x128 dual watch |
|---|---|
| ![128x64](clock/small_128x64_home_clock.png) | ![160x128 dual watch](clock/small_160x128_home_dual_clock.png) |

## RTC (hardware clock)

There is no screen for it: it is a driver. The radio's own clock keeps the time while the radio is off, and the debug
link reads and sets it (`rfoundry_debug.py rtc get` / `rtc set now`). It is built behind `CONFIG_RTC` (it follows
`CONFIG_DEBUGLINK`), written for the DM-32UV and shared with the DM-1801 Pro (untested there). It was checked on a
DM-32UV: set, counting, and through a power cycle with the battery in. The simulator renders below take their time from the
GPS. The radio grabs at the top come from a test build in which the clock also reads the RTC at power-on, before a GPS fix;
that part is in a local branch that is not published.

## Scan pulse and Heartbeat

Two settings under Settings > Display, both off by default. The green LED flashes for 50 ms every few seconds, so a radio
with its screen off still shows what it is doing:

| Setting | Values | What it does |
|---|---|---|
| Scan pulse | Off, 2 s, 5 s, 10 s | one flash every n seconds while a scan or dual watch runs |
| Heartbeat | Off, 5 s, 10 s, 30 s, 60 s | two quick flashes, 80 ms apart, every n seconds while the radio is on and idle |

A reception (green), a transmission (red) and the other signals always win over a flash. With only the Heartbeat set, a
scan shows the Heartbeat. All states of the two rows:

![Scan pulse and Heartbeat, every value](led/scan-pulse-and-heartbeat-options.png)

Tried on a DM-32UV by eye, not on other radios. The details and the review are in
[#1090](https://github.com/RadioFoundry/RadioFoundry/pull/1090).

## S-meter

Settings > Display > **Signal meter**: **dBm** (the default, as before) or **S units**. In S units the receive signal
reads as an S level instead of a dBm number: S9 is -93 dBm (the IARU Region 1 level for VHF and UHF), each S unit below
it is 6 dB, and above S9 it counts in 10 dB steps up to S9+60. The bar lights one segment per S unit, S1 to S9, and the
tenth from S9+10. The setting is kept through a power-off; existing settings read as dBm.

**On the radio.** Screen grabs from a DM-32UV in dual watch, 146.550 MHz (2 m) on A and 446.025 MHz (70 cm) on B, while
an AT-D578UV Plus running RadioFoundry transmitted on each at 1 W from the same desk. That close the signal is far over
the top of the scale, so both read S9+60.

| 2 m on A | 70 cm on B |
|---|---|
| ![DM-32UV dual watch receiving on A, 2 m, S9+60](smeter/radio_dual_2m_a.png) | ![DM-32UV dual watch receiving on B, 70 cm, S9+60](smeter/radio_dual_70cm_b.png) |

The rest of this section is simulator renders with set signal levels, to show the scale below the top.

| Signal meter setting | Home, dBm | Home, S units |
|---|---|---|
| ![Display settings with Signal meter set to S units](smeter/settings_signal_meter.png) | ![Home on 2 m, -101 dBm](smeter/home_2m_dbm.png) | ![Home on 2 m, S7](smeter/home_2m_s_units.png) |
| Last row of Settings > Display | 2 m simplex, -101 dBm | The same signal: S7 |

The same signals in both settings, Home's meter line at seven levels. The dBm bar spans -120 to -60 dBm; the S bar
lights a segment per S unit and fills at S9, so a weak signal shows more of the bar in S units:

![The meter line in dBm and in S units at -125, -113, -101, -93, -83, -73 and -53 dBm](smeter/dbm_vs_s_units.png)

Dual watch with a 2 m channel on A and a 70 cm channel on B. In S units the level goes at the end of the receiving
line, in a smaller font; in dBm the line keeps the bar alone.

| 2 m on A, S units | 70 cm on B, S units | 70 cm on B, dBm |
|---|---|---|
| ![Dual watch receiving on A, 2 m, S9+20](smeter/dual_2m_a_s9plus20.png) | ![Dual watch receiving on B, 70 cm, S5](smeter/dual_70cm_b_s5.png) | ![Dual watch receiving on B, 70 cm, dBm bar](smeter/dual_70cm_b_dbm.png) |
| -72 dBm: S9+20 | -113 dBm: S5 | -113 dBm: the bar alone |

On the radio, the S level is only as accurate as the radio's own dBm reading.

## Themes

Settings > Display > **Theme**: Dark, Light, High contrast, **Cryo** and **Ember Cryo**. Cryo is teal-black with
ice-white text and a pale ice status bar. Ember Cryo is the same ground with cream and copper text and an amber status
bar. Color screens only. Left to right: Dark (the default), Cryo, Ember Cryo.

| Dark | Cryo | Ember Cryo |
|---|---|---|
| ![](themes/home_dmr_dark.png) | ![](themes/home_dmr_cryo.png) | ![](themes/home_dmr_ember_cryo.png) |
| ![](themes/home_dual_two_rx_dark.png) | ![](themes/home_dual_two_rx_cryo.png) | ![](themes/home_dual_two_rx_ember_cryo.png) |
| ![](themes/channels_dark.png) | ![](themes/channels_cryo.png) | ![](themes/channels_ember_cryo.png) |
| ![](themes/tx_dark.png) | ![](themes/tx_cryo.png) | ![](themes/tx_ember_cryo.png) |
| ![](themes/settings_display_dark.png) | ![](themes/settings_display_cryo.png) | ![](themes/settings_display_ember_cryo.png) |

Rows: Home, dual watch, channel list, transmitting, the Display settings page.

## Status

- The project's docs list the clock as checked with the GPS time on one radio. The sheet at the top is grabs from that radio;
  the other images come from the simulator.
- The themes keep their setting in a settings byte that upstream `main` now uses for something else, so they need rework before any pull request.
- The clock and themes are not merged and not proposed upstream. The RTC driver and the LED settings are open pull requests
  (above). The project's main repository is [RadioFoundry/RadioFoundry](https://github.com/RadioFoundry/RadioFoundry).
