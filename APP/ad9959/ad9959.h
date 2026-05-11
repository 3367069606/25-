#ifndef _AD9959_H
#define _AD9959_H

#include "system.h"

///*  LED时钟端口、引脚定义 */
//#define LED_PORT 			GPIOC   
//#define LED_PIN 			(GPIO_Pin_0|GPIO_Pin_1|GPIO_Pin_2|GPIO_Pin_3|GPIO_Pin_4|GPIO_Pin_5|GPIO_Pin_6|GPIO_Pin_7)
//#define LED_PORT_RCC		RCC_APB2Periph_GPIOC


//#define led1 PCout(0)
//#define led2 PCout(1)
//#define led3 PCout(2)

#define Sweep_Fre		0	// 扫频
#define Sweep_Phase		1	// 扫相
#define Sweep_Amp		2	// 扫幅

/***************************通道寄存器地址宏定义**************************************/
#define CSR 	0x00		/* 通道选择寄存器 */
#define FR1 	0x01		/* 功能寄存器1 */
#define FR2 	0x02		/* 功能寄存器2 */
#define CFR 	0x03		/* 通道功能寄存器 */
#define CFTW0 	0x04		/* 32位通道频率转换字寄存器 */
#define CPOW0 	0x05		/* 14位通道相位转换字寄存器 */
#define ACR 	0x06		/* 幅度控制寄存器 */
#define SRR 	0x07		/* 线性扫描定时器 */
#define RDW 	0x08		/* 线性向上扫描定时器 */
#define FDW 	0x09		/* 线性向下扫描定时器 */

/*********************************引脚声明*********************************************/
//#define ad9959_P0_l      	HAL_GPIO_WritePin(GPIOF, GPIO_PIN_15, GPIO_PIN_RESET)
//#define ad9959_P0_h     	HAL_GPIO_WritePin(GPIOF, GPIO_PIN_15, GPIO_PIN_SET)
//#define ad9959_P0_t     	HAL_GPIO_TogglePin(GPIOF, GPIO_PIN_15)
//#define ad9959_P1_l      	HAL_GPIO_WritePin(GPIOF, GPIO_PIN_14, GPIO_PIN_RESET)
//#define ad9959_P1_h     	HAL_GPIO_WritePin(GPIOF, GPIO_PIN_14, GPIO_PIN_SET)
//#define ad9959_P1_t     	HAL_GPIO_TogglePin(GPIOF, GPIO_PIN_14)
//#define ad9959_P2_l      	HAL_GPIO_WritePin(GPIOF, GPIO_PIN_13, GPIO_PIN_RESET)
//#define ad9959_P2_h     	HAL_GPIO_WritePin(GPIOF, GPIO_PIN_13, GPIO_PIN_SET)
//#define ad9959_P2_t     	HAL_GPIO_TogglePin(GPIOF, GPIO_PIN_13)
//#define ad9959_P3_l      	HAL_GPIO_WritePin(GPIOF, GPIO_PIN_12, GPIO_PIN_RESET)
//#define ad9959_P3_h     	HAL_GPIO_WritePin(GPIOF, GPIO_PIN_12, GPIO_PIN_SET)
//#define ad9959_P3_t     	HAL_GPIO_TogglePin(GPIOF, GPIO_PIN_12)


//#define ad9959_CS_l      	HAL_GPIO_WritePin(GPIOF, GPIO_PIN_7, GPIO_PIN_RESET)
//#define ad9959_CS_h     	HAL_GPIO_WritePin(GPIOF, GPIO_PIN_7, GPIO_PIN_SET)
//#define ad9959_UD_l      	HAL_GPIO_WritePin(GPIOF, GPIO_PIN_6, GPIO_PIN_RESET)
//#define ad9959_UD_h     	HAL_GPIO_WritePin(GPIOF, GPIO_PIN_6, GPIO_PIN_SET)
//#define ad9959_CLK_l      	HAL_GPIO_WritePin(GPIOF, GPIO_PIN_5, GPIO_PIN_RESET)
//#define ad9959_CLK_h     	HAL_GPIO_WritePin(GPIOF, GPIO_PIN_5, GPIO_PIN_SET)
//#define ad9959_SD0_l      	HAL_GPIO_WritePin(GPIOF, GPIO_PIN_4, GPIO_PIN_RESET)
//#define ad9959_SD0_h     	HAL_GPIO_WritePin(GPIOF, GPIO_PIN_4, GPIO_PIN_SET)
//#define ad9959_SD1_l      	HAL_GPIO_WritePin(GPIOF, GPIO_PIN_3, GPIO_PIN_RESET)
//#define ad9959_SD1_h     	HAL_GPIO_WritePin(GPIOF, GPIO_PIN_3, GPIO_PIN_SET)
//#define ad9959_SD2_l      	HAL_GPIO_WritePin(GPIOF, GPIO_PIN_2, GPIO_PIN_RESET)
//#define ad9959_SD2_h     	HAL_GPIO_WritePin(GPIOF, GPIO_PIN_2, GPIO_PIN_SET)
//#define ad9959_SD3_l      	HAL_GPIO_WritePin(GPIOF, GPIO_PIN_1, GPIO_PIN_RESET)
//#define ad9959_SD3_h     	HAL_GPIO_WritePin(GPIOF, GPIO_PIN_1, GPIO_PIN_SET)
//#define ad9959_RST_l      	HAL_GPIO_WritePin(GPIOF, GPIO_PIN_0, GPIO_PIN_RESET)
//#define ad9959_RST_h     	HAL_GPIO_WritePin(GPIOF, GPIO_PIN_0, GPIO_PIN_SET)

//#define ad9959_PDC_l      	HAL_GPIO_WritePin(GPIOE, GPIO_PIN_0, GPIO_PIN_RESET)
//#define ad9959_PDC_h     	HAL_GPIO_WritePin(GPIOE, GPIO_PIN_0, GPIO_PIN_SET)


// P0-P3 控制引脚
#define ad9959_P0_l      GPIO_ResetBits(GPIOF, GPIO_Pin_15)
#define ad9959_P0_h      GPIO_SetBits(GPIOF, GPIO_Pin_15)
#define ad9959_P0_t      GPIO_WriteBit(GPIOF, GPIO_Pin_15, (BitAction)(1 - GPIO_ReadOutputDataBit(GPIOF, GPIO_Pin_15)))

#define ad9959_P1_l      GPIO_ResetBits(GPIOF, GPIO_Pin_14)
#define ad9959_P1_h      GPIO_SetBits(GPIOF, GPIO_Pin_14)
#define ad9959_P1_t      GPIO_WriteBit(GPIOF, GPIO_Pin_14, (BitAction)(1 - GPIO_ReadOutputDataBit(GPIOF, GPIO_Pin_14)))

#define ad9959_P2_l      GPIO_ResetBits(GPIOF, GPIO_Pin_13)
#define ad9959_P2_h      GPIO_SetBits(GPIOF, GPIO_Pin_13)
#define ad9959_P2_t      GPIO_WriteBit(GPIOF, GPIO_Pin_13, (BitAction)(1 - GPIO_ReadOutputDataBit(GPIOF, GPIO_Pin_13)))

#define ad9959_P3_l      GPIO_ResetBits(GPIOF, GPIO_Pin_12)
#define ad9959_P3_h      GPIO_SetBits(GPIOF, GPIO_Pin_12)
#define ad9959_P3_t      GPIO_WriteBit(GPIOF, GPIO_Pin_12, (BitAction)(1 - GPIO_ReadOutputDataBit(GPIOF, GPIO_Pin_12)))

// 控制信号引脚
#define ad9959_CS_l      GPIO_ResetBits(GPIOF, GPIO_Pin_7)
#define ad9959_CS_h      GPIO_SetBits(GPIOF, GPIO_Pin_7)
#define ad9959_UD_l      GPIO_ResetBits(GPIOF, GPIO_Pin_6)
#define ad9959_UD_h      GPIO_SetBits(GPIOF, GPIO_Pin_6)
#define ad9959_CLK_l     GPIO_ResetBits(GPIOF, GPIO_Pin_5)
#define ad9959_CLK_h     GPIO_SetBits(GPIOF, GPIO_Pin_5)

// 数据线
#define ad9959_SD0_l     GPIO_ResetBits(GPIOF, GPIO_Pin_4)
#define ad9959_SD0_h     GPIO_SetBits(GPIOF, GPIO_Pin_4)
#define ad9959_SD1_l     GPIO_ResetBits(GPIOF, GPIO_Pin_3)
#define ad9959_SD1_h     GPIO_SetBits(GPIOF, GPIO_Pin_3)
#define ad9959_SD2_l     GPIO_ResetBits(GPIOF, GPIO_Pin_2)
#define ad9959_SD2_h     GPIO_SetBits(GPIOF, GPIO_Pin_2)
#define ad9959_SD3_l     GPIO_ResetBits(GPIOF, GPIO_Pin_1)
#define ad9959_SD3_h     GPIO_SetBits(GPIOF, GPIO_Pin_1)

// 复位引脚
#define ad9959_RST_l     GPIO_ResetBits(GPIOF, GPIO_Pin_0)
#define ad9959_RST_h     GPIO_SetBits(GPIOF, GPIO_Pin_0)

// PDC引脚 (GPIOE)
#define ad9959_PDC_l     GPIO_ResetBits(GPIOE, GPIO_Pin_0)
#define ad9959_PDC_h     GPIO_SetBits(GPIOE, GPIO_Pin_0)


/*******************************外部函数声明*******************************************/
extern void ad9959_gpio_init(void);
extern void ad9959_init(void);
extern void IO_update(void);
extern void AD9959_WriteData(uint8_t reg, uint8_t DataNumber, uint8_t *Data);
extern void AD9959_Get_CFTW0_Data(double fre, uint8_t *CFTW0_Data);
extern void AD9959_Get_CPOW0_Data(int phase, uint8_t *CPOW0_Data);
extern void AD9959_Get_ACR_Data(uint16_t amp, uint8_t *ACR_Data);
extern void ad9959_channel_sel_enable(uint8_t ch);
extern void ad9959_set_signal_out(uint8_t ch, double fre, uint16_t phase, uint16_t amp);
extern void ad9959_sweep_frequency(uint8_t ch, double fre1, double fre2, double rdw, double fdw, uint16_t phase, uint16_t amp);
extern void ad9959_sweep_phase(uint8_t ch, double fre, uint16_t phase1, uint16_t phase2, uint16_t rdw, uint16_t fdw, uint16_t amp);
extern void ad9959_sweep_amplitude(uint8_t ch, double fre, uint16_t phase, uint16_t amp1, uint16_t amp2, uint16_t rdw, uint16_t fdw);







#endif




