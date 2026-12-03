#ifndef _TIMER_H_
#define _TIMER_H_

#include "gd32h7xx.h"

#define TASK_MAX 4	//最大任务数

typedef struct{
	void (*task)(void);	//任务函数
	uint16_t period;	//任务周期(ms)
	uint16_t count;		//剩余时间(ms)
}task_struct;

void TIMER_Config(void);
void TIMER_Task_Add(void (*task)(void),uint16_t period_ms);
void TIMER_Task_Run(void);

#endif
