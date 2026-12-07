#ifndef _TOUCH_H_
#define _TOUCH_H_

#include "gd32h7xx.h"

#define TOUCH_I2C_ADDR_5D	0x5DU
#define TOUCH_I2C_ADDR_14	0x14U

uint8_t TOUCH_Config(void);
uint8_t TOUCH_Scan(uint16_t *x,uint16_t *y);

#endif
