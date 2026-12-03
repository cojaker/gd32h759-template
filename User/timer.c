#include "timer.h"

static volatile uint8_t slice_flag = 0;	//1ms 时间片到达标志
static task_struct task_list[TASK_MAX];	//时间片任务表
static uint8_t task_count = 0;		//已注册任务数

//获取 TIMER40 的输入时钟：APB2 分频为 1 或 2 时等于 AHB，否则为 APB2 的 2 倍
static uint32_t TIMER_Clock_Get(void){
	uint32_t ahb = rcu_clock_freq_get(CK_AHB);
	uint32_t apb2 = rcu_clock_freq_get(CK_APB2);
	
	if((apb2 == ahb) || (apb2 * 2 == ahb)){
		return ahb;
	}
	return apb2 * 2;
}

//配置 TIMER40（32 位通用定时器，挂在 APB2）为 1ms 更新中断
void TIMER_Config(){
	timer_parameter_struct tp;
	
	rcu_periph_clock_enable(RCU_TIMER40);//打开定时器时钟
	
	timer_deinit(TIMER40);//重置定时器
	timer_struct_para_init(&tp);//初始化定时器参数结构体
	tp.prescaler = (uint16_t)(TIMER_Clock_Get() / 1000000 - 1);//计数频率 1MHz
	tp.alignedmode = TIMER_COUNTER_EDGE;//边沿对齐模式
	tp.counterdirection = TIMER_COUNTER_UP;//计数方向：向上计数
	tp.period = 1000 - 1;//计满 1000 个 1us
	tp.clockdivision = TIMER_CKDIV_DIV1;//时钟分频：1
	tp.repetitioncounter = 0;//重复计数：0

	timer_init(TIMER40,&tp);//初始化定时器
	
	timer_interrupt_enable(TIMER40,TIMER_INT_UP);//使能更新中断
	nvic_irq_enable(TIMER40_IRQn,2,0);//配置优先级
	
	timer_enable(TIMER40);//使能定时器
}

//注册时间片任务，period_ms 为执行周期
void TIMER_Task_Add(void (*task)(void),uint16_t period_ms){
	if(task_count >= TASK_MAX){
		return;
	}
	task_list[task_count].task = task;//任务函数
	task_list[task_count].period = period_ms;//任务周期
	task_list[task_count].count = period_ms;//剩余时间
	task_count++;
}

//在 while(1) 中调用，执行所有到期任务
void TIMER_Task_Run(){
	uint8_t i;
	
	if(0 == slice_flag){
		return;
	}
	slice_flag = 0;
	
	for(i = 0; i < task_count; i++){
		if(task_list[i].count > 0){
			task_list[i].count--;
		}
		if(0 == task_list[i].count){
			task_list[i].count = task_list[i].period;
			task_list[i].task();
		}
	}
}

//1ms 更新中断：置位时间片标志
void TIMER40_IRQHandler(){
	if(timer_interrupt_flag_get(TIMER40,TIMER_INT_FLAG_UP) != RESET){
		timer_interrupt_flag_clear(TIMER40,TIMER_INT_FLAG_UP);
		slice_flag = 1;
	}
}
