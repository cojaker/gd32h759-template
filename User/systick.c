#include "gd32h7xx.h"
#include "systick.h"

volatile static uint32_t delay;

/*!
    \brief      systick初始化配置
    \param[in]  none
    \param[out] none
    \retval     none
*/
void Systick_Int(void)
{
    /* SystemCoreClock / 1000    1ms中断一次
	 * SystemCoreClock / 100000	 10us中断一次
	 * SystemCoreClock / 1000000 1us中断一次
	 */
    /* setup systick timer for 1000Hz interrupts */
    if (SysTick_Config(SystemCoreClock / 1000000)){
        /* capture error */
        while (1){
        }
    }
    /* configure the systick handler priority */
    NVIC_SetPriority(SysTick_IRQn, 0x00U);
}

/*!
    \brief      1s级延时程序
    \param[in]  count: 计数总时长，单位秒
    \param[out] none
    \retval     none
*/
void Delay_S(uint32_t count)
{
    Delay_Ms(count*1000);
}

/*!
    \brief      1ms级延时程序
    \param[in]  count: 计数总时长，单位毫秒
    \param[out] none
    \retval     none
*/
void Delay_Ms(uint32_t count)
{
    delay = count;
    if (SysTick_Config(SystemCoreClock / 1000)){
        /* 配置错误 */
        while (1);
    }
    /* 配置 systick 中断优先级 */
    NVIC_SetPriority(SysTick_IRQn, 0x00U);
    while(0U != delay){
    }
}

/*!
    \brief      us级延时程序
    \param[in]  count: 计数总时长，单位微秒
    \param[out] none
    \retval     none
*/
void Delay_Us(uint32_t count)
{
    delay = count;
    if (SysTick_Config(SystemCoreClock / 1000000))
    {
        /* 配置错误 */
        while (1);
    }
    /* 配置 systick 中断优先级 */
    NVIC_SetPriority(SysTick_IRQn, 0x00U);
    while(0U != delay);
}

/*!
    \brief      计数递减函数
    \param[in]  none
    \param[out] none
    \retval     none
*/
void Delay_Decrement(void)
{
    if (0U != delay)
    {
        delay--;
    }
}

// couter 减1的时间 等于 1/systick_clk
// 当counter 从 reload 的值减小到0的时候，为一个循环，如果开启了中断则执行中断服务程序，
// 同时 CTRL 的 countflag 位会置1
// 这一个循环的时间为 reload * (1/systick_clk)
/**
  * @brief  us延时程序
  * @param  us：计数总时长，单位微秒
  *	@note   使用软件查询的方式实现 （中断时间1u秒级/10u秒级）
  * @retval  无
  */
void SysTick_Delay_Us(__IO uint32_t us)
{
	uint32_t i;
    uint32_t temp_10us;
    uint32_t temp_us;
    temp_10us = us/10;
    temp_us = us%10;
    if(temp_10us)
    {
        SysTick_Config(SystemCoreClock/100000);
        for(i=0;i<temp_10us;i++)
        {
            // 当计数器的值减小到0的时候，CRTL寄存器的位16会置1	
            while( !((SysTick->CTRL)&(1<<16)) );
        }
        // 关闭SysTick定时器
        SysTick->CTRL &=~SysTick_CTRL_ENABLE_Msk;
    }
    if(temp_us)
    {
        SysTick_Config(SystemCoreClock/1000000);
        for(i=0;i<temp_us;i++)
        {
            // 当计数器的值减小到0的时候，CRTL寄存器的位16会置1	
            while( !((SysTick->CTRL)&(1<<16)) );
        }
        // 关闭SysTick定时器
        SysTick->CTRL &=~SysTick_CTRL_ENABLE_Msk;
    } 
}
/**
  * @brief  ms延时程序
  * @param  ms:计数总时长，单位毫秒
  *	@note   使用软件查询的方式实现 （中断时间毫秒级）
  * @retval  无
  */
void SysTick_Delay_Ms(__IO uint32_t ms)
{
	uint32_t i;	
	SysTick_Config(SystemCoreClock/1000);
	
	for(i=0;i<ms;i++)
	{
		// 当计数器的值减小到0的时候，CRTL寄存器的位16会置1
		// 当置1时，读取该位会清0
		while( !((SysTick->CTRL)&(1<<16)) );
	}
	// 关闭SysTick定时器
	SysTick->CTRL &=~ SysTick_CTRL_ENABLE_Msk;
}
/*********************************************END OF FILE**********************/
