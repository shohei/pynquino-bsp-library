/* Uses every function of the C core, as a build test: see build_check.sh. */
#include "Arduino.h"

volatile int sink;

void setup(void)
{
	pinMode(7, INPUT_PULLUP);
	pinMode(13, OUTPUT);
	analogWriteResolution(10);
}

void loop(void)
{
	digitalWrite(13, digitalRead(7));
	analogWrite(3, analogRead(A0));
	noInterrupts();
	interrupts();
	shiftOut(8, 9, MSBFIRST, 0x5A);
	sink = shiftIn(8, 9, MSBFIRST) + millis() + micros();
	delay(1);
	delayMicroseconds(10);
}
