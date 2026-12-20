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

/* Digital I/O for the PYNQ Arduino IOP, through the AXI GPIO and the io_switch of the
 * PYNQ MicroBlaze BSP. The first version used XGpioPs (the GPIO of the ARM side), which
 * the IOP does not have. */

#include "Arduino.h"
#include "wiring_int.h"
#include "gpio.h"
#include "timer.h"
#include "xio_switch.h"

static gpio handle[NUM_DIGITAL_PINS];
static uint8_t pin_use[NUM_DIGITAL_PINS];	/* PIN_UNUSED, PIN_GPIO or PIN_PWM */

#ifdef __cplusplus
 extern "C" {
#endif

/* Called by analogWrite() when it takes a pin for PWM. */
void pynquino_pin_set_pwm(uint32_t pin)
{
	pin_use[pin] = PIN_PWM;
}

void pinMode(uint32_t pin, uint32_t mode)
{
	if (pin >= NUM_DIGITAL_PINS) return;

	if (pin_use[pin] == PIN_PWM) timer_pwm_stop(pynquino_pwm_timer(pin));
	if (pin_use[pin] != PIN_GPIO) {
		handle[pin] = gpio_open(pin);	/* also routes the pin to the GPIO */
		pin_use[pin] = PIN_GPIO;
	}
	/* The AXI GPIO has no pull-ups: INPUT_PULLUP acts as INPUT. */
	gpio_set_direction(handle[pin], mode == OUTPUT ? GPIO_OUT : GPIO_IN);
}

void digitalWrite(uint32_t pin, uint32_t val)
{
	if (pin >= NUM_DIGITAL_PINS || pin_use[pin] == PIN_UNUSED) return;
	if (pin_use[pin] == PIN_PWM) pinMode(pin, OUTPUT);	/* ends PWM, as on the Uno */
	gpio_write(handle[pin], val ? 1 : 0);
}

int digitalRead(uint32_t pin)
{
	if (pin >= NUM_DIGITAL_PINS || pin_use[pin] != PIN_GPIO) return LOW;
	return gpio_read(handle[pin]) ? HIGH : LOW;
}

#ifdef __cplusplus
}
#endif
