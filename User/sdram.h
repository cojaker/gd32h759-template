#ifndef _SDRAM_H_
#define _SDRAM_H_

#include "gd32h7xx.h"

#define SDRAM_BASE_ADDR		((uint32_t)0xC0000000)//EXMC 的 SDRAM 设备0 映射起始地址
#define SDRAM_SIZE_BYTE		(32 * 1024 * 1024)//IS42S16160J：16M x 16bit = 32MB

void SDRAM_Config(void);
void SDRAM_Test(void);

#endif