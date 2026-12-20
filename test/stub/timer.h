/* Stand-in for the PYNQ BSP header, for host_test.sh */
#pragma once
typedef int timer;
timer timer_open_device(unsigned);void timer_pwm_generate(timer,unsigned,unsigned);void timer_pwm_stop(timer);
