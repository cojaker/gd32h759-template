#ifndef SYS_TICK_H
#define SYS_TICK_H

#include <stdint.h>
#include "gd32h7xx.h"

/* configure systick */
void Systick_Int(void);
/* delay a time in seconds */
void Delay_S(uint32_t count);
/* delay a time in milliseconds */
void Delay_Ms(uint32_t count);
/* delay a time in microsecond */
void Delay_Us(uint32_t count);
/* delay decrement */
void Delay_Decrement(void);
/* Delay a time in microsecond */
void SysTick_Delay_Us( __IO uint32_t us);
/* Delay a time in milliseconds */
void SysTick_Delay_Ms( __IO uint32_t ms);
#endif /* SYS_TICK_H */
