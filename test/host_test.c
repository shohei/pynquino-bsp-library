/* Runs the C core on a PC against a simulated timer, GPIO, PWM and ADC: see host_test.sh.
 * It checks the logic, not the hardware. */
#include <assert.h>
#include <stdio.h>
#include "Arduino.h"
#include "gpio.h"
#include "timer.h"
#include "xio_switch.h"
#include "xtmrctr.h"
#include "xsysmon.h"

static uint64_t clk = 4294967296ULL - 5000;	/* 50 us before the first counter wrap */
static unsigned step = 7, msr = 2, level[20], dir[20], route[20], per[6], high[6];
unsigned XTmrCtr_GetTimerCounterReg(unsigned b, int n) { (void)b; (void)n; return (unsigned)(clk += step); }
int XTmrCtr_Initialize(XTmrCtr *t, int i) { (void)t; (void)i; return 0; }
void XTmrCtr_SetOptions(XTmrCtr *t, int n, int o) { (void)t; (void)n; (void)o; }
void XTmrCtr_Start(XTmrCtr *t, int n) { (void)t; (void)n; }
unsigned mfmsr(void) { return msr; }
void microblaze_enable_interrupts(void) { msr |= 2; }
void microblaze_disable_interrupts(void) { msr &= ~2u; }
void init_io_switch(void) {}
void set_pin(int p, unsigned char t) { route[p] = t; }
gpio gpio_open(unsigned p) { route[p] = 0; return (int)p; }
void gpio_set_direction(gpio g, unsigned d) { dir[g] = d; }
int gpio_read(gpio g) { return (int)level[g]; }
void gpio_write(gpio g, unsigned v) { level[g] = v; }
timer timer_open_device(unsigned d) { return (int)d; }
void timer_pwm_generate(timer t, unsigned p, unsigned h) { per[t] = p + 2; high[t] = h + 2; }
void timer_pwm_stop(timer t) { per[t] = 0; }
XSysMon_Config *XSysMon_LookupConfig(int i) { static XSysMon_Config c; (void)i; return &c; }
int XSysMon_CfgInitialize(XSysMon *s, XSysMon_Config *c, unsigned b) { (void)s; (void)c; (void)b; return 0; }
unsigned XSysMon_GetStatus(XSysMon *s) { (void)s; return 1; }
unsigned short XSysMon_GetAdcData(XSysMon *s, int ch) { (void)s; return ch == 16 + 9 ? 0xFFF0 : 0x8000; }

static void check_delay(uint32_t ms)
{
	uint64_t c0 = clk;
	uint32_t u0 = micros(), m0 = millis();
	delay(ms);
	uint64_t us = (clk - c0) / 100;
	assert(us >= (uint64_t)ms * 1000 && us < (uint64_t)ms * 1000 + 1000);
	uint32_t du = micros() - u0, dm = millis() - m0;
	assert(du + 20 >= ms * 1000U && du < ms * 1000U + 1000);
	assert(dm + 1 >= ms && dm <= ms + 1);
}

int main(void)
{
	init();
	micros();
	check_delay(1);			/* across the counter wrap */
	step = 5003;
	check_delay(50000);		/* longer than one wrap (42.9 s) */
	for (int i = 0; i < 120; i++) check_delay(40000);	/* past the wrap of micros(), 71 min */
	assert(msr & 2);
	msr = 0; micros(); millis(); assert(!(msr & 2)); msr = 2;	/* stays off in a handler */

	digitalWrite(13, HIGH); assert(level[13] == 0);		/* no pinMode yet */
	pinMode(13, OUTPUT); digitalWrite(13, HIGH); assert(level[13] == 1 && dir[13] == GPIO_OUT);
	pinMode(7, INPUT_PULLUP); assert(dir[7] == GPIO_IN);
	analogWrite(3, 64); analogWrite(5, 128);		/* two pins at the same time */
	assert(route[3] == 0x10 && route[5] == 0x11 && per[0] == 100000 && per[1] == 100000);
	assert(high[0] == 25098 && high[1] == 50196);
	digitalWrite(3, HIGH); assert(route[3] == 0 && per[0] == 0 && level[3] == 1 && per[1]);
	analogWrite(5, 0); assert(route[5] == 0 && level[5] == 0 && per[1] == 0);
	analogWrite(5, 255); assert(level[5] == 1);
	analogWrite(11, 200); assert(route[11] == 0 && level[11] == 1);
	analogWriteResolution(16);
	for (uint32_t v = 1; v < 65535; v++) { analogWrite(3, v); assert(high[0] >= 2 && high[0] < 100000); }
	assert(analogRead(A1) == 1023 && analogRead(1) == 1023 && analogRead(A0) == 512 && analogRead(6) == 0);
	puts("OK");
	return 0;
}
