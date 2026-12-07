#include "touch.h"
#include "i2c_soft.h"
#include "usart.h"

//GT1158 触摸：RST=PB1，INT=PH6，SCL=PH7，SDA=PH8
#define TOUCH_RST_PORT	GPIOB
#define TOUCH_RST_PIN	GPIO_PIN_1
#define TOUCH_INT_PORT	GPIOH
#define TOUCH_INT_PIN	GPIO_PIN_6

//汇顶 GT9xx 系列寄存器
#define GT_REG_ID		0x8140U	//产品 ID，4 字节
#define GT_REG_STATUS	0x814EU	//bit7 数据就绪，bit3~0 触点数
#define GT_REG_POINT	0x8150U	//第一个触点数据，8 字节

static uint8_t touch_addr = 0;//探测成功后记录实际地址

//粗略软件延时，复位时序只要求最小值
static void TOUCH_Delay(volatile uint32_t count){
	while(count--){
		__NOP();
	}
}

static void TOUCH_Gpio_Init(void){
	rcu_periph_clock_enable(RCU_GPIOB);
	rcu_periph_clock_enable(RCU_GPIOH);

	//RST 推挽输出，默认拉低
	gpio_mode_set(TOUCH_RST_PORT,GPIO_MODE_OUTPUT,GPIO_PUPD_NONE,TOUCH_RST_PIN);
	gpio_output_options_set(TOUCH_RST_PORT,GPIO_OTYPE_PP,GPIO_OSPEED_100_220MHZ,TOUCH_RST_PIN);
	gpio_bit_reset(TOUCH_RST_PORT,TOUCH_RST_PIN);

	//INT 复位期间做输出，用来选择 I2C 地址
	gpio_mode_set(TOUCH_INT_PORT,GPIO_MODE_OUTPUT,GPIO_PUPD_NONE,TOUCH_INT_PIN);
	gpio_output_options_set(TOUCH_INT_PORT,GPIO_OTYPE_PP,GPIO_OSPEED_100_220MHZ,TOUCH_INT_PIN);
}

//完整复位时序：INT 电平在 RST 上升沿被芯片采样，决定 I2C 地址
static void TOUCH_Reset(uint8_t int_level){
	gpio_mode_set(TOUCH_INT_PORT,GPIO_MODE_OUTPUT,GPIO_PUPD_NONE,TOUCH_INT_PIN);
	if(int_level){
		gpio_bit_set(TOUCH_INT_PORT,TOUCH_INT_PIN);
	}else{
		gpio_bit_reset(TOUCH_INT_PORT,TOUCH_INT_PIN);
	}

	gpio_bit_reset(TOUCH_RST_PORT,TOUCH_RST_PIN);
	TOUCH_Delay(1200000);//约 10ms
	gpio_bit_set(TOUCH_RST_PORT,TOUCH_RST_PIN);
	TOUCH_Delay(1200000);

	//复位完成后 INT 改为输入，释放给芯片驱动
	gpio_mode_set(TOUCH_INT_PORT,GPIO_MODE_INPUT,GPIO_PUPD_PULLUP,TOUCH_INT_PIN);
	TOUCH_Delay(6000000);//约 50ms，等芯片启动完成
}

//读 4 字节产品 ID 判断该地址是否有芯片应答
static uint8_t TOUCH_Probe(uint8_t addr){
	uint8_t id[4] = {0};

	if(I2C_Soft_Read_Reg(addr,GT_REG_ID,id,4)){
		return 1;
	}
	//前两个字节必须是可打印字符，否则认为读到的不是 ID
	if(id[0] < 0x20U || id[0] > 0x7EU || id[1] < 0x20U || id[1] > 0x7EU){
		return 1;
	}

	usart_SendString(USART0,"touch id=");
	usart_SendByte(USART0,id[0]);
	usart_SendByte(USART0,id[1]);
	usart_SendByte(USART0,id[2]);
	usart_SendByte(USART0,id[3]);
	usart_SendString(USART0,"\r\n");
	return 0;
}

//触摸芯片初始化：两种复位电平各试一次，返回 0 表示成功
uint8_t TOUCH_Config(void){
	TOUCH_Gpio_Init();
	I2C_Soft_Init();

	//INT 低电平复位 → 期望地址 0x5D
	TOUCH_Reset(0);
	if(TOUCH_Probe(TOUCH_I2C_ADDR_5D) == 0){
		touch_addr = TOUCH_I2C_ADDR_5D;
		return 0;
	}

	//INT 高电平复位 → 期望地址 0x14
	TOUCH_Reset(1);
	if(TOUCH_Probe(TOUCH_I2C_ADDR_14) == 0){
		touch_addr = TOUCH_I2C_ADDR_14;
		return 0;
	}

	touch_addr = 0;
	return 1;
}

//读一个触点，返回 1 表示有按下，坐标通过指针带回
uint8_t TOUCH_Scan(uint16_t *x,uint16_t *y){
	uint8_t status = 0;
	uint8_t buf[8] = {0};
	uint8_t clear = 0;
	uint16_t rx;
	uint16_t ry;

	if(touch_addr == 0){
		return 0;
	}

	//状态寄存器：bit7 表示有新数据
	if(I2C_Soft_Read_Reg(touch_addr,GT_REG_STATUS,&status,1)){
		return 0;
	}
	if((status & 0x80U) == 0){
		return 0;
	}
	//触点数位 0 表示已抬手
	if((status & 0x0FU) == 0){
		I2C_Soft_Write_Reg(touch_addr,GT_REG_STATUS,&clear,1);
		return 0;
	}

	//GT1158 触点格式：[0..1]=X 低/高  [2..3]=Y 低/高  [4..5]=面积
	if(I2C_Soft_Read_Reg(touch_addr,GT_REG_POINT,buf,8)){
		I2C_Soft_Write_Reg(touch_addr,GT_REG_STATUS,&clear,1);
		return 0;
	}
	//读完必须写 0 清状态，否则不会再产生新数据
	I2C_Soft_Write_Reg(touch_addr,GT_REG_STATUS,&clear,1);

	rx = (uint16_t)(buf[0] | ((uint16_t)buf[1] << 8));
	ry = (uint16_t)(buf[2] | ((uint16_t)buf[3] << 8));

	//坐标范围与屏幕一致，越界做裁剪
	if(rx >= 480U){
		rx = 479U;
	}
	if(ry >= 272U){
		ry = 271U;
	}
	*x = rx;
	*y = ry;
	return 1;
}
