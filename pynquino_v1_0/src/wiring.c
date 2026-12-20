/*
  Copyright (c) 2011 Arduino.  All right reserved.

  This library is free software; you can redistribute it and/or
  modify it under the terms of the GNU Lesser General Public
  License as published by the Free Software Foundation; either
  version 2.1 of the License, or (at your option) any later version.

  This library is distributed in the hope that it will be useful,
  but WITHOUT ANY WARRANTY; without even the implied warranty of
  MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.
  See the GNU Lesser General Public License for more details.

  You should have received a copy of the GNU Lesser General Public
  License along with this library; if not, write to the Free Software
  Foundation, Inc., 51 Franklin St, Fifth Floor, Boston, MA  02110-1301  USA
*/

/* Time functions for the PYNQ Arduino IOP. Counter 0 of AXI Timer 5 runs freely at the
 * MicroBlaze clock. delay_us() and delay_ms() of the PYNQ BSP use the same timer, so do not
 * call them in a sketch; delay() and delayMicroseconds() below replace them. */

#include "Arduino.h"
#include "wiring_int.h"
#include "mb_interface.h"
#include "xil_printf.h"
#include "xio_switch.h"
#include "xparameters.h"
#include "xtmrctr.h"

#define TICKS_PER_US (XPAR_MICROBLAZE_CORE_CLOCK_FREQ_HZ / 1000000U)
#define MSR_IE 0x2U
#define DELAY_CHUNK_MS 10000U

static XTmrCtr tmr;

static inline uint32_t ticks(void)
{
	return XTmrCtr_GetTimerCounterReg(
		XPAR_IOP_ARDUINO_TIMERS_SUBSYSTEM_TIMER_5_BASEADDR, 0);
}

void init(void)
{
	init_io_switch();	/* without this the first access to a pin can hang */

	if (XTmrCtr_Initialize(&tmr, XPAR_IOP_ARDUINO_TIMERS_SUBSYSTEM_TIMER_5_DEVICE_ID)
			!= XST_SUCCESS) {
		xil_printf("pynquino: timer 5 could not be initialized\r\n");
		return;
	}
	XTmrCtr_SetOptions(&tmr, 0, XTC_AUTO_RELOAD_OPTION);
	XTmrCtr_Start(&tmr, 0);
}

/* The 32-bit counter wraps every 42.9 s. Adding up the differences keeps micros() correct up
 * to its own wrap at 2^32 us (about 71 minutes), as on the Uno, provided that micros(),
 * millis() or delay() is called at least once every 42.9 s. Safe to call from interrupts. */
uint32_t micros(void)
{
	static uint32_t last, rest, us;
	uint32_t msr = mfmsr(), now, d, t;

	microblaze_disable_interrupts();
	now = ticks();
	d = now - last;
	last = now;
	us += d / TICKS_PER_US;
	rest += d % TICKS_PER_US;
	if (rest >= TICKS_PER_US) {
		rest -= TICKS_PER_US;
		us++;
	}
	t = us;
	if (msr & MSR_IE) microblaze_enable_interrupts();
	return t;
}

uint32_t millis(void)
{
	static uint32_t base, ms;
	uint32_t msr = mfmsr(), d, t;

	microblaze_disable_interrupts();
	d = (micros() - base) / 1000U;
	base += d * 1000U;
	ms += d;
	t = ms;
	if (msr & MSR_IE) microblaze_enable_interrupts();
	return t;
}

static void wait_ticks(uint64_t left)
{
	uint32_t last = ticks(), now;

	for (;;) {
		now = ticks();
		if ((uint32_t)(now - last) >= left) return;
		left -= (uint32_t)(now - last);
		last = now;
	}
}

void delayMicroseconds(uint32_t us)
{
	wait_ticks((uint64_t)us * TICKS_PER_US);
}

void delay(uint32_t ms)
{
	for (; ms > DELAY_CHUNK_MS; ms -= DELAY_CHUNK_MS) {
		wait_ticks((uint64_t)DELAY_CHUNK_MS * 1000U * TICKS_PER_US);
		micros();	/* keeps the time across counter wraps */
	}
	wait_ticks((uint64_t)ms * 1000U * TICKS_PER_US);
	micros();
}
