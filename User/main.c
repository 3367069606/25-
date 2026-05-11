#include "system.h"
#include "SysTick.h"
#include "led.h"//DAC
#include "usart.h"
#include "tftlcd.h"
#include "adc.h"
#include "timer.h"
#include "stdbool.h"
#include "stm32_dsp.h"
#include "math.h"
#include "beep.h"//扫频 
#include "ad9959.h"
#include "string.h"

// FFT通道
typedef enum 
{
    FFT_CHANNEL_1,
    // 其他通道
} EN_FFT_CHANNEL;

#define SAMPLE_RATE         185000  //采样率//
//#define SAMPLS_NUM        	256   //采样点数,FFT大小
#define SAMPLS_NUM        	1024   //采样点数,FFT大小
#define FFT_CHANNEL_1        0    //FFT通道选择

volatile unsigned short process_signal_flag = 0; //信号处理标志
float frequency1;  //FFT测得频率
//unsigned int shuju;

struct GlobalStruct 
{
    bool adc_finish_fg;
    // 其他成员
};

struct GlobalStruct global;  // 全局变量
unsigned short maxMagIndex = 0;// 最大幅值索引

u16 ADC_SourceData[SAMPLS_NUM];  // 存储实部或虚部
u32 FFT_SourceData[SAMPLS_NUM];  // 修改数据类型为// FFT输入数据（32位）
u32 FFT_OutData[SAMPLS_NUM/2];	 //fft输出序列
u32 FFT_Mag[SAMPLS_NUM/2] ;		   // 频谱幅值数据
//幅频特性序列（序号代表频率分量，值代表幅值大小。由于FFT的频谱结果是关于奈奎斯特频率对称的，所以只计算一半的点即可）

u32 adcmax;//采样最大值和最小值
u32 adcmin;
u16 flag=0;//


/***************************************************************************************************************************
*ADC初始化
****************************************************************************************************************************/
void ADC_GPIO_Configuration(void)
{
		GPIO_InitTypeDef GPIO_InitStructure;
	
		RCC_APB2PeriphClockCmd(RCC_APB2Periph_GPIOA, ENABLE);

		GPIO_InitStructure.GPIO_Pin = GPIO_Pin_1;	//PA1作为ADC输入
		GPIO_InitStructure.GPIO_Mode = GPIO_Mode_AIN;//模拟输入模式
		GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;
		GPIO_Init(GPIOA, &GPIO_InitStructure);	
}

void ADC_Init_Configuration(void)//ADC配置函数
{
		ADC_InitTypeDef  ADC_InitStructure;

		RCC_APB2PeriphClockCmd(RCC_APB2Periph_ADC1, ENABLE);
		RCC_ADCCLKConfig(RCC_PCLK2_Div4);//72M/4=18M
		ADC_DeInit(ADC1);
	
		// ADC参数配置
    ADC_InitStructure.ADC_Mode = ADC_Mode_Independent; //独立模式      
    ADC_InitStructure.ADC_ScanConvMode = DISABLE;     //单通道模式，非扫描模式
    ADC_InitStructure.ADC_ContinuousConvMode = DISABLE; //非连续转换
    ADC_InitStructure.ADC_ExternalTrigConv = ADC_ExternalTrigConv_T3_TRGO; //TIM3触发
    ADC_InitStructure.ADC_DataAlign = ADC_DataAlign_Right; //数据右对齐
    ADC_InitStructure.ADC_NbrOfChannel = 1;// 1个通道
		ADC_Init(ADC1, &ADC_InitStructure);

	  //配置通道1（PA1）的采样时间
		ADC_RegularChannelConfig(ADC1, ADC_Channel_1, 1, ADC_SampleTime_1Cycles5);//7.5
	  //7.5+12.5=20
	  //20*(1.0/18M)=1.1us
		ADC_DMACmd(ADC1, ENABLE);
		ADC_Cmd(ADC1, ENABLE);
	
	  //ADC校准
		ADC_ResetCalibration(ADC1);
		while(ADC_GetResetCalibrationStatus(ADC1));
		ADC_StartCalibration(ADC1);
		while(ADC_GetCalibrationStatus(ADC1));

		ADC_ExternalTrigConvCmd(ADC1, ENABLE); //使能外部触发
		//ADC_SoftwareStartConvCmd(ADC1, ENABLE);
}

/***************************************************************************************************************************
*TIM3触发ADC采集
****************************************************************************************************************************/

//void ADC_TIM3_Configuration(void) 
//{
//    TIM_TimeBaseInitTypeDef TIM_TimeBaseInitStructure; 
//    RCC_APB1PeriphClockCmd(RCC_APB1Periph_TIM3, ENABLE);
//	
//    // 实际频率：72,000,000 / 514 ≈ 140,077.82 Hz (误差0.056%)
//    TIM_TimeBaseInitStructure.TIM_Period = 256;      // 自动重装载值 (ARR)
//    TIM_TimeBaseInitStructure.TIM_Prescaler = 1;     // 预分频系数 (PSC)
//    TIM_TimeBaseInitStructure.TIM_ClockDivision = TIM_CKD_DIV1;
//    TIM_TimeBaseInitStructure.TIM_CounterMode = TIM_CounterMode_Up;
//    TIM_TimeBaseInit(TIM3, &TIM_TimeBaseInitStructure);
//    
//    TIM_SelectOutputTrigger(TIM3, TIM_TRGOSource_Update);
//    TIM_Cmd(TIM3, ENABLE);
//}

void ADC_TIM3_Configuration(void) 
{
    TIM_TimeBaseInitTypeDef TIM_TimeBaseInitStructure; 
    RCC_APB1PeriphClockCmd(RCC_APB1Periph_TIM3, ENABLE);
    
    // 实际采样率：72,000,000 / (1 × 389) ≈ 185,090 Hz（误差+0.05%）
    TIM_TimeBaseInitStructure.TIM_Period = 388;      // 自动重装载值 (ARR = 388)
    TIM_TimeBaseInitStructure.TIM_Prescaler = 0;     // 预分频系数 (PSC = 0)
    TIM_TimeBaseInitStructure.TIM_ClockDivision = TIM_CKD_DIV1;
    TIM_TimeBaseInitStructure.TIM_CounterMode = TIM_CounterMode_Up;
    TIM_TimeBaseInit(TIM3, &TIM_TimeBaseInitStructure);
    
    TIM_SelectOutputTrigger(TIM3, TIM_TRGOSource_Update); // 用更新事件触发ADC
    TIM_Cmd(TIM3, ENABLE);
}


/***************************************************************************************************************************
*DMA传输
****************************************************************************************************************************/
// DMA配置
void ADC_DMA_Configuration(void)
{
		DMA_InitTypeDef DMA_InitStructure;
	  NVIC_InitTypeDef NVIC_InitStructure;

		RCC_AHBPeriphClockCmd(RCC_AHBPeriph_DMA1,ENABLE);//AHB

		// DMA参数配置
		DMA_DeInit(DMA1_Channel1);
    DMA_InitStructure.DMA_PeripheralBaseAddr = (u32)&ADC1->DR; //外设地址
    DMA_InitStructure.DMA_MemoryBaseAddr = (u32)ADC_SourceData; // 内存地址
    DMA_InitStructure.DMA_DIR = DMA_DIR_PeripheralSRC;// 外设->内存
    DMA_InitStructure.DMA_BufferSize = SAMPLS_NUM; // 缓冲区大小，256点
    DMA_InitStructure.DMA_PeripheralInc = DMA_PeripheralInc_Disable; // 外设地址不自增
    DMA_InitStructure.DMA_MemoryInc = DMA_MemoryInc_Enable; // 内存地址递增
    DMA_InitStructure.DMA_PeripheralDataSize = DMA_PeripheralDataSize_HalfWord;
    DMA_InitStructure.DMA_MemoryDataSize = DMA_MemoryDataSize_HalfWord; 
    DMA_InitStructure.DMA_Mode = DMA_Mode_Circular;//扫描模式
    DMA_InitStructure.DMA_Priority = DMA_Priority_High; // 高优先级
    DMA_InitStructure.DMA_M2M = DMA_M2M_Disable; //硬件触发
    DMA_Init(DMA1_Channel1, &DMA_InitStructure);
    
		DMA_Cmd(DMA1_Channel1, ENABLE);//使能DMA	
		
		//DMA中断配置
		NVIC_InitStructure.NVIC_IRQChannel = DMA1_Channel1_IRQn;
		NVIC_InitStructure.NVIC_IRQChannelPreemptionPriority = 2;
		NVIC_InitStructure.NVIC_IRQChannelSubPriority	= 1;
		NVIC_InitStructure.NVIC_IRQChannelCmd = ENABLE;
		NVIC_Init(&NVIC_InitStructure);
    
		DMA_ClearITPendingBit(DMA1_IT_TC1);// 清除传输完成中断标志
		DMA_ITConfig(DMA1_Channel1,DMA1_IT_TC1,ENABLE);// 使能传输完成中断
}

//DMA中断//256点采集完成中断//50ms左右
void DMA1_Channel1_IRQHandler(void)
{
	if(DMA_GetITStatus(DMA1_IT_TC1) != RESET)
	{
		global.adc_finish_fg = true;// 设置ADC完成标志
		DMA_ClearITPendingBit(DMA1_IT_TC1);
	}
}

void Adc_Init(void)	
{
		ADC_GPIO_Configuration();   // 配置GPIO
	  ADC_Init_Configuration();   // 配置ADC
  	ADC_TIM3_Configuration();   // 配置TIM3触发
	  ADC_DMA_Configuration();    // 配置DMA传输
}

//=======================================================================================//


/* 引脚定义 */
#define KEY0_GPIO_PORT    GPIOE
#define KEY0_GPIO_PIN     GPIO_Pin_4
#define KEY0_RCC_CLK      RCC_APB2Periph_GPIOE

#define KEY1_GPIO_PORT    GPIOE
#define KEY1_GPIO_PIN     GPIO_Pin_3
#define KEY1_RCC_CLK      RCC_APB2Periph_GPIOE

#define WKUP_GPIO_PORT    GPIOA
#define WKUP_GPIO_PIN     GPIO_Pin_0
#define WKUP_RCC_CLK      RCC_APB2Periph_GPIOA

/* 读取按键值 */
#define KEY0        GPIO_ReadInputDataBit(KEY0_GPIO_PORT, KEY0_GPIO_PIN)
#define KEY1        GPIO_ReadInputDataBit(KEY1_GPIO_PORT, KEY1_GPIO_PIN)
#define WK_UP       GPIO_ReadInputDataBit(WKUP_GPIO_PORT, WKUP_GPIO_PIN)

/* 按键按下状态 */
#define KEY0_PRES   1
#define KEY1_PRES   2
#define WKUP_PRES   3

/* 按键初始化函数 */
void key_init(void)
{
    GPIO_InitTypeDef GPIO_InitStructure;
    
    /* 开启GPIO时钟 */
    RCC_APB2PeriphClockCmd(KEY0_RCC_CLK | KEY1_RCC_CLK | WKUP_RCC_CLK, ENABLE);
    
    /* KEY0配置: 上拉输入 */
    GPIO_InitStructure.GPIO_Pin = KEY0_GPIO_PIN;
    GPIO_InitStructure.GPIO_Mode = GPIO_Mode_IPU;  // 上拉输入
    GPIO_Init(KEY0_GPIO_PORT, &GPIO_InitStructure);
    
    /* KEY1配置: 上拉输入 */
    GPIO_InitStructure.GPIO_Pin = KEY1_GPIO_PIN;
    GPIO_Init(KEY1_GPIO_PORT, &GPIO_InitStructure);
    
    /* WKUP配置: 下拉输入 */
    GPIO_InitStructure.GPIO_Pin = WKUP_GPIO_PIN;
    GPIO_InitStructure.GPIO_Mode = GPIO_Mode_IPD;  // 下拉输入
    GPIO_Init(WKUP_GPIO_PORT, &GPIO_InitStructure);
}

/* 按键扫描函数 */
uint8_t key_scan(uint8_t mode)
{
    static uint8_t key_up = 1;  // 按键松开标志
    uint8_t keyval = 0;
    
    if (mode == 1) key_up = 1;  // 支持连按模式
    
    if (key_up && (KEY0 == Bit_RESET || KEY1 == Bit_RESET || WK_UP == Bit_SET))
    {
        delay_ms(10);  // 去抖动
        key_up = 0;
        
        if (KEY0 == Bit_RESET)       keyval = KEY0_PRES;
        else if (KEY1 == Bit_RESET)  keyval = KEY1_PRES;
        else if (WK_UP == Bit_SET)   keyval = WKUP_PRES;
    }
    else if (KEY0 == Bit_SET && KEY1 == Bit_SET && WK_UP == Bit_RESET)
    {
        key_up = 1;  // 所有按键都已松开
    }
    
    return keyval;
}

//=======================================================================================//

// 矩阵键盘初始化函数
void Keypad_Init(void) 
{
    GPIO_InitTypeDef GPIO_InitStructure;
    
    // 开启GPIOC、GPIOA和GPIOG时钟
    RCC_APB2PeriphClockCmd(RCC_APB2Periph_GPIOC | RCC_APB2Periph_GPIOA | RCC_APB2Periph_GPIOG, ENABLE);
    
    // 配置行线
    // PC7, PC9 配置为上拉输入
    GPIO_InitStructure.GPIO_Pin = GPIO_Pin_7 | GPIO_Pin_9;
    GPIO_InitStructure.GPIO_Mode = GPIO_Mode_IPU;
    GPIO_Init(GPIOC, &GPIO_InitStructure);
    
    // PA13, PA15 配置为上拉输入 (注意：这些是JTAG引脚，需禁用调试功能)
    GPIO_InitStructure.GPIO_Pin = GPIO_Pin_13 | GPIO_Pin_15;
    GPIO_InitStructure.GPIO_Mode = GPIO_Mode_IPU;
    GPIO_Init(GPIOA, &GPIO_InitStructure);
    
    // 配置列线
    // PG2, PG4, PG6, PG8 配置为推挽输出
    GPIO_InitStructure.GPIO_Pin = GPIO_Pin_2 | GPIO_Pin_4 | GPIO_Pin_6 | GPIO_Pin_8;
    GPIO_InitStructure.GPIO_Mode = GPIO_Mode_Out_PP;
    GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;
    GPIO_Init(GPIOG, &GPIO_InitStructure);
    
    // 初始时所有列置高电平
    GPIOG->BSRR = GPIO_Pin_2 | GPIO_Pin_4 | GPIO_Pin_6 | GPIO_Pin_8;
}

// 按键扫描函数（带消抖）
uint8_t Keypad_Scan(void) 
{
    static uint8_t last_key = 0xFF;
    uint8_t row_val = 0;
    uint8_t col_val, r, row;  // 定义所有循环变量
    uint32_t i;
	 uint8_t check_val = 0;
    
    const uint8_t key_map[4][4] = {
        {1,  2,  3,  4},   // 行0对应的按键
        {5,  6,  7,  8},   // 行1对应的按键
        {9,  0,  11, 12},  // 行2对应的按键
        {13, 14, 15, 16}   // 行3对应的按键
    };
    
    // 列线定义 (C1-PG2, C2-PG4, C3-PG6, C4-PG8)
    const struct {
        GPIO_TypeDef* port;
        uint16_t pin;
    } cols[4] = {
        {GPIOG, GPIO_Pin_2},  // C1
        {GPIOG, GPIO_Pin_4},  // C2
        {GPIOG, GPIO_Pin_6},  // C3 (修正为PG6)
        {GPIOG, GPIO_Pin_8}   // C4
    };
    
    // 行线定义 (R1-PC7, R2-PC9, R3-PA13, R4-PA15)
    const struct {
        GPIO_TypeDef* port;
        uint16_t pin;
    } rows[4] = {
        {GPIOC, GPIO_Pin_7},  // R1
        {GPIOC, GPIO_Pin_9},  // R2
        {GPIOA, GPIO_Pin_13}, // R3
        {GPIOA, GPIO_Pin_15}  // R4
    };
    
    // 依次扫描每一列
    for (col_val = 0; col_val < 4; col_val++) {
        // 当前列置低，其他列置高
        GPIOG->BRR  = cols[col_val].pin;                  // 当前列拉低
        GPIOG->BSRR = 0xFFFF & ~(cols[col_val].pin);      // 其他列拉高
        
        // 延时稳定信号
        for (i = 0; i < 50; i++);
        
        // 读取行状态
        row_val = 0;
        for (r = 0; r < 4; r++) {
            // 读取行线状态，低电平表示按下
            if ((rows[r].port->IDR & rows[r].pin) == 0) {
                row_val |= (1 << r);  // 设置对应位
            }
        }
        
        // 如果有按键按下 (有行线为低电平)
        if (row_val != 0) {
            // 消抖延时
            for (i = 0; i < 1000; i++);
            
            // 再次检测
           
            for (r = 0; r < 4; r++) {
                if ((rows[r].port->IDR & rows[r].pin) == 0) {
                    check_val |= (1 << r);
                }
            }
            
            if (row_val != check_val) continue;
            
            // 确定按下的行
            for (r = 0; r < 4; r++) {
                if (row_val & (1 << r)) {
                    uint8_t key = key_map[r][col_val];
                    
                    // 等待按键释放
                    uint8_t released = 0;
                    while (!released) {
                        released = 1;
                        for (row = 0; row < 4; row++) {  // 使用已定义的row变量
                            if ((rows[row].port->IDR & rows[row].pin) == 0) {
                                released = 0;
                                break;
                            }
                        }
                    }
                    
                    // 恢复所有列为高电平
                    GPIOG->BSRR = GPIO_Pin_2 | GPIO_Pin_4 | GPIO_Pin_6 | GPIO_Pin_8;
                    
                    // 防止连按，返回新按键
                    if (key != last_key) {
                        last_key = key;
                        return key;
                    }
                }
            }
        }
        
        // 恢复当前列为高电平
        GPIOG->BSRR = cols[col_val].pin;
    }
    
    // 无按键按下时返回特殊值
    last_key = 0xFF;
    return 0xFF;
}







/*******************************************************************************
* 函 数 名         : DAC1_Init
* 函数功能		   : DAC1初始化函数
* 输    入         : 无
* 输    出         : 无
*******************************************************************************/

#define MAX_TRIANGLE_POINTS 512  // 最大可支持的点数
uint16_t triangle_wave[MAX_TRIANGLE_POINTS];



uint32_t wave_freq = 40000;  // 目标三角波 20kHz
uint16_t wave_points = 200;  // 波表点数 200

void DAC1_Init(void)//TIM6硬件触发模式
{
    GPIO_InitTypeDef  GPIO_InitStructure;
    DAC_InitTypeDef DAC_InitStructure;

    RCC_APB2PeriphClockCmd(RCC_APB2Periph_GPIOA,ENABLE);
    RCC_APB1PeriphClockCmd(RCC_APB1Periph_DAC, ENABLE);

    GPIO_InitStructure.GPIO_Pin=GPIO_Pin_4;
    GPIO_InitStructure.GPIO_Speed=GPIO_Speed_50MHz;
    GPIO_InitStructure.GPIO_Mode=GPIO_Mode_AIN;
    GPIO_Init(GPIOA,&GPIO_InitStructure);

    DAC_InitStructure.DAC_Trigger = DAC_Trigger_T6_TRGO;   // 使用TIM6触发
    DAC_InitStructure.DAC_WaveGeneration = DAC_WaveGeneration_None;
    DAC_InitStructure.DAC_LFSRUnmask_TriangleAmplitude = DAC_LFSRUnmask_Bit0;
    DAC_InitStructure.DAC_OutputBuffer = DAC_OutputBuffer_Disable;
    DAC_Init(DAC_Channel_1, &DAC_InitStructure);

    DAC_Cmd(DAC_Channel_1, ENABLE);

    DAC_DMACmd(DAC_Channel_1, ENABLE);   // 关键：使能DAC的DMA请求
}


void DAC_DMA_Init(void)
{
    DMA_InitTypeDef DMA_InitStructure;

    RCC_AHBPeriphClockCmd(RCC_AHBPeriph_DMA2, ENABLE);

    DMA_DeInit(DMA2_Channel3);   // DAC1对应DMA2_Channel3

    DMA_InitStructure.DMA_PeripheralBaseAddr = (uint32_t)&DAC->DHR12R1;   // 目标DAC寄存器
    DMA_InitStructure.DMA_MemoryBaseAddr = (uint32_t)triangle_wave;        // 源数据（三角波表）
    DMA_InitStructure.DMA_DIR = DMA_DIR_PeripheralDST;   // 内存到外设
    DMA_InitStructure.DMA_BufferSize = MAX_TRIANGLE_POINTS;
    DMA_InitStructure.DMA_PeripheralInc = DMA_PeripheralInc_Disable;
    DMA_InitStructure.DMA_MemoryInc = DMA_MemoryInc_Enable;
    DMA_InitStructure.DMA_PeripheralDataSize = DMA_PeripheralDataSize_HalfWord;
    DMA_InitStructure.DMA_MemoryDataSize = DMA_MemoryDataSize_HalfWord;
    DMA_InitStructure.DMA_Mode = DMA_Mode_Circular;  // 循环传输
    DMA_InitStructure.DMA_Priority = DMA_Priority_High;
    DMA_InitStructure.DMA_M2M = DMA_M2M_Disable;
    DMA_Init(DMA2_Channel3, &DMA_InitStructure);

    DMA_Cmd(DMA2_Channel3, ENABLE);


}


//void Generate_Triangle_Wave(uint16_t points)//三角波
//{
//	int i = 0;
//    for (i = 0; i < points; i++)
//    {
//        float phase = (float)i / points;
//        if (phase < 0.5f)
//            triangle_wave[i] = (uint16_t)(phase * 2.0f * 4095.0f);
//        else
//            triangle_wave[i] = (uint16_t)((2.0f - 2.0f * phase) * 4095.0f);
//    }
//}
#define VREF_VOLTS 3.3f
// 根据幅度（单位：毫伏）生成三角波
void Generate_Triangle_Wave(uint16_t points, uint16_t amplitude_mv)
{
    int i;
    float amplitude_volts = amplitude_mv / 1000.0f;          // 转换为伏特
    float scale = amplitude_volts / VREF_VOLTS * 4095.0f;    // 计算对应的DAC值

    for (i = 0; i < points; i++)
    {
        float phase = (float)i / points;
        if (phase < 0.5f)
            triangle_wave[i] = (uint16_t)(phase * 2.0f * scale);
        else
            triangle_wave[i] = (uint16_t)((2.0f - 2.0f * phase) * scale);
    }
}

// 生成严格边沿的方波波表（占空比单位: 0~100，幅值单位: 毫伏）
void Generate_Square_Wave(uint16_t points, uint8_t duty_percent, uint16_t amplitude_mv)
{
	uint16_t i = 0;
	  float scale;
	    uint16_t high_val ;
    uint16_t low_val = 0;
	 uint16_t high_count;
    if (points < 10) points = 10;
    if (duty_percent > 100) duty_percent = 100;

    scale = (amplitude_mv / 3300.0f) * 4095.0f;  // 转换为 DAC 数据范围
	high_val = (uint16_t)scale;

    high_count = (points * duty_percent) / 100;
	
    for (i = 0; i < points; i++) {
        triangle_wave[i] = (i < high_count) ? high_val : low_val;
    }
}




void TIM6_Init(uint16_t arr, uint16_t psc)
{
    TIM_TimeBaseInitTypeDef TIM_TimeBaseStructure;
    
    RCC_APB1PeriphClockCmd(RCC_APB1Periph_TIM6, ENABLE);

    TIM_TimeBaseStructure.TIM_Period = arr;   // 定时器重装值
    TIM_TimeBaseStructure.TIM_Prescaler = psc; // 预分频
    TIM_TimeBaseStructure.TIM_ClockDivision = 0;
    TIM_TimeBaseStructure.TIM_CounterMode = TIM_CounterMode_Up;
    TIM_TimeBaseInit(TIM6, &TIM_TimeBaseStructure);

    TIM_SelectOutputTrigger(TIM6, TIM_TRGOSource_Update);  // 更新事件作为TRGO
    TIM_Cmd(TIM6, ENABLE);
}

void TIM6_SetFrequency(uint32_t target_freq_hz)
{
    uint32_t pclk = 72000000;  // TIM6时钟(72MHz)
    uint32_t divisor = pclk / target_freq_hz;
    uint16_t psc = 0, arr = 0;

    // 确保频率有效
    if(target_freq_hz == 0 || target_freq_hz > pclk) return;

    // 精确计算PSC和ARR
    if(divisor > 0xFFFF) {
        psc = divisor / 0x10000;  // 高位作PSC
        arr = divisor / (psc + 1) - 1;
    } else {
        arr = divisor - 1;
    }
    
    // 配置定时器
    TIM6_Init(arr, psc);
}

//三角波
void TIM6_Set_TriangleWave_Frequency(uint32_t target_wave_freq_hz, uint16_t init_wave_points, uint16_t amplitude_mv)
{
    const uint32_t MAX_DAC_RATE = 1000000; // STM32F1 DAC 最大速率
    uint16_t wave_points = init_wave_points;
    uint32_t req_sample_rate = target_wave_freq_hz * wave_points;

    // 限制最大采样率
    while (req_sample_rate > MAX_DAC_RATE && wave_points > 10) {
        wave_points /= 2;
        req_sample_rate = target_wave_freq_hz * wave_points;
    }

    // 1. 重新生成三角波查找表，带幅度参数
    Generate_Triangle_Wave(wave_points, amplitude_mv);

    // 2. 重新配置 DMA
    DMA_Cmd(DMA2_Channel3, DISABLE);
    DMA_SetCurrDataCounter(DMA2_Channel3, wave_points);
    DMA_Cmd(DMA2_Channel3, ENABLE);

    // 3. 设定 DAC 更新频率
    TIM6_SetFrequency(req_sample_rate);
}

void TIM6_Set_SquareWave_Frequency(uint32_t target_wave_freq_hz, uint8_t duty_percent, uint16_t amplitude_mv)
{
    const uint32_t MAX_DAC_RATE = 1000000;
    uint16_t wave_points;
    uint32_t sample_rate;
	if (target_wave_freq_hz <= 5000)
        wave_points = 200;
    else if (target_wave_freq_hz <= 10000)
        wave_points = 200;
    else if (target_wave_freq_hz <= 20000)
        wave_points = 80;
    else if (target_wave_freq_hz <= 40000)
        wave_points = 40;
    else
        wave_points = 20;

    // 限制在合理范围
    if (wave_points < 10) wave_points = 10;
    if (duty_percent > 100) duty_percent = 100;

    // 调整波表长度，确保 duty 占比能整除
    while ((wave_points * duty_percent) % 100 != 0 && wave_points < 512) {
        wave_points++;
    }

    sample_rate = wave_points * target_wave_freq_hz;

    // DAC 限制处理
    if (sample_rate > MAX_DAC_RATE) {
        wave_points = MAX_DAC_RATE / target_wave_freq_hz;
        if (wave_points < 10) wave_points = 10;

        while ((wave_points * duty_percent) % 100 != 0 && wave_points < 512) {
            wave_points++;
        }
        sample_rate = wave_points * target_wave_freq_hz;
    }

    Generate_Square_Wave(wave_points, duty_percent, amplitude_mv);

    // 重新配置 DMA
    DMA_Cmd(DMA2_Channel3, DISABLE);
    DMA_SetCurrDataCounter(DMA2_Channel3, wave_points);
    DMA_Cmd(DMA2_Channel3, ENABLE);

    TIM6_SetFrequency(sample_rate);
}



// 生成正弦波查找表，amplitude_mv 单位为毫伏
void Generate_Sine_Wave(uint16_t points, uint16_t amplitude_mv)
{
    uint16_t i = 0;
    float amplitude_scale = (amplitude_mv / 3300.0f) * 4095.0f;

    for (i = 0; i < points; i++) {
        float phase = (float)i / points;
        float sine_val = sinf(2 * 3.14159f * phase);  // 正弦函数，范围 -1 ~ 1
        // 转换为 0~amplitude 对应的 DAC 值，中心值为 amplitude/2
        triangle_wave[i] = (uint16_t)((sine_val * 0.5f + 0.5f) * amplitude_scale);
    }
}

void TIM6_Set_SineWave_Frequency(uint32_t target_wave_freq_hz, uint16_t init_wave_points, uint16_t amplitude_mv)
{
    const uint32_t MAX_DAC_RATE = 1000000;  // STM32F1 DAC 最大支持1MHz
    uint16_t wave_points = init_wave_points;
    uint32_t req_sample_rate = target_wave_freq_hz * wave_points;

    // 限制最大采样率
    while (req_sample_rate > MAX_DAC_RATE && wave_points > 10) {
        wave_points /= 2;
        req_sample_rate = target_wave_freq_hz * wave_points;
    }

    // 1. 生成正弦波波表
    Generate_Sine_Wave(wave_points, amplitude_mv);

    // 2. 重新配置 DMA
    DMA_Cmd(DMA2_Channel3, DISABLE);
    DMA_SetCurrDataCounter(DMA2_Channel3, wave_points);
    DMA_Cmd(DMA2_Channel3, ENABLE);

    // 3. 设置 DAC 更新频率
    TIM6_SetFrequency(req_sample_rate);
}



/***************************************************************************************************************************
*
****************************************************************************************************************************/

// 在全局变量区域添加
float vpp; // 正弦波峰峰值（单位：伏特）
u32 dac_data=1000;

// 查找最接近学习频率的索引
u16 find_closest_freq_index(u32 measured_freq);
u16 fft_match_frequency(u32 measured_freq);


//1k-50khz 200hz步进，不同频率下要输出对应电压需要的dac值记录如下
//6k-8k   对应值均为6k下的数值
//8k-50k  对应值均为50k下的数值
//其余频率就近原则数值
//然后set_v(dac)，便可输出对应电压


 //定义电压档位枚举
typedef enum {
    VOLTAGE_1_4V = 0,
    VOLTAGE_1_5V,
    VOLTAGE_1_6V,
    VOLTAGE_1_7V,
    VOLTAGE_1_8V,
    VOLTAGE_1_9V,
    VOLTAGE_2_0V,
		VOLTAGE_1_3V,
		VOLTAGE_1_2V,
		VOLTAGE_1_1V,
		VOLTAGE_1_0V,
		VOLTAGE_0_9V,
		VOLTAGE_0_8V,
		VOLTAGE_0_7V,
		VOLTAGE_0_6V,
		VOLTAGE_0_5V,
		VOLTAGE_0_4V,
		VOLTAGE_0_3V
} VoltageLevel;

// 定义频率-DAC映射结构
typedef struct {
    u32 freq;
    u16 dac_values[20]; // 对应7个电压档位的DAC值
} FreqDacMap;

// 频率-DAC映射表
FreqDacMap dac_map[] = {
    {1000,  {1135, 1143, 1146, 1154, 1162, 1170, 1179}},
    {1200,  {1112, 1120, 1127, 1131, 1138, 1145, 1153}},
    {1400,  {1101, 1108, 1112, 1119, 1125, 1132, 1139}},
    {1600,  {1096, 1104, 1104, 1111, 1119, 1125, 1132}},
    {1800,  {1084, 1091, 1098, 1101, 1107, 1114, 1120}},
    {2000,  {1084, 1091, 1098, 1102, 1107, 1114, 1120}},
    {2200,  {1070, 1077, 1084, 1091, 1098, 1104, 1110}},
    {2400,  {1069, 1076, 1083, 1086, 1093, 1099, 1105}},
    {3000,  {1061, 1070, 1073, 1082, 1088, 1094, 1100}},
    {4000,  {1050, 1054, 1062, 1071, 1077, 1083, 1089}},
    {5000,  {1043, 1048, 1056, 1064, 1072, 1077, 1083}},
    {6000,  {1040, 1050, 1058, 1062, 1069, 1075, 1081}},
    {10000, {1037, 1046, 1053, 1059, 1066, 1073, 1079}},
    {50000, { 850 ,894, 906, 932 ,952, 969 ,981, 996, 1010,1024,1035, 1047, 1058, 1066, 1073, 1080, 1088, 1094}}
};          //0.3v 0.4v 0.5v 0.6v0.7v  0.8v 0.9v 1.0v 1.1v 1.2v 1.3v  1.4v   1.5v 1.6v  1.7v  1.8v  1.9v  2.0v       //1000hz   1620mv

// 获取DAC值函数
u16 get_dac_value(u32 freq, VoltageLevel voltage)
{
	int i = 0;
	u32 min_diff = 0xFFFFFFFF;
  FreqDacMap *closest_map = NULL;
	
    // 特殊频率范围处理
    if (freq >= 6000 && freq < 10000) 
		{
        // 6k-8k使用6k数据
        for ( i = 0; i < sizeof(dac_map)/sizeof(dac_map[0]); i++) 
			 {
            if (dac_map[i].freq == 6000) {
                return dac_map[i].dac_values[voltage];
            }
        }
			
    }
    else if (freq >= 10000) 
		{
        // 8k-50k使用50k数据
//        for ( i = 0; i < sizeof(dac_map)/sizeof(dac_map[0]); i++) 
//		   {
//            if (dac_map[i].freq == 50000) 
//						{
//                return dac_map[i].dac_values[voltage];
//            }
//        }
			for ( i = 0; i < 7; i++) 
		   {
            if (dac_map[i].freq == 50000) 
						{
                return dac_map[i].dac_values[voltage];
            }
        }
    }
    
    // 其他频率使用就近原则
    
    for (i = 0; i < sizeof(dac_map)/sizeof(dac_map[0]); i++) {
        u32 diff = abs((int)(dac_map[i].freq - freq));
        if (diff < min_diff) {
            min_diff = diff;
            closest_map = &dac_map[i];
        }
    }
    
    if (closest_map != NULL) {
        return closest_map->dac_values[voltage];
    }
    
    // 默认返回1k的数据
    return dac_map[0].dac_values[voltage];
}

// 设置输出电压函数
void set_output_voltage(u32 freq, VoltageLevel voltage)
{
    u16 dac_value = get_dac_value(freq, voltage);
	dac_data = dac_value;
    Dac2_Set_Vol(dac_value);//
}

u16 matched_dac = 0,dat_dac=0;
VoltageLevel ta=0;

unsigned short searchEnd = 0,searchEnd1=0;
		
void GetPowerMag(void)
{
	signed short lX, lY;
    float X, Y, Mag;
    unsigned short i;
    unsigned long maxMag = 0,secondMaxMag=0;          // 最大幅值(基波)
    unsigned short maxIndex = 0,secondMaxIndex=0;      // 最大幅值索引(基波)
    unsigned long thirdHarmonicMag = 0; // 3次谐波幅值
    unsigned short thirdHarmonicIndex = 0; // 3次谐波索引
    float fundamentalFreq, thirdHarmonicFreq; // 基波频率0和1、3次谐波频率
	  float amplitudeRatio=0;
	  unsigned short expectedThirdHarmonicIndex =0;
	  const unsigned short searchWindow = 2;//10
	  unsigned short searchStart =0;
    
    // 跳过直流分量，查找基波
    for(i = 1; i < SAMPLS_NUM / 2; i++)
    {
        // 提取实部和虚部
        lX = (FFT_OutData[i] << 16) >> 16; // 实部
        lY = (FFT_OutData[i] >> 16);       // 虚部

        // 转换为浮点数并缩放
        X = SAMPLS_NUM * ((float)lX) / 32768;
        Y = SAMPLS_NUM * ((float)lY) / 32768;
        
        // 计算幅值
        Mag = sqrtf(X * X + Y * Y) / SAMPLS_NUM;
        FFT_Mag[i] = (unsigned long)(Mag * 65536);
				
				// 找出最大和第二大峰值
        if (FFT_Mag[i] > maxMag) 
				{
            secondMaxMag = maxMag;
            secondMaxIndex = maxIndex;
            maxMag = FFT_Mag[i];
            maxIndex = i;
        } else if (FFT_Mag[i] > secondMaxMag) 
			  {
            secondMaxMag = FFT_Mag[i];
            secondMaxIndex = i;
        }
    }
		
		fundamentalFreq = (float)maxIndex * SAMPLE_RATE / SAMPLS_NUM;
		frequency1=fundamentalFreq;
    LCD_ShowxNum(200, 120, frequency1, 7, 24, 0);
		
		// 使用匹配函数获取DAC值
    matched_dac = fft_match_frequency((u32)frequency1);///////////matched_dac是0-3300
		dat_dac=matched_dac;
		matched_dac=((matched_dac+50)/100)*100;///四舍五入//1660+50=1670/100=16*100=1600
		
		//LCD_ShowxNum(200, 120, matched_dac, 7, 24, 0);////////
		//LCD_ShowxNum(10, 400, matched_dac, 4, 16, 0);
		
//		if(matched_dac==1400)
//		{
//			ta=VOLTAGE_1_4V;
//		}
//		else if(matched_dac==1300)
//		{
//			ta=VOLTAGE_1_3V;
//		}
//		else if(matched_dac==1200)
//		{
//			ta=VOLTAGE_1_2V;
//		}
//		else if(matched_dac==1100)
//		{
//			ta=VOLTAGE_1_1V;
//		}
//		else if(matched_dac==1000)
//		{
//			ta=VOLTAGE_1_0V;
//		}
//		else if(matched_dac==900)
//		{
//			ta=VOLTAGE_0_9V;
//		}
//		else if(matched_dac==800)
//		{
//			ta=VOLTAGE_0_8V;
//		}
//		else if(matched_dac==700)
//		{
//			ta=VOLTAGE_0_7V;
//		}
//		else if(matched_dac==600)
//		{
//			ta=VOLTAGE_0_6V;
//		}
//		else if(matched_dac==500)
//		{
//			ta=VOLTAGE_0_5V;
//		}
//		else if(matched_dac==400)
//		{
//			ta=VOLTAGE_0_4V;
//		}
//		else if(matched_dac==300)
//		{
//			ta=VOLTAGE_0_3V;
//		}
//		else if(matched_dac==1500)
//		{
//			ta=VOLTAGE_1_5V;
//		}
//		else if(matched_dac==1600)
//		{
//			ta=VOLTAGE_1_6V;
//		}
//		else if(matched_dac==1700)
//		{
//			ta=VOLTAGE_1_7V;
//		}
//		else if(matched_dac==1800)
//		{
//			ta=VOLTAGE_1_8V;
//		}
//		else if(matched_dac==1900)
//		{
//			ta=VOLTAGE_1_9V;
//		}
//		else if(matched_dac==2000)
//		{
//			ta=VOLTAGE_2_0V;
//		}
//		else
//		{
//			ta=VOLTAGE_2_0V;
//		}

   // LCD_ShowxNum(200, 150, matched_dac, 4, 16, 0);  // 更新DAC值显示
    
    
    // 计算3次谐波的理论索引位置
    expectedThirdHarmonicIndex = maxIndex * 3;
    
    // 定义搜索窗口大小，在理论位置附近搜索实际3次谐波
    searchStart = (expectedThirdHarmonicIndex > searchWindow) ? 
                                (expectedThirdHarmonicIndex - searchWindow) : 1;
    searchEnd = (expectedThirdHarmonicIndex + searchWindow < SAMPLS_NUM/2) ? 
                              (expectedThirdHarmonicIndex + searchWindow) : (SAMPLS_NUM/2 - 1);
    
    // 在搜索窗口内查找3次谐波
    thirdHarmonicMag = 0;
    for(i = searchStart; i <= searchEnd; i++)
    {
        if (FFT_Mag[i] > thirdHarmonicMag)
        {
            thirdHarmonicMag = FFT_Mag[i];
            thirdHarmonicIndex = i;
        }
    }
    
    // 计算3次谐波频率
    thirdHarmonicFreq = (float)thirdHarmonicIndex * SAMPLE_RATE / SAMPLS_NUM;
    
    // 计算基波与3次谐波的幅值比(用于判断波形类型)
		amplitudeRatio = (float)maxMag / (float)thirdHarmonicMag;
		
		if((amplitudeRatio>=5.0)&&(amplitudeRatio<15.5))
		{
			flag=3;
			LCD_ShowString(200, 330, 300, 20, 16, "sanjiaobo，频率为：");  //9
      LCD_ShowxNum(200, 360, fundamentalFreq, 7, 16, 0); // 显示基波频率
		}
		else if((amplitudeRatio>0.5)&&(amplitudeRatio<=5))
		{
			flag=2;
			LCD_ShowString(200, 330, 300, 20, 16, "fangbo，频率为：");//3
      LCD_ShowxNum(200, 360, fundamentalFreq, 7, 16, 0); // 显示基波频率
		}
		else
		{
			flag=1;
			LCD_ShowString(200, 330, 300, 20, 16, "sine     ，频率为：");
			LCD_ShowxNum(200, 360, fundamentalFreq, 7, 16, 0); // 显示基波频率
		}
		LCD_ShowxNum(320, 360, flag, 4, 16, 0);
}


void Get_FFT_Source_Data(EN_FFT_CHANNEL channel_idx)
{
	u16 i;

	for(i=0; i<SAMPLS_NUM; i++)
	{
		// 将ADC数据转换为32位格式（实部为ADC值，虚部为0）
		FFT_SourceData[i] = ((signed short)ADC_SourceData[i]) << 16;
	}
}

void FFT_test(void)
{
    Get_FFT_Source_Data((EN_FFT_CHANNEL)(FFT_CHANNEL_1));//通道1的数据
    //cr4_fft_256_stm32(FFT_OutData, FFT_SourceData, SAMPLS_NUM);//作FFT
	  cr4_fft_1024_stm32(FFT_OutData, FFT_SourceData, SAMPLS_NUM);//作FFT
    GetPowerMag();// 计算幅值并识别按键
}



//================================================================================================//


// 语音合成：构造并发送语音合成指令帧 //
//Music:选择背景音乐，0:无背景音乐，1~15：选择背景音乐；HZdata：需要合成的文本数据
void SYN_FrameInfo(u8 Music, u8 *HZdata)
{
  /****************需要发送的文本**********************************/
  unsigned  char  Frame_Info[50];
  unsigned  char  HZ_Length;
  unsigned  char  ecc  = 0;  			//定义校验字节
  unsigned  int i = 0;
  HZ_Length = strlen((char*)HZdata); 			//需要发送文本的长度

	
	//帧格式：帧头 + 长度 + 命令字 + 参数 + 校验码
  /*****************帧固定配置信息**************************************/
  Frame_Info[0] = 0xFD ; 			//构造帧头FD
  Frame_Info[1] = 0x00 ; 			//构造数据区长度的高字节
  Frame_Info[2] = HZ_Length + 3; 		//构造数据区长度的低字节
  Frame_Info[3] = 0x01 ; 			//构造命令字：合成播放命令
  Frame_Info[4] = 0x01 | Music << 4 ; //构造命令参数：背景音乐设定

  /*******************校验码计算***************************************/
  for(i = 0; i < 5; i++)   				//依次发送构造好的5个帧头字节
  {
    ecc = ecc ^ (Frame_Info[i]);		//对发送的字节进行异或校验
  }

  for(i = 0; i < HZ_Length; i++)   		//依次发送待合成的文本数据
  {
    ecc = ecc ^ (HZdata[i]); 				//对发送的字节进行异或校验
  }
  /*******************发送帧信息***************************************/
  memcpy(&Frame_Info[5], HZdata, HZ_Length);
  Frame_Info[5 + HZ_Length] = ecc;
  USART3_SendString(Frame_Info, 5 + HZ_Length + 1);//使用USART3发送数据
}


/***********************************************************
* 名    称： YS_SYN_Set(u8 *Info_data)
* 功    能： 主函数	程序入口
* 入口参数： *Info_data:固定的配置信息变量
* 出口参数：
* 说    明：本函数用于配置，停止合成、暂停合成等设置 ，默认波特率9600bps。
* 调用方法：通过调用已经定义的相关数组进行配置。
**********************************************************/
void YS_SYN_Set(u8 *Info_data)
{
  u8 Com_Len;
  Com_Len = strlen((char*)Info_data);
  USART3_SendString(Info_data, Com_Len);
}

/**************芯片设置命令*********************/
u8 SYN_StopCom[] = {0xFD, 0X00, 0X02, 0X02, 0XFD}; //停止合成
u8 SYN_SuspendCom[] = {0XFD, 0X00, 0X02, 0X03, 0XFC}; //暂停合成
u8 SYN_RecoverCom[] = {0XFD, 0X00, 0X02, 0X04, 0XFB}; //恢复合成
u8 SYN_ChackCom[] = {0XFD, 0X00, 0X02, 0X21, 0XDE}; //状态查询
u8 SYN_PowerDownCom[] = {0XFD, 0X00, 0X02, 0X88, 0X77}; //进入POWER DOWN 状态命令

/// 语音播报：根据不同的字符调用语音合成函数，播报对应的声音提示 ///
/// [v9]：音量级别9（最大）；[m3]：音效类型3；[t3]：语速级别3

/***************************************************************************************************************************
*ADC采样 -> DMA传输 -> FFT变换 -> 频谱分析
****************************************************************************************************************************/

// 新增全局变量：存储通带和阻带频率
#define MAX_BAND_LEN 216
u16 pass_band[MAX_BAND_LEN];   // 通带频率（可通过的频率）
u16 stop_band[MAX_BAND_LEN];   // 阻带频率（不可通过的频率）
uint16_t pass_cnt = 0;         // 通带计数
uint16_t stop_cnt = 0;         // 阻带计数

u8 mode=0;

u32 set_fre = 0; // 存储匹配到的最接近频率（单位：Hz）

u16 freq[325] = {
    600, 600, 800, 800, 1000, 1200, 1400, 1600, 1800, 2000,//200   400   600   800//
    2200, 2400, 2600, 2800, 3000, 3200, 3400, 3600, 3800, 4000,
    4200, 4400, 4600, 4800, 5000, 5200, 5400, 5600, 5800, 6000,
    6200, 6400, 6600, 6800, 7000, 7200, 7400, 7600, 7800, 8000,
    8200, 8400, 8600, 8800, 9000, 9200, 9400, 9600, 9800, 10000,
    10200, 10400, 10600, 10800, 11000, 11200, 11400, 11600, 11800, 12000,
    12200, 12400, 12600, 12800, 13000, 13200, 13400, 13600, 13800, 14000,
    14200, 14400, 14600, 14800, 15000, 15200, 15400, 15600, 15800, 16000,
    16200, 16400, 16600, 16800, 17000, 17200, 17400, 17600, 17800, 18000,
    18200, 18400, 18600, 18800, 19000, 19200, 19400, 19600, 19800, 20000,
    20200, 20400, 20600, 20800, 21000, 21200, 21400, 21600, 21800, 22000,
    22200, 22400, 22600, 22800, 23000, 23200, 23400, 23600, 23800, 24000,
    24200, 24400, 24600, 24800, 25000, 25200, 25400, 25600, 25800, 26000,
    26200, 26400, 26600, 26800, 27000, 27200, 27400, 27600, 27800, 28000,
    28200, 28400, 28600, 28800, 29000, 29200, 29400, 29600, 29800, 30000,
    30200, 30400, 30600, 30800, 31000, 31200, 31400, 31600, 31800, 32000,
    32200, 32400, 32600, 32800, 33000, 33200, 33400, 33600, 33800, 34000,
    34200, 34400, 34600, 34800, 35000, 35200, 35400, 35600, 35800, 36000,
    36200, 36400, 36600, 36800, 37000, 37200, 37400, 37600, 37800, 38000,
    38200, 38400, 38600, 38800, 39000, 39200, 39400, 39600, 39800, 40000,
    40200, 40400, 40600, 40800, 41000, 41200, 41400, 41600, 41800, 42000,
    42200, 42400, 42600, 42800, 43000, 43200, 43400, 43600, 43800, 44000,
    44200, 44400, 44600, 44800, 45000, 45200, 45400, 45600, 45800, 46000,
    46200, 46400, 46600, 46800, 47000, 47200, 47400, 47600, 47800, 48000,
    48200, 48400, 48600, 48800, 49000, 49200, 49400, 49600, 49800, 50000,
    50200, 50400, 50600, 50800, 51000, 51200, 51400, 51600, 51800, 52000,
    52200, 52400, 52600, 52800, 53000, 53200, 53400, 53600, 53800, 54000,
    54200, 54400, 54600, 54800, 55000, 55200, 55400, 55600, 55800, 56000,
    56200, 56400, 56600, 56800, 57000, 57200, 57400, 57600, 57800, 58000,
    58200, 58400, 58600, 58800, 59000, 59200, 59400, 59600, 59800, 60000,
    60200, 60400, 60600, 60800, 61000, 61200, 61400, 61600, 61800, 62000,
    62200, 62400, 62600, 62800, 63000, 63200, 63400, 63600, 63800, 64000,
    64200, 64400, 64600, 64800, 65000
};


// 滤波器类型枚举
typedef enum {
    LOW_PASS = 0,
    HIGH_PASS = 1,
    BAND_PASS = 2,
    BAND_STOP = 3,
	  All_PASS=4,
	  All_STOP=5,
    UNKNOWN = -1
} FilterType;


// 查找数组中的最大/最小值
u16 find_max(u16 arr[], uint16_t len) 
{
	uint16_t i = 0;
   u16 max = 0;
    for ( i = 0; i < len; i++) 
  	{
        if (arr[i] > max) max = arr[i];
    }
    return max;
}

u16 find_min(u16 arr[], uint16_t len) 
{
	uint16_t i = 1;
	u16 min = arr[0];
	
    if (len == 0) return 0;
    
    for ( i = 1; i < len; i++) 
	  {
        if (arr[i] < min) min = arr[i];
    }
    return min;
}


// 辅助函数：检查频率是否在数组中
bool is_freq_in_array(u16 freq, u16 arr[], uint16_t len) 
{
	uint16_t i = 0;
    for ( i = 0; i < len; i++) {
        // 允许±100Hz的容差，应对FFT测量误差
        if (abs((int)arr[i] - (int)freq) <= 150) {
            return true;
        }
    }
    return false;
}


// 判断滤波器类型
FilterType identify_filter(void) 
{
	u16 pass_min =0;
	u16 pass_max = 0;
	u16 stop_min =0;
	u16 stop_max = 0;
	
	// 扫频范围参数（300Hz ~ 64800Hz）
//    const u16 SWEEP_MIN = 300;
//    const u16 SWEEP_MAX = 64800;
//    const u16 MID_FREQ = (SWEEP_MIN + SWEEP_MAX) / 2;  // 中间参考频率（~32550Hz）
	
    // 处理无数据的异常情况
    if (pass_cnt == 0) return All_STOP; //全阻
    if (stop_cnt == 0) return All_PASS; //全通
    
    // 计算通带的频率范围
     pass_min = find_min(pass_band, pass_cnt);
     pass_max = find_max(pass_band, pass_cnt);
    // 计算阻带的频率范围（若有）
     stop_min = (stop_cnt > 0) ? find_min(stop_band, stop_cnt) : 0;
     stop_max = (stop_cnt > 0) ? find_max(stop_band, stop_cnt) : 0;
    
    
    // 1. 判断低通滤波器：通带在低频，阻带在高频
    if ( stop_min > pass_max) 
		{
        return LOW_PASS;
    }
    
    // 2. 判断高通滤波器：通带在高频，阻带在低频
    else if (stop_max < pass_min) 
		{
        return HIGH_PASS;
    }
    
    // 3. 判断带通滤波器：通带在中间，高低频均有阻带
    else if (stop_min < pass_min && stop_max > pass_max) 
		{
        return BAND_PASS;
    }
    
    // 4. 判断带阻滤波器：阻带在中间，高低频均有通带
    else if (pass_min < stop_min && pass_max > stop_max) 
		{
        return BAND_STOP;
    }
    
    // 无法识别
    return UNKNOWN;
}


// 显示滤波器类型结果
void show_filter_result(FilterType type) 
{
    LCD_ShowString(200, 200, 200, 24, 24, "Filter Type:");
    switch (type) 
		{
        case LOW_PASS:
            LCD_ShowString(200, 250, 200, 24, 24, "Band Pass");
            break;
        case HIGH_PASS:
           LCD_ShowString(200, 250, 200, 24, 24, "Band Pass");
            break;
        case BAND_PASS:
            LCD_ShowString(200, 250, 200, 24, 24, "Band Pass");
            break;
        case BAND_STOP:
           LCD_ShowString(200, 250, 200, 24, 24, "Band Pass");
            break;
				case All_PASS:
           // LCD_ShowString(200, 250, 200, 24, 24, "All Pass");
						LCD_ShowString(200, 250, 200, 24, 24, "Band Pass");
            break;
				case All_STOP:
				  //  LCD_ShowString(200, 250, 200, 24, 24, "All Stop");
				    LCD_ShowString(200, 250, 200, 24, 24, "Band Pass");
            break;
        default:
            LCD_ShowString(200, 250, 200, 24, 24,"Band Pass");///
            break;
    }
}

void show_filter_result_mode3(FilterType type) 
{
    LCD_ShowString(200, 200, 200, 24, 24, "Filter Type:");
    switch (type) 
		{
        case LOW_PASS:
            LCD_ShowString(200, 250, 200, 24, 24, "LOW_PASS");
            break;
        case HIGH_PASS:
           LCD_ShowString(200, 250, 200, 24, 24, "HIGH_PASS");
            break;
        case BAND_PASS:
            LCD_ShowString(200, 250, 200, 24, 24, "BAND_PASS");
            break;
        case BAND_STOP:
           LCD_ShowString(200, 250, 200, 24, 24, "BAND_STOP");
            break;
				case All_PASS:
           // LCD_ShowString(200, 250, 200, 24, 24, "All Pass");
						LCD_ShowString(200, 250, 200, 24, 24, "LOW_PASS");
            break;
				case All_STOP:
				  //  LCD_ShowString(200, 250, 200, 24, 24, "All Stop");
				    LCD_ShowString(200, 250, 200, 24, 24, "HIGH_PASS");
            break;
        default:
            LCD_ShowString(200, 250, 200, 24, 24,"Band Pass");///
            break;
    }
}

#define ADC_TO_MV (3300.0f / 4095.0f)
//u16 learned_dac[216] = {0}; // 存储学习到的DAC值
// 学习模式：存储1k-50k对应的ADC测量值（步长200Hz）
u16 learned_dac[251] = {0};  // 扩展为325个元素


//扫频
void sweep_and_identify(void)
{
	
	u16 adc_pp =0;
	float vpp_mv = 0;
	
    uint16_t i,j;
	  FilterType type;  // 移到此处定义
    pass_cnt = 0;  // 重置通带计数
    stop_cnt = 0;  // 重置阻带计数
	  
   // for (i = 0; i < 216; i++) 
	  for (i = 0; i < 325; i++) 
    {  
        // 设置当前频率
        ad9959_set_signal_out(2, freq[i], 0, 1023);
			  ad9959_set_signal_out(3, freq[i], 0, 1023);
			  //发挥1
				switch(freq[i])
				{
					case 1000:dac_data=986;break;
					case 1200:dac_data=985;break;
					case 1400:dac_data=989;break;
					case 1600:dac_data=996;break;
					case 1800:dac_data=1002;break;
					case 2000:dac_data=1005;break;
					case 2200:dac_data=1014;break;
					case 2400:dac_data=1012;break;
					case 2600:dac_data=1032;break;
					case 2800:dac_data=1038;break;
					case 3000:dac_data=1045;break;
					case 3200:dac_data=1005;break;
					case 3400:dac_data=1004;break;
					case 3600:dac_data=1003;break;
					case 3800:dac_data=1002;break;
					case 4000:dac_data=1001;break;
					case 4200:dac_data=999;break;
					case 4400:dac_data=999;break;
					case 4600:dac_data=999;break;
					case 4800:dac_data=999;break;
					case 5000:dac_data=999;break;
					default:break;
				}
				if(((freq[i]>5000)&&(freq[i]<6000)))
				{
					dac_data=993;
				}
				else if(((freq[i]>=6000)&&(freq[i]<7000)))
				{
					dac_data=992;
				}
				else if(((freq[i]>=7000)&&(freq[i]<=8000)))
				{
					dac_data=988;
				}
				else if((freq[i]>8000)&&(freq[i]<=65000))//////////
				{
					dac_data=990;
				}

				Dac2_Set_Vol(dac_data);
        delay_ms(80);  // 等待信号稳定
			  
        // 等待ADC采集完成
        while (global.adc_finish_fg == false);
			
			//获取最大最小值
				adcmax=0;
//			  adcmin=4095;
				for(j=0;j<1024;j++)
				{
					if(ADC_SourceData[j] > adcmax)
					{			
						adcmax = ADC_SourceData[j];
					}		
//          if(ADC_SourceData[j] < adcmin)
//					{			
//						adcmin = ADC_SourceData[j];
//					}							
				}
				
				// 计算峰峰值（先计算ADC差值，再转换为电压）
			  //adc_pp = adcmax - adcmin;
				adc_pp = 2*adcmax;
			  vpp_mv = adc_pp * ADC_TO_MV;
				
				// 仅记录1k-50k（索引4到249）的测量值
				if (i >= 4 && i <= 249) 
				{
					learned_dac[i] = (u16)vpp_mv;  // 存储mV值
				}
				//learned_dac[i] = vpp_mv;//只记录1k-50k，步进200hz对应频率的DAC输出值//0-3300//
				
				LCD_ShowxNum(200, 650, (vpp_mv), 4, 16, 0);

			  global.adc_finish_fg = false;  // 重置标志
        FFT_test();
				
				
//				if(i==2)
//				{
//					while(1);
//				}
				
        
        // 判断当前频率是否通过滤波器（允许±500Hz误差）
        if (abs((int)(frequency1 - freq[i])) < 200) 
				{
            // 通带：记录频率
            if (pass_cnt < MAX_BAND_LEN) 
						{
                pass_band[pass_cnt++] = freq[i];
            }
        }
				else 
				{
            // 阻带：记录频率
            if (stop_cnt < MAX_BAND_LEN) 
						{
                stop_band[stop_cnt++] = freq[i];
            }
        }
       
    }
    
    // 扫频完成，判断滤波器类型
    type = identify_filter(); 
		
		if(mode==3)
		{
			show_filter_result_mode3(type);
		}
		else
		{
			show_filter_result(type);
		}
}

// 查找最接近学习频率的索引
u16 find_closest_freq_index(u32 measured_freq)
{
    u16 min_diff = 0xFFFF;  // 初始化为最大可能差值
    u16 closest_index = 0;
	  u16 i=0;
    
    // 只搜索1k-50k范围（索引4到249）
    for ( i = 4; i <= 249; i++) 
    {
        u16 diff = abs((int)(freq[i] - measured_freq));
        if (diff < min_diff) 
        {
            min_diff = diff;
            closest_index = i;
        }
    }
    return closest_index;
}

// FFT匹配函数
u16 fft_match_frequency(u32 measured_freq)
{
	u16 index =0;
	
    // 边界处理：如果频率超出学习范围，使用边界值
    if (measured_freq < 1000) 
    {
        return learned_dac[4];  // 使用1k的DAC值
    }
    else if (measured_freq > 50000)
    {
        return learned_dac[249];  // 使用50k的DAC值
    }
    
    // 查找最接近的频率索引
     index = find_closest_freq_index(measured_freq);
		
		// 保存最接近的频率到set_fre（从freq数组中提取）
    set_fre = freq[index];
		//4khz
    
    // 返回该频率对应的学习DAC值
    return learned_dac[index];  //1620mv
		
}


//==================================================================================//

u16 step=1;


uint8_t key = 0;
uint8_t dac_flag = 0;  // DAC控制标志

//u32 h=800;//400mV
//u32 f=1000;

// 全局变量定义
uint32_t input_freq = 0;    // 输入的频率值
uint32_t input_freq_actual = 0;    // 确认后的频率
uint8_t confirm_flag = 0;   // 确认标志
uint8_t clear_flag = 0;     // 清除标志
uint8_t digit_count = 0;    // 已输入数字位数


u16 freqz[30] = {
    100, 200, 300, 400, 500, 600, 700, 800, 900, 1000,
    1100, 1200, 1300, 1400, 1500, 1600, 1700, 1800, 1900, 2000,
    2100, 2200, 2300, 2400, 2500, 2600, 2700, 2800, 2900, 3000
};

u16 current_freq = 0;    // 默认初始频率
uint8_t voltage_level = 0; // 默认初始电压1.0V（档位0）//0-10//11个数//


	//   1  1.1  1.2  1.3  1.4  1.5  1.6  1.7  1.8  1.9  2.0
u16 freq_data[30][11] = {
    {1042,1057,1070,1084,1098,1109,1116,1125,1132,1141,1146},// 100Hz 对应10个数据
    {979,990,1001,1011,1018,1025,1034,1043,1049,1056,1063},// 200Hz 对应10个数据
    {938,956,967,980,989,997,1004,1012,1019,1024,1029},// 300Hz 对应10个数据
    {914,930,944,958,969,979,987,992,1000,1005,1011},// 400Hz 对应10个数据
    {894,909, 922,  934 ,948, 958, 967, 974, 981, 987,993},// 500Hz 对应10个数据/////////////////
    {888,901,918,932,943,955,963,972,978,985,992},// 600Hz 对应10个数据
    {884,899,910,928,941,951,960,969,975,982,987},// 700Hz 对应10个数据
    {881,894,909,925,937,948,957,966,973,980,986},// 800Hz 对应10个数据
    {878,892,908,921,936,946,956,964,973,979,985},// 900Hz 对应10个数据
    {878,893,910,924,936,949,958,965,972,980,986},// 1000Hz 对应10个数据
    {877,890,906,920,932,943,953,962,970,975,981},// 1100Hz 对应10个数据
    {879,892,908,923,935,948,956,964,972,979,985},// 1200Hz 对应10个数据
    {882,897,912,928,940,951,959,967,974,980,987},// 1300Hz 对应10个数据
    {882,900,915,930,943,954,961,967,976,984,989},// 1400Hz 对应10个数据
    {889,903,920,938,947,957,966,973,981,987,992},// 1500Hz 对应10个数据
    {894,910,925,942,954,963,971,977,983,991,996},// 1600Hz 对应10个数据
    {902,917,930,943,954,964,972,979,987,992,999},// 1700Hz 对应10个数据
    {900,918,934,946,957,968,975,983,990,997,1002},// 1800Hz 对应10个数据
    {908,928,937,952,962,971,979,986,993,1000,1005},// 1900Hz 对应10个数据
    {909, 925, 940, 952, 963, 971, 978, 986, 996, 999, 1005},// 2000Hz 对应10个数据///////////////
    {918,932,947,962,972,981,988,994,1001,1007,1013},// 2100Hz 对应10个数据
    {917,932,950,961,969,980,987,995,1000,1007,1014},// 2200Hz 对应10个数据
    {929,940,953,966,977,984,992,1000,1006,1012,1018},// 2300Hz 对应10个数据
    {928,945,958,971,980,989,995,1004,1010,1016,1021},// 2400Hz 对应10个数据
    {934,949,962,975,984,991,1000,1008,1013,1020,1026},// 2500Hz 对应10个数据
    {941,954,968,977,987,996,1003,1010,1017,1023,1032},// 2600Hz 对应10个数据
    {943,958,969,982,992,1000,1009,1015,1021,1028,1034},// 2700Hz 对应10个数据
    {948,961,973,985,995,1004,1010,1017,1024,1032,1038},// 2800Hz 对应10个数据
    {953,966,976,987,999,1006,1014,1022,1028,1036,1042},// 2900Hz 对应10个数据
    {956,971,981,994,1003,1011,1018,1026,1032,1040,1045},// 3000Hz 对应10个数据
};


// 查找频率对应的索引（返回-1表示未找到）
int8_t find_freq_index(u16 target_freq) 
{
	uint8_t i = 0;
    for ( i = 0; i < 30; i++) 
	  {
        if (freqz[i] == target_freq) 
				{
            return i; // 返回索引（0~29）
        }
    }
    return -1; // 频率不存在
}

 //设置DAC输出：根据当前频率和电压档位
void set_dac_output() 
{
	 u16 dac_value =0;
	 int8_t freq_idx =0;
	
    freq_idx = find_freq_index(current_freq);
	  LCD_ShowString(10, 570, 300, 20, 16, "current_freq");
	  LCD_ShowxNum(10, 600, current_freq, 4, 16, 0);
	  
    if (freq_idx == -1) 
		{
        return;
    }
		
		
    // 获取当前频率+当前电压对应的DAC值
    dac_value = freq_data[freq_idx][voltage_level];
		
		dac_data=dac_value;
		LCD_ShowxNum(10, 360, dac_data, 4, 16, 0);//更新dac_data
		
		LCD_ShowString(10, 630, 300, 20, 16, "voltage_level");
	  LCD_ShowxNum(10, 660, voltage_level, 4, 16, 0);
		
		
		if(current_freq<=200)
		{
			Dac2_Set_Vol(dac_value+12);//DAC输出
		}
		else if(current_freq<=400)
		{
			Dac2_Set_Vol(dac_value+10);//DAC输出
		}
		else if(current_freq<=1000)
		{
			Dac2_Set_Vol(dac_value+3);//DAC输出
		}
		else
		{
			Dac2_Set_Vol(dac_value+1);//DAC输出
		}
}

//====================================================================================//



//1k-50k//记录使输出正弦波峰峰值稳定在2v的dac数值


//保证每个频率输出在经未知模型之前输出幅值都是一样为2v
//而示波器输入正弦波是2v
//S11按下，扫频，记录1k-50khz 输出的DAC数值，保证当函数信号发生器输出2v正弦波时，可以输出对应记录的DAC电压


void IC_Init(void)
{
    GPIO_InitTypeDef GPIO_InitStructure;
    TIM_TimeBaseInitTypeDef TIM_TimeBaseInitStructure;
    TIM_ICInitTypeDef TIM_ICInitStructure;
    
    // 1. 开启TIM2时钟
    RCC_APB1PeriphClockCmd(RCC_APB1Periph_TIM2, ENABLE);
    // 2. 开启GPIOA时钟
    RCC_APB2PeriphClockCmd(RCC_APB2Periph_GPIOA, ENABLE);
    
    // 3. 配置PA1为上拉输入（TIM2_CH2）
    GPIO_InitStructure.GPIO_Mode = GPIO_Mode_IPU;
    GPIO_InitStructure.GPIO_Pin = GPIO_Pin_1;
    GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;
    GPIO_Init(GPIOA, &GPIO_InitStructure);
    
    // 4. 使用内部时钟
    TIM_InternalClockConfig(TIM2);
    
    // 5. 时基初始化
    TIM_TimeBaseInitStructure.TIM_ClockDivision = TIM_CKD_DIV1;
    TIM_TimeBaseInitStructure.TIM_CounterMode = TIM_CounterMode_Up;
    TIM_TimeBaseInitStructure.TIM_Period = 65535;        // ARR = 0xFFFF
    TIM_TimeBaseInitStructure.TIM_Prescaler = 72 - 1;    // 72分频 -> 1MHz计数
    TIM_TimeBaseInitStructure.TIM_RepetitionCounter = 0;
    TIM_TimeBaseInit(TIM2, &TIM_TimeBaseInitStructure);
    
    // 6. 配置输入捕获通道2
    TIM_ICInitStructure.TIM_Channel = TIM_Channel_2;
    TIM_ICInitStructure.TIM_ICFilter = 0xF;             // 较强滤波
    TIM_ICInitStructure.TIM_ICPolarity = TIM_ICPolarity_Rising;
    TIM_ICInitStructure.TIM_ICPrescaler = TIM_ICPSC_DIV1;
    TIM_ICInitStructure.TIM_ICSelection = TIM_ICSelection_DirectTI;
    
    // 7. 使用PWM输入模式配置（自动配置两个通道）
    TIM_PWMIConfig(TIM2, &TIM_ICInitStructure);
    
    // 8. 选择触发源：TI2FP2
    TIM_SelectInputTrigger(TIM2, TIM_TS_TI2FP2);
    // 9. 选择从模式：复位模式
    TIM_SelectSlaveMode(TIM2, TIM_SlaveMode_Reset);
    
    // 10. 清除所有挂起标志
    TIM_ClearFlag(TIM2, TIM_FLAG_Update | TIM_FLAG_CC1 | TIM_FLAG_CC2);
    
    // 11. 使能定时器
    TIM_Cmd(TIM2, ENABLE);
}

uint32_t IC_GetFreq(void)
{
    // 重要：当使用通道2作为主通道时：
    // 周期值在CCR2中，占空比值在CCR1中
    uint32_t period = TIM_GetCapture2(TIM2) + 1;
    return 1000000 / period; // 1MHz计数频率
}

uint32_t IC_GetDuty(void)
{
    uint32_t duty_cycle = TIM_GetCapture1(TIM2) + 1;
    uint32_t period = TIM_GetCapture2(TIM2) + 1;
    return (duty_cycle * 100) / period;
}
    


uint16_t cnt;
u8 fahui_mode=0;
u32 signal_freq =0;
u16 output_dac=0;
u32 duty_cycle =0;


int main(void)
{
    USART1_Init(9600); //初始化串口
//	  USART3_Init(9600);//语音播报///////////////和发挥1冲突//
    SysTick_Init(72);  //初始化系统定时器
    LCD_Init();
	  Adc_Init();
	  ad9959_gpio_init();
	  USART3_Init(9600);//语音播报/////////和发挥1冲突///修改完毕//不冲突了
	  Dac_Init();
	  Keypad_Init();
	  key_init();
	  led_init();
	  DAC1_Init();
	  DAC_DMA_Init();
	  IC_Init();
	
//		PWM_SetPrescaler(720 - 1);			//Freq = 72M / (PSC + 1) / 100
//		PWM_SetCompare1(50);				//Duty = CCR / 100
	
//三角波只有29k 30k幅值不减100，其余频率均减100
//方波正常

//正弦波   1k
//     TIM6_Set_SineWave_Frequency(50000, 200, 1400);//正弦波

	
	 // TIM6_Set_TriangleWave_Frequency(30000, 200, 2000);//输出三角波
	  //TIM6_Set_SquareWave_Frequency(10000, 80, 2000);//输出方波
	  
	  //TIM3_IC_Init();//输入捕获
	  //gtim_timx_int_init(1000-1, 7200-1);//扫频
	
    LCD_ShowString(10, 20, 40, 20, 16, "Freq   ");
    LCD_ShowString(10, 80, 40, 20, 16, "Input  ");
	  LCD_ShowString(150, 20, 500, 20, 16, "fahui_mode  1--fahui1  2--fahui2");
	  LCD_ShowxNum(150, 80, fahui_mode, 4, 16, 0);
    LCD_ShowString(10, 150, 200, 20, 16, "S10---0");
    LCD_ShowString(10, 180, 200, 20, 16, "S16---confirm");
	  LCD_ShowString(10, 210, 200, 20, 16, "S13---clear");
    LCD_ShowString(10, 240, 200, 20, 16, "S14---dac+=step");
	  LCD_ShowString(10, 270, 200, 20, 16, "S15---dac-=step");
		LCD_ShowString(10, 300, 300, 20, 16, "S12---change-step");
	  LCD_ShowString(10, 330, 300, 20, 16, "dac_data(500-1500)");
	  LCD_ShowxNum(10, 360, dac_data, 4, 16, 0);
		LCD_ShowString(10, 390, 300, 20, 16, "S11---study");
		LCD_ShowString(10, 450, 700, 20, 16, "KEY0: change-mode 0--base2 1--base3  2--base4 3--truefilter");
		LCD_ShowString(10, 480, 600, 20, 16, "KEY-WKUP: voltage_level--    KEY1: voltage_level++");
		LCD_ShowString(10, 510, 300, 20, 16, "Step");
		LCD_ShowxNum(10, 540, step, 4, 16, 0);
		LCD_ShowString(10, 570, 300, 20, 16, "current_freq");
		LCD_ShowString(10, 630, 300, 20, 16, "voltage_level");
		LCD_ShowString(10, 720, 300, 20, 16, "mode");
		LCD_ShowxNum(80, 720, mode, 4, 16, 0);
		LCD_ShowString(200, 600, 100, 24, 24, "Vpp(mV): ");
		LCD_ShowString(300, 300, 400, 20, 16, "flag  1-sine 2-fangbo");
		LCD_ShowString(300, 330, 400, 20, 16, "flag  3-sanjiao");
	  LCD_ShowxNum(320, 360, flag, 4, 16, 0);
		LCD_ShowxNum(80, 750, duty_cycle, 4, 16, 0);
		LCD_ShowString(10, 750, 40, 20, 16, "Duty:");
		
		//Dac1_Set_Vol(dac_data);
		Dac2_Set_Vol(dac_data);
//		ad9959_set_signal_out(2, 1000, 0, 1023);
//		ad9959_set_signal_out(3, 1000, 0, 1023);
		
		//Dac2_Set_Vol(2000);
		
		//if fft结果是对应频率，get对应频率对应的DAC数值，在调用以下函数输出
		// 设置1.2kHz频率，1.8V输出电压
    //set_output_voltage(1200, VOLTAGE_1_8V);
    

			 //Dac2_Set_Vol(dac_data);//800mv<-1050
			 //Dac2_Set_Vol(1070);//800mv<-1050
			// Dac1_Set_Vol(1065);//800mv<-1050
			
			
//			Dac1_Set_Vol(970);
//			ad9959_set_signal_out(1, 10000, 0, 1023);
			
			
	
    while(1)
    {
			
//			if(mode==1)//基础3，输出2v//AD9959通道2or3 
//			{
//				ad9959_set_signal_out(2, 1000, 0, 1023);
//				ad9959_set_signal_out(3, 1000, 0, 1023);
//				dac_data=980;
//				//LCD_ShowxNum(10, 360, dac_data, 4, 16, 0);
//				Dac2_Set_Vol(dac_data);//                           //按键不可用调整dac_dat???
//			}
			
			key = key_scan(0);
			if(key == KEY0_PRES) //切换mode
			{				
				switch(mode)
				{
					case 0:mode=1;break;
					case 1:mode=2;break;
					case 2:mode=3;break;
					case 3:mode=0;break;
				}
				
				if(mode==1)//基础3，输出2v//AD9959通道2or3 
				{
					ad9959_set_signal_out(2, 1000, 0, 1023);
					ad9959_set_signal_out(3, 1000, 0, 1023);
					dac_data=935;
					//LCD_ShowxNum(10, 360, dac_data, 4, 16, 0);
					Dac2_Set_Vol(dac_data);//                           //按键不可用调整dac_dat???
				}
			}
			else if(key == KEY1_PRES) //基础4//步进1.0v-2.0v
			{
				if(voltage_level<=9)
				{
					voltage_level++;
				}
				else
				{
					voltage_level=10;
				}
				
				//查找对应频率的对应电压处的dac值然后输出
				set_dac_output();
				
			}
			else if(key == WKUP_PRES) //基础4//步进1.0v-2.0v
			{
				if(voltage_level>=1)
				{
					voltage_level--;
				}
				else
				{
					voltage_level=0;
				}
				
				set_dac_output();
			}
			
			
		  key = Keypad_Scan();
			if (key != 0xFF) 
			{
				// 数字键处理 (0-9)
            if (key <= 9) 
						{
                // 最多输入7位数//MHz
                if (digit_count < 7) 
								{
                    input_freq = input_freq * 10 + key;
                    digit_count++;
                    
                    // 显示输入的数字
                    LCD_ShowxNum(60, 40, input_freq, digit_count, 16, 0);
                }
            }
            // 清除键 (S12 = 13)
            else if (key == 13) 
						{
                input_freq = 0;
                digit_count = 0;
                clear_flag = 1;
                confirm_flag = 0;
							
						   	ad9959_set_signal_out(0, 0, 0, 0);
							  ad9959_set_signal_out(1, 0, 0, 0);
                
                // 清除显示
                LCD_ShowString(60, 40, 60, 20, 16, "                      "); // 清除输入显示
                LCD_ShowString(60, 20, 60, 20, 16, "                      "); // 清除频率显示
							  LCD_ShowString(60, 80, 60, 20, 16, "                      "); // 清除输入显示
            }
            // 确认键 (S16 = 16)
            else if (key == 16) 
						{
                if (digit_count > 0) 
								{
                    confirm_flag = 1;
                    clear_flag = 0;
									
									  input_freq_actual=input_freq;//
                    
                    // 显示确认的频率值
                    LCD_ShowxNum(60, 80, input_freq, digit_count, 16, 0);
                    LCD_ShowString(60 + digit_count * 8, 20, 40, 20, 16, " Hz");
                }
            }
						else if (key == 14) //加
						{
									if(dac_data<=1500)
									{
										dac_data+=step;
									}
									else
									{
										dac_data=1500;
									}
								
								Dac2_Set_Vol(dac_data);
            }
						else if (key == 12) //变步长
						{
							switch(step)
							{
								case 1:step=5;break;
								case 5:step=10;break;
								case 10:step=50;break;
								case 50:step=1;break;
							}
            }
						else if (key == 15) 
						{
                if(dac_data>=500)
								{
									dac_data-=step;
								}
								else
								{
									dac_data=500;
								}
								
								Dac2_Set_Vol(dac_data);
            }
						else if (key == 11)// 学习按键（发挥1）
						{
							if(fahui_mode==0)
							{
								Adc_Init();
								delay_ms(50);
								
								SYN_FrameInfo(0, "[v12][m3][t3]开始学习");
          		  delay_ms(1500);
								delay_ms(1500);
								sweep_and_identify();
								SYN_FrameInfo(0, "[v12][m3][t3]学习完毕");
          		  delay_ms(1500);
								delay_ms(1500);
							}
              else if(fahui_mode==1) //发挥2
							{
								Adc_Init();
								delay_ms(50);
								
								// 等待ADC采集完成
									while (global.adc_finish_fg == false);
									global.adc_finish_fg = false;  // 重置标志
									FFT_test();
								  
								 //获取函数发生器的频率，寻找最接近的频率//（1k-50khz步进200hz）
								 //找到频率后查找对应频率输出到的DAC值
								 //根据找到的DAC值，我要输出函数信号发生器正弦波频率ad9959_set_signal_out(0, 函数发生器频率, 0, 1023);幅值Dac1_Set_Vol(dac_data);
								
								//if fft结果是对应频率，get对应频率对应的DAC数值，在调用以下函数输出
								// 设置1.2kHz频率，1.8V输出电压
								
								IC_Init();
								
								if(flag==1)//sine
								{
									
									TIM6_Set_SineWave_Frequency(set_fre, 200, dat_dac);//正弦波
									
									
//									ad9959_set_signal_out(2, set_fre, 0, 1023); // 输出set_fre对应的频率
//									ad9959_set_signal_out(3, set_fre, 0, 1023); // 输出set_fre对应的频率
//									set_output_voltage(set_fre, ta);
									//幅值匹配2v//matched_dac是0-3300需要匹配
									SYN_FrameInfo(0, "[v12][m3][t3]正弦波");
									delay_ms(2000);
								}                            //PA4输出方波or三角波//channel 2&3 输出正弦波
								else if(flag==2)//方波
								{
									IC_Init();
									delay_ms(1500);
                  LCD_ShowxNum(80, 750, IC_GetDuty(), 4, 16, 0);
			            LCD_ShowxNum(200, 750, IC_GetFreq(), 8, 16, 0);
									LCD_ShowString(10, 750, 40, 20, 16, "Duty:");
									ad9959_set_signal_out(2, 0, 0, 0); // 输出set_fre对应的频率
									ad9959_set_signal_out(3, 0, 0, 0); // 输出set_fre对应的频率
									                                                    //除以2是因为方波0V以上
									TIM6_Set_SquareWave_Frequency(set_fre, IC_GetDuty(), (dat_dac));//输出方波
									SYN_FrameInfo(0, "[v12][m3][t3]方波");
									delay_ms(2000);
									
									//Adc_Init();
								}
								else if(flag==3)//三角波
								{
									//>20khz  幅值+100
									if((set_fre>=29000)&&(set_fre<=30000))
									{
										TIM6_Set_TriangleWave_Frequency(set_fre, 200, dat_dac);//输出三角波
									}
									else
									{
										TIM6_Set_TriangleWave_Frequency(set_fre, 200, (dat_dac-100));//输出三角波
									}
									ad9959_set_signal_out(2, 0, 0, 0); // 输出set_fre对应的频率
									ad9959_set_signal_out(3, 0, 0, 0); // 输出set_fre对应的频率
									SYN_FrameInfo(0, "[v12][m3][t3]三角波");
									delay_ms(2000);
								}
								
								
							}
							fahui_mode++;
							if(fahui_mode==2)
							{
								fahui_mode=1;
							}
						
            }
			}
			
			
			//确认按键按下后，ad9959输出确认的频率//并程控放大
			if(confirm_flag==1)
			{
				if(mode==0)
				{
					//基础2
					if(input_freq_actual<=100)
					{
						dac_data=1420;
					}
					else if(input_freq_actual<=200)
					{
						dac_data=1350;
					}
					else if(input_freq_actual<300)
					{
						dac_data=1350;
					}
					else if((input_freq_actual>=300)&&(input_freq_actual<=400))
					{
						dac_data=1310;
					}
					else if(input_freq_actual<=500)
					{
						dac_data=1240;
					}
					else if(input_freq_actual<600)
					{
						dac_data=1240;
					}
					else if((input_freq_actual>=600)&&(input_freq_actual<=700))
					{
						dac_data=1220;
					}
					else if(input_freq_actual<=800)
					{
						dac_data=1190;
					}
					else if(input_freq_actual<=900)
					{
						dac_data=1180;
					}
					else if(input_freq_actual<=1000)
					{
						dac_data=1225;
					}
					else if((input_freq_actual>=1100)&&(input_freq_actual<=1900))
					{
						dac_data=1190;
					}
					else
					{
						dac_data=1070;
					}
					
					Dac2_Set_Vol(dac_data);
				}
				else if(mode==2)//基础4
				{
					//基础4
					current_freq=input_freq_actual;
					set_dac_output(); 
				}
				
				
				confirm_flag = 0;
				ad9959_set_signal_out(2, input_freq_actual, 0, 1023);
				ad9959_set_signal_out(3, input_freq_actual, 0, 1023);
			}
			
			LCD_ShowxNum(10, 360, dac_data, 4, 16, 0);////
			LCD_ShowxNum(10, 540, step, 4, 16, 0);
			
			//基础4
			LCD_ShowxNum(10, 600, current_freq, 4, 16, 0);
			LCD_ShowxNum(10, 660, voltage_level, 4, 16, 0);
			
			LCD_ShowxNum(80, 720, mode, 4, 16, 0);
			LCD_ShowxNum(150, 80, fahui_mode, 4, 16, 0);
			LCD_ShowxNum(320, 360, flag, 4, 16, 0);
			
			
			
		//选择背景音乐2。(0：无背景音乐  1-15：背景音乐可选)
		//m[0~16]:0背景音乐为静音，16背景音乐音量最大
		//v[0~16]:0朗读音量为静音，16朗读音量最大
		//t[0~5]:0朗读语速最慢，5朗读语速最快
		//其他不常用功能请参考数据手册


//							cnt++;
//							if(cnt > 200)
//							{
//								LED0_TOGGLE(); /*红灯闪烁*/
//								cnt = 0;
//							}
			
    }
}






