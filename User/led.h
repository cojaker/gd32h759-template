#ifndef _LED_H_
#define _LED_H_

#include "gd32h7xx.h"

#define LED1(A) if(A) \
  gpio_bit_set(GPIOD,GPIO_PIN_11);\
	else \
	gpio_bit_reset(GPIOD,GPIO_PIN_11);

void LED_Config(void);
	
#endif