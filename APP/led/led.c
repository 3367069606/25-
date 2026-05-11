#include "led.h"

/*******************************************************************************
* 函 数 名         : LED_Init
* 函数功能		   : LED初始化函数
* 输    入         : 无
* 输    出         : 无
*******************************************************************************/
//void LED_Init()
//{
//	GPIO_InitTypeDef GPIO_InitStructure;//定义结构体变量
//	
//	RCC_APB2PeriphClockCmd(LED_PORT_RCC,ENABLE);
//	
//	GPIO_InitStructure.GPIO_Pin=LED_PIN;  //选择你要设置的IO口
//	GPIO_InitStructure.GPIO_Mode=GPIO_Mode_Out_PP;	 //设置推挽输出模式
//	GPIO_InitStructure.GPIO_Speed=GPIO_Speed_50MHz;	  //设置传输速率
//	GPIO_Init(LED_PORT,&GPIO_InitStructure); 	   /* 初始化GPIO */
//	
//	GPIO_SetBits(LED_PORT,LED_PIN);   //将LED端口拉高，熄灭所有LED
//}


/******************************************************************************************/
/**
 * @brief       初始化LED相关IO口，并使能时钟
 * @param       无
 * @retval      无
 */
void led_init(void)
{
    GPIO_InitTypeDef GPIO_InitStructure;
    
    /* 使能GPIO时钟 */
    RCC_APB2PeriphClockCmd(LED0_GPIO_CLK | LED1_GPIO_CLK, ENABLE);

    /* 配置LED0引脚 */
    GPIO_InitStructure.GPIO_Pin = LED0_GPIO_PIN;
    GPIO_InitStructure.GPIO_Mode = GPIO_Mode_Out_PP;      // 推挽输出
    GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;     // 50MHz速度
    GPIO_Init(LED0_GPIO_PORT, &GPIO_InitStructure);
    
    /* 配置LED1引脚 */
    GPIO_InitStructure.GPIO_Pin = LED1_GPIO_PIN;
    GPIO_Init(LED1_GPIO_PORT, &GPIO_InitStructure);
    
    /* 关闭LED */
    GPIO_SetBits(LED0_GPIO_PORT, LED0_GPIO_PIN);  // LED0关闭
    GPIO_SetBits(LED1_GPIO_PORT, LED1_GPIO_PIN);  // LED1关闭
}

//==========================================================================//

DAC_InitTypeDef  DAC_InitStructure;

void Dac_Init(void)
{
    GPIO_InitTypeDef GPIO_InitStructure;
    
    // 1. 使能GPIOA和DAC时钟
    RCC_APB2PeriphClockCmd(RCC_APB2Periph_GPIOA, ENABLE);
    RCC_APB1PeriphClockCmd(RCC_APB1Periph_DAC, ENABLE);

    // 2. 配置PA4/PA5为模拟输入模式
    GPIO_InitStructure.GPIO_Pin = GPIO_Pin_4 | GPIO_Pin_5;
    GPIO_InitStructure.GPIO_Mode = GPIO_Mode_AIN;  // 模拟输入模式
    GPIO_Init(GPIOA, &GPIO_InitStructure);

    // 3. 配置DAC通道1
    DAC_InitStructure.DAC_Trigger = DAC_Trigger_None;        // 不使用触发
    DAC_InitStructure.DAC_WaveGeneration = DAC_WaveGeneration_None; // 不产生波形
    DAC_InitStructure.DAC_OutputBuffer = DAC_OutputBuffer_Disable; // 禁用输出缓冲
    
    DAC_Init(DAC_Channel_1, &DAC_InitStructure);
    DAC_Init(DAC_Channel_2, &DAC_InitStructure);

    // 4. 使能DAC通道
    DAC_Cmd(DAC_Channel_1, ENABLE);
    DAC_Cmd(DAC_Channel_2, ENABLE);

    // 5. 初始化输出为0V
    DAC_SetChannel1Data(DAC_Align_12b_R, 0);
    DAC_SetChannel2Data(DAC_Align_12b_R, 0);
}

void Dac1_Set_Vol(uint16_t vol)
{
    float temp = (float)vol * 4096 / 3300.0;
    if (temp > 4095) temp = 4095;
    DAC_SetChannel1Data(DAC_Align_12b_R, (uint32_t)temp);
}

void Dac2_Set_Vol(uint16_t vol)
{
    float temp = (float)vol * 4096 / 3300.0;
    if (temp > 4095) temp = 4095;
    DAC_SetChannel2Data(DAC_Align_12b_R, (uint32_t)temp);
}



