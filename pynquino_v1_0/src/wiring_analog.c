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

/* PWM and analog input for the PYNQ Arduino IOP. */

#include "Arduino.h"
#include "wiring_int.h"
#include "timer.h"
#include "xio_switch.h"
#include "xparameters.h"
#include "xsysmon.h"

#define PWM_PERIOD (XPAR_MICROBLAZE_CORE_CLOCK_FREQ_HZ / 1000U)	/* 1 kHz */

#ifdef __cplusplus
extern "C" {
#endif

static int write_resolution = 8;	/* bits, as on the Uno */

void analogWriteResolution(int res)
{
	if (res >= 1 && res <= 16) write_resolution = res;
}

/* One AXI timer per PWM pin of the Uno. D11 would need timer 5, which keeps the time for
 * micros(), so it has no PWM. D3 uses timer 0: do not combine it with other uses of it. */
int pynquino_pwm_timer(uint32_t pin)
{
	switch (pin) {
	case 3: return 0;
	case 5: return 1;
	case 6: return 2;
	case 9: return 3;
	case 10: return 4;
	default: return -1;
	}
}

void analogWrite(uint32_t pin, uint32_t value)
{
	uint32_t max = (1U << write_resolution) - 1U, high;
	int t = pynquino_pwm_timer(pin);

	if (pin >= NUM_DIGITAL_PINS) return;

	/* 0, full scale and pins without PWM give a constant level, as on the Uno. */
	if (value == 0 || value >= max || t < 0) {
		pinMode(pin, OUTPUT);
		digitalWrite(pin, value > max / 2 ? HIGH : LOW);
		return;
	}
	if (timer_open_device(t) < 0) return;
	/* PG079: period = TLR0 + 2 and high time = TLR1 + 2 clock cycles. */
	high = (PWM_PERIOD / max) * value + (PWM_PERIOD % max) * value / max;
	timer_pwm_generate(t, PWM_PERIOD - 2U, high > 2U ? high - 2U : 0U);
	set_pin(pin, PWM0 + t);
	pynquino_pin_set_pwm(pin);
}

/* A0-A5 (or 0-5) through the XADC, 0-1023. Full scale is the XADC's, not 5 V. */
int analogRead(uint32_t pin)
{
	static const uint8_t aux[NUM_ANALOG_INPUTS] = {1, 9, 6, 15, 5, 13};
	static XSysMon adc;
	static uint8_t ready;

	if (pin >= A0) pin -= A0;
	if (pin >= NUM_ANALOG_INPUTS) return 0;
	if (!ready) {
		XSysMon_Config *cfg = XSysMon_LookupConfig(XPAR_SYSMON_0_DEVICE_ID);
		if (!cfg || XSysMon_CfgInitialize(&adc, cfg, cfg->BaseAddress) != XST_SUCCESS)
			return 0;
		ready = 1;
	}
	XSysMon_GetStatus(&adc);	/* clears the old end-of-sequence flag */
	while (!(XSysMon_GetStatus(&adc) & XSM_SR_EOS_MASK)) ;
	return XSysMon_GetAdcData(&adc, XSM_CH_AUX_MIN + aux[pin]) >> 6;
}

#ifdef __cplusplus
}
#endif
