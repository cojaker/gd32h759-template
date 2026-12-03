#include "pwm.h"
#include "gd32h7xx_timer.h"

//TIMER40 的时基由 TIMER_Config() 统一配置（1ms 周期，对应 1kHz），此处只配置输出通道 1
void PWM_Config(void){
	//1、时钟与 GPIO 复用
	rcu_periph_clock_enable(RCU_GPIOD);
	rcu_periph_clock_enable(RCU_TIMER40);
	
	gpio_af_set(GPIOD,GPIO_AF_0,GPIO_PIN_11);
	gpio_mode_set(GPIOD,GPIO_MODE_AF,GPIO_PUPD_NONE,GPIO_PIN_11);
	gpio_output_options_set(GPIOD,GPIO_OTYPE_PP,GPIO_OSPEED_100_220MHZ,GPIO_PIN_11);
	
	//2、通道配置（预分频与周期已由 TIMER_Config 设定，这里不再修改）
	timer_oc_parameter_struct ocpara;
	ocpara.outputstate = TIMER_CCX_ENABLE;//通道输出使能
	ocpara.ocpolarity = TIMER_OC_POLARITY_HIGH;//输出极性高电平
	ocpara.ocidlestate = TIMER_OC_IDLE_STATE_LOW;//空闲时输出低电平
	timer_channel_output_config(TIMER40,TIMER_CH_1,&ocpara);
	
	//3、PWM 模式与初始占空比
	timer_channel_output_mode_config(TIMER40,TIMER_CH_1,TIMER_OC_MODE_PWM0);//PWM模式0
	timer_channel_output_pulse_value_config(TIMER40,TIMER_CH_1,0);//占空比 0%
	timer_channel_output_shadow_config(TIMER40,TIMER_CH_1,TIMER_OC_SHADOW_ENABLE);//使能影子寄存器
}
