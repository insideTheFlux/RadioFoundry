// SPDX-License-Identifier: MIT
// Copyright (c) 2026 The RadioFoundry Authors
// AT32F43x entry: the board's early init, then the core application under FreeRTOS
#include "config.h"
#include "platform.h"
#include "board.h"
#include "hal_watchdog.h"
#include "FreeRTOS.h"
#include "task.h"

void at32_time_init(void);
void app_start(void);	// core/app: creates the tasks

// TEST ONLY (local, not for a PR): find how much SRAM answers above the 128 KB the image is linked for. EOPB0 sets the
// split (reference manual Table 5-6). Each 64 KB block from 128 KB to 512 KB gets a unique word at its start and end;
// bus faults are ignored (FAULTMASK + BFHFNMIGN) and counted, every word is restored, so an alias into live RAM
// leaves it as it was
uint32_t ramprobe_eopb0, ramprobe_kb, ramprobe_fault, ramprobe_bad;
// TEST ONLY: the battery powered domain and the ERTC as they are (reference manual 4.3.20, 17.4), read, never written:
// CRM_BPDC, ERTC_TIME, ERTC_DATE, ERTC_STS, ERTC_BPR0. A live backup cell keeps what the stock firmware set
void rtcprobe_read(uint32_t out[5])
{
	out[0] = *(volatile uint32_t *)0x40023870u;
	out[1] = *(volatile uint32_t *)0x40002800u;
	out[2] = *(volatile uint32_t *)0x40002804u;
	out[3] = *(volatile uint32_t *)0x4000280Cu;
	out[4] = *(volatile uint32_t *)0x40002850u;
}
static void ram_probe(void)
{
	enum { BLOCKS = 6 };
	volatile uint32_t *w[BLOCKS * 2];
	uint32_t old[BLOCKS * 2];

	ramprobe_eopb0 = *(volatile uint16_t *)0x1FFFC010u;
	__set_FAULTMASK(1);
	SCB->CCR |= SCB_CCR_BFHFNMIGN_Msk;
	__DSB();
	__ISB();
	SCB->CFSR = SCB->CFSR;
	for (uint32_t i = 0; i < BLOCKS * 2; i++) {
		w[i] = (volatile uint32_t *)(0x20020000u + (i / 2u) * 0x10000u + ((i & 1u) ? 0xFFFCu : 0u));
		old[i] = *w[i];
	}
	for (uint32_t i = 0; i < BLOCKS * 2; i++) {
		*w[i] = 0xA55A0000u | (i << 4) | 0x5u;
		__DSB();
		if ((SCB->CFSR & 0xFF00u) != 0u) {
			ramprobe_fault |= 1u << (i / 2u);
			SCB->CFSR = SCB->CFSR;
		}
	}
	for (uint32_t i = 0; i < BLOCKS * 2; i++) {
		uint32_t v = *w[i];

		__DSB();
		if ((SCB->CFSR & 0xFF00u) != 0u) {
			ramprobe_fault |= 1u << (i / 2u);
			SCB->CFSR = SCB->CFSR;
		}
		if (v != (0xA55A0000u | (i << 4) | 0x5u)) {
			ramprobe_bad |= 1u << (i / 2u);
		}
	}
	for (uint32_t i = BLOCKS * 2; i-- > 0;) {
		*w[i] = old[i];
	}
	__DSB();
	SCB->CFSR = SCB->CFSR;
	SCB->CCR &= ~SCB_CCR_BFHFNMIGN_Msk;
	__DSB();
	__ISB();
	__set_FAULTMASK(0);
	ramprobe_kb = 128u;
	for (uint32_t b = 0; b < BLOCKS && !(((ramprobe_fault | ramprobe_bad) >> b) & 1u); b++) {
		ramprobe_kb += 64u;
	}
}

int main(void)
{
	board_rf_safe();	// transmitter off before anything that could hang (docs/spec/crash-log.md 8)
	ram_probe();
#if CONFIG_WATCHDOG
	hal_watchdog_start();
#endif
	NVIC_SetPriorityGrouping(3u);	// all 4 bits preemption (FreeRTOS needs this)
	at32_time_init();
	board_early_init();	// sets the clock; its busy waits feed (hal_delay_ms before the scheduler)
	at32_time_init();	// the clock changed; restart the count from the new rate
#if CONFIG_WATCHDOG
	hal_watchdog_feed();
#endif
	app_start();
#if CONFIG_WATCHDOG
	hal_watchdog_feed();	// the start-up task's first work runs before the idle task does
#endif
	vTaskStartScheduler();
	for (;;) {
	}
}

// Without the crash log a crash stops the radio here
#if !CONFIG_CRASH_LOG
void vApplicationStackOverflowHook(TaskHandle_t task, char *name)
{
	(void)task;
	(void)name;
	__disable_irq();
	board_rf_safe();
	for (;;) {
	}
}

void vApplicationMallocFailedHook(void)
{
	__disable_irq();
	board_rf_safe();
	for (;;) {
	}
}

void HardFault_Handler(void)
{
	__disable_irq();
	board_rf_safe();
	for (;;) {
	}
}

void NMI_Handler(void) __attribute__((alias("HardFault_Handler")));
#endif
