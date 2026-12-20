/* Stand-in for the PYNQ BSP header, for host_test.sh */
#pragma once
enum{PWM0=0x10};
void set_pin(int,unsigned char);void init_io_switch(void);
