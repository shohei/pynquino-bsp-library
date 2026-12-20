/* Stand-in for the PYNQ BSP header, for host_test.sh */
#pragma once
typedef int gpio;
#define GPIO_OUT 0
#define GPIO_IN 1
gpio gpio_open(unsigned p);void gpio_set_direction(gpio,unsigned);int gpio_read(gpio);void gpio_write(gpio,unsigned);
