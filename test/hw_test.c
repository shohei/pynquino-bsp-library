/* Hardware test without wiring, for the base overlay of a PYNQ-Z1: see hw_test.sh.
 * D13 toggles, D3 and D5 carry PWM (25 % and 50 %, 1 kHz) for an optional oscilloscope. */
#include "Arduino.h"
#include "circular_buffer.h"

void setup(void)
{
	pinMode(13, OUTPUT);
	pinMode(7, INPUT);
	analogWrite(3, 64);
	analogWrite(5, 128);
}

void loop(void)
{
	static uint32_t beat;

	digitalWrite(13, beat & 1);
	MAILBOX_DATA(0) = ++beat;
	MAILBOX_DATA(3) = analogRead(A0);
	MAILBOX_DATA(4) = digitalRead(7);
	if (MAILBOX_CMD_ADDR == 1) {
		MAILBOX_DATA(1) = micros();
		MAILBOX_DATA(2) = millis();
		MAILBOX_CMD_ADDR = 0;
	}
	delay(1);
}
