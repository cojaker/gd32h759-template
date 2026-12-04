#include "gd32h7xx.h"
#include "led.h"
#include "key.h"
#include "usart.h"
#include "timer.h"
#include "sdram.h"
#include "bsp_lcd_draw.h"
#include "bsp_lcd_display.h"

static uint8_t led_flag = 0;


static const uint8_t cn_text[] = {0,1,2,3,4,5,6,7};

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
	
	usart_SendString(USART0,"\r\n[1] usart ok\r\n");//能看到这句说明串口通了
	
	TIMER_Config();
	SDRAM_Config();
	usart_SendString(USART0,"[2] sdram init ok\r\n");//卡在这之前说明 SDRAM 初始化有问题
	//注：SDRAM_Test() 会写满 32MB 并冲掉显存，只在需要单独验证 SDRAM 时调用，不要放进上电流程
	

	
	TIMER_Task_Add(LED_Task,500);//LED1 每 500ms 翻转，用来判断 CPU 是否在跑
	LED1(0);
	
	LCD_Draw_Config();//图层0：TLI 初始化、清屏、开背光
	usart_SendString(USART0,"[3] lcd layer0 ok\r\n");//没有这句说明卡在 LCD 初始化（PLL2 等待）
	
	LCD_Layer1_Init();//图层1：ARGB1555 与图层0 做 Alpha 融合
	usart_SendString(USART0,"[4] layer1 ok\r\n");
	
	LCD_Select_Layer(1);
	Test_Fill_Full_Color(0x00000000);//图层1清为全透明
	Lcd_Display_String(20,20,400,40,24,"GD32H759 Layer1",LCD_COLOR_WHITE);
	Lcd_Display_Chinese_String(20,80,400,40,cn_text,8,LCD_COLOR_YELLOW);
	LCD_Select_Layer(0);
	
	usart_SendString(USART0,"[5] draw ok\r\n");
	
	while(1){
		TIMER_Task_Run();//执行到期的时间片任务
	}
}