#ifndef _led_H
#define _led_H

#include "system.h"

/*  LED时钟端口、引脚定义 */
#define LED_PORT 			GPIOC   
#define LED_PIN 			(GPIO_Pin_0|GPIO_Pin_1|GPIO_Pin_2|GPIO_Pin_3|GPIO_Pin_4|GPIO_Pin_5|GPIO_Pin_6|GPIO_Pin_7)
#define LED_PORT_RCC		RCC_APB2Periph_GPIOC


#define led1 PCout(0)
#define led2 PCout(1)
#define led3 PCout(2)





/******************************************************************************************/
/* 引脚定义 */

#define LED0_GPIO_PORT                  GPIOB
#define LED0_GPIO_PIN                   GPIO_Pin_5
#define LED0_GPIO_CLK                   RCC_APB2Periph_GPIOB

#define LED1_GPIO_PORT                  GPIOE
#define LED1_GPIO_PIN                   GPIO_Pin_5
#define LED1_GPIO_CLK                   RCC_APB2Periph_GPIOE

/******************************************************************************************/
/* LED端口定义 */
#define LED0(x)   do{ \
                    GPIO_WriteBit(LED0_GPIO_PORT, LED0_GPIO_PIN, (x) ? Bit_SET : Bit_RESET); \
                  }while(0)      /* LED0设置 */

#define LED1(x)   do{ \
                    GPIO_WriteBit(LED1_GPIO_PORT, LED1_GPIO_PIN, (x) ? Bit_SET : Bit_RESET); \
                  }while(0)      /* LED1设置 */

/* LED取反定义 */
#define LED0_TOGGLE()   do{ \
                         if(GPIO_ReadOutputDataBit(LED0_GPIO_PORT, LED0_GPIO_PIN) == Bit_SET) \
                             GPIO_ResetBits(LED0_GPIO_PORT, LED0_GPIO_PIN); \
                         else \
                             GPIO_SetBits(LED0_GPIO_PORT, LED0_GPIO_PIN); \
                       }while(0)  /* 翻转LED0 */

#define LED1_TOGGLE()   do{ \
                         if(GPIO_ReadOutputDataBit(LED1_GPIO_PORT, LED1_GPIO_PIN) == Bit_SET) \
                             GPIO_ResetBits(LED1_GPIO_PORT, LED1_GPIO_PIN); \
                         else \
                             GPIO_SetBits(LED1_GPIO_PORT, LED1_GPIO_PIN); \
                       }while(0)  /* 翻转LED1 */

											 
/* LED亮灭控制宏 */
#define LED0_ON()       GPIO_ResetBits(LED0_GPIO_PORT, LED0_GPIO_PIN)   // LED0亮
#define LED0_OFF()      GPIO_SetBits(LED0_GPIO_PORT, LED0_GPIO_PIN)     // LED0灭

#define LED1_ON()       GPIO_ResetBits(LED1_GPIO_PORT, LED1_GPIO_PIN)   // LED1亮
#define LED1_OFF()      GPIO_SetBits(LED1_GPIO_PORT, LED1_GPIO_PIN)     // LED1灭

											 

//void LED_Init(void);
void led_init(void);

void Dac_Init(void);
void Dac1_Set_Vol(uint16_t vol);
void Dac2_Set_Vol(uint16_t vol);
											 

#endif
