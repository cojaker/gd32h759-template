#include "mpu.h"

//MPU 与缓存配置：把 SDRAM 开头 1MB 设为不可缓存，供 TLI 显存使用
//显存布局：图层0 在 0xC0000000，图层1 在 0xC0080000（偏移 512KB），均在 1MB 内
void MPU_Config(void){
	//1、配置区域1：基址 0xC0000000，大小 1MB
	//TEX=1、C=0、B=0 即 Normal 内存、内外都不可缓存，CPU 写入直达 SDRAM，TLI 能立即读到
	MPU->RBAR = ARM_MPU_RBAR(1,0xC0000000);
	MPU->RASR = ARM_MPU_RASR(0,ARM_MPU_AP_FULL,1,0,0,0,0,ARM_MPU_REGION_SIZE_1MB);

	//2、使能 MPU，未被区域覆盖的地址按默认内存映射访问
	ARM_MPU_Enable(MPU_CTRL_PRIVDEFENA_Msk);

	//3、使能内核缓存
	SCB_EnableICache();//指令缓存
	SCB_EnableDCache();//数据缓存
}