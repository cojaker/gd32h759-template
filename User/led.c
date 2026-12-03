#include "led.h"

void LED_Config(){
	
	rcu_periph_clock_enable(RCU_GPIOD);
	
	gpio_mode_set(GPIOD,GPIO_MODE_OUTPUT,GPIO_PUPD_NONE,GPIO_PIN_11);
	gpio_output_options_set(GPIOD,GPIO_OTYPE_PP,GPIO_OSPEED_100_220MHZ,GPIO_PIN_11);
	gpio_bit_set(GPIOD,GPIO_PIN_11);
	
	




}