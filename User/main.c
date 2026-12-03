#include "gd32h7xx.h"
#include "led.h"
#include "key.h"
#include "usart.h"
#include "timer.h"
#include "sdram.h"

static uint8_t led_flag = 0;

//LED1 每执行一次翻转一次
void LED_Task(void){
	led_flag = !led_flag;
	LED1(led_flag);
}

int main(void)
{ 
  nvic_priority_group_set(NVIC_PRIGROUP_PRE1_SUB3);
	LED_Config();
	USART_Config();
	TIMER_Config();
	SDRAM_Config();//SDRAM 初始化（EXMC）
	
	TIMER_Task_Add(LED_Task,500);//LED 每 500ms 翻转一次
	
	LED1(0);
	
	SDRAM_Test();//上电做一次读写自检，结果从 USART0 输出
	while(1){
		TIMER_Task_Run();//执行到期的时间片任务
	}
	
	
}
