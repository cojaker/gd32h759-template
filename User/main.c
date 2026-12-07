#include "gd32h7xx.h"
#include "led.h"
#include "key.h"
#include "usart.h"
#include "timer.h"
#include "sdram.h"
#include "mpu.h"
#include "bsp_lcd_draw.h"
#include "bsp_lcd_display.h"
#include "touch.h"

static uint8_t led_flag = 0;

//LED1 每执行一次翻转一次
void LED_Task(void){
	led_flag = !led_flag;
	LED1(led_flag);
}

int main(void)
{
	uint16_t tx;
	uint16_t ty;
	uint16_t last_x = 0;
	uint16_t last_y = 0;
	uint8_t pen_down = 0;

	MPU_Config();//最先执行：配好非缓存区与缓存，再访问 SDRAM
	nvic_priority_group_set(NVIC_PRIGROUP_PRE1_SUB3);
	LED_Config();
	USART_Config();

	usart_SendString(USART0,"\r\n[1] usart ok\r\n");

	TIMER_Config();
	SDRAM_Config();
	usart_SendString(USART0,"[2] sdram init ok\r\n");

	TIMER_Task_Add(LED_Task,500);//LED1 每 500ms 翻转，用来判断 CPU 是否在跑
	LED1(0);

	LCD_Draw_Config();//图层0：TLI 初始化、清屏为蓝色、开背光
	usart_SendString(USART0,"[3] lcd layer0 ok\r\n");

	LCD_Layer1_Init();//图层1：全屏 ARGB1555，与图层0 做 Alpha 融合
	usart_SendString(USART0,"[4] layer1 ok\r\n");

	LCD_Select_Layer(1);
	Test_Fill_Full_Color(0x00000000);//图层1清为全透明，作为触摸画布
	usart_SendString(USART0,"[5] canvas ok\r\n");

	if(TOUCH_Config() == 0){
		usart_SendString(USART0,"[6] touch ok\r\n");
	}else{
		usart_SendString(USART0,"[6] touch fail\r\n");
	}

	while(1){
		if(TOUCH_Scan(&tx,&ty)){
			if(pen_down){
				LCD_DrawLine(last_x,last_y,tx,ty,LCD_COLOR_WHITE);//相邻两点连线，轨迹才连续
			}else{
				LCD_DrawPixel(tx,ty,LCD_COLOR_WHITE);
			}
			last_x = tx;
			last_y = ty;
			pen_down = 1;
		}else{
			pen_down = 0;//抬手断开轨迹
		}

		TIMER_Task_Run();
	}
}
