#include "timer.h"
#include<stm32f10x.h>

#include "adc.h"
#include "usart.h"
//////////////////////////////////////////////////////////////////////////////////	 
//本程序只供学习使用，未经作者许可，不得用于其它任何用途
//ALIENTEK精英STM32开发板
//定时器 驱动代码	   
//正点原子@ALIENTEK
//技术论坛:www.openedv.com
//修改日期:2012/9/3
//版本：V1.0
//版权所有，盗版必究。
//Copyright(C) 广州市星翼电子科技有限公司 2009-2019
//All rights reserved									  
//////////////////////////////////////////////////////////////////////////////////   	 
float adc_buf[56];
int counter=0;
extern int adcx;
int end=0;
//通用定时器3中断初始化
//这里时钟选择为APB1的2倍，而APB1为36M
//arr：自动重装值。
//psc：时钟预分频数
//这里使用的是定时器3
//void TIM3_Int_Init(u16 arr,u16 psc)
//{
//  TIM_TimeBaseInitTypeDef  TIM_TimeBaseStructure;
//	NVIC_InitTypeDef NVIC_InitStructure;

//	RCC_APB1PeriphClockCmd(RCC_APB1Periph_TIM3, ENABLE); //时钟使能
//	
//	//定时器TIM3初始化
//	TIM_TimeBaseStructure.TIM_Period = arr; //设置在下一个更新事件装入活动的自动重装载寄存器周期的值	
//	TIM_TimeBaseStructure.TIM_Prescaler =psc; //设置用来作为TIMx时钟频率除数的预分频值
//	TIM_TimeBaseStructure.TIM_ClockDivision = TIM_CKD_DIV1; //设置时钟分割:TDTS = Tck_tim
//	TIM_TimeBaseStructure.TIM_CounterMode = TIM_CounterMode_Up;  //TIM向上计数模式
//	TIM_TimeBaseInit(TIM3, &TIM_TimeBaseStructure); //根据指定的参数初始化TIMx的时间基数单位
// 
//	//TIM_ClearFlag(TIM3,TIM_FLAG_Update);  //防止直接进入中断
//	
//	TIM_ITConfig(TIM3,TIM_IT_Update,ENABLE ); //使能指定的TIM3中断,允许更新中断

//	//中断优先级NVIC设置
//	NVIC_InitStructure.NVIC_IRQChannel = TIM3_IRQn;  //TIM3中断
//	NVIC_InitStructure.NVIC_IRQChannelPreemptionPriority = 0;  //先占优先级0级
//	NVIC_InitStructure.NVIC_IRQChannelSubPriority = 3;  //从优先级3级
//	NVIC_InitStructure.NVIC_IRQChannelCmd = ENABLE; //IRQ通道被使能
//	NVIC_Init(&NVIC_InitStructure);  //初始化NVIC寄存器


//	TIM_Cmd(TIM3, ENABLE);  //使能TIMx					 
//}

////定时器3中断服务程序
//void TIM3_IRQHandler(void)   //TIM3中断
//{
//		if (TIM_GetITStatus(TIM3, TIM_IT_Update) != RESET)  //检查TIM3更新中断发生与否
//		{
//			adc_buf[counter]=ADC_GetConversionValue(ADC1);
//			printf("ADC:%.2f\r\n",adc_buf[counter]);//);
//			counter++;
//			if(counter==56)
//			{
//				counter=0;
//				end=1;
//				//TIM_Cmd(TIM3, DISABLE);  //关闭
//			}
//			TIM_ClearITPendingBit(TIM3, TIM_IT_Update);  //清除TIMx更新中断标志 
//		}
//}


//// 定时器2 CH2 在PA1(测低频率)
//void TIM2_IC_Init(void)
//{  
//    GPIO_InitTypeDef GPIO_InitStructure;
//    TIM_TimeBaseInitTypeDef  TIM_TimeBaseStructure;
//    TIM_ICInitTypeDef  TIM_ICInitStructure;
//    
//    RCC_APB1PeriphClockCmd(RCC_APB1Periph_TIM2, ENABLE);    
//    RCC_APB2PeriphClockCmd(RCC_APB2Periph_GPIOA, ENABLE); 
//    
//    // GPIO 配置 - PA1
//    GPIO_InitStructure.GPIO_Pin = GPIO_Pin_1;
//    GPIO_InitStructure.GPIO_Mode = GPIO_Mode_IPU;  
//    GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;
//    GPIO_Init(GPIOA, &GPIO_InitStructure);
//    
//    // 时基单元
//    TIM_TimeBaseStructure.TIM_Period = 65535; 
//    TIM_TimeBaseStructure.TIM_Prescaler = 144 - 1;  // 72MHz/144 = 500kHz
//    TIM_TimeBaseStructure.TIM_ClockDivision = TIM_CKD_DIV1; 
//    TIM_TimeBaseStructure.TIM_CounterMode = TIM_CounterMode_Up;  
//    TIM_TimeBaseInit(TIM2, &TIM_TimeBaseStructure); 
//    
//    // 输入捕获配置 - 通道2
//    TIM_ICInitStructure.TIM_Channel = TIM_Channel_2;
//    TIM_ICInitStructure.TIM_ICPolarity = TIM_ICPolarity_Rising;
//    TIM_ICInitStructure.TIM_ICSelection = TIM_ICSelection_DirectTI;
//    TIM_ICInitStructure.TIM_ICPrescaler = TIM_ICPSC_DIV1;
//    TIM_ICInitStructure.TIM_ICFilter = 0x0F;
//    TIM_ICInit(TIM2, &TIM_ICInitStructure);
//    
//    // 触发配置（关键修正）
//    TIM_SelectInputTrigger(TIM2, TIM_TS_TI2FP2);      // TI2作为触发源
//    TIM_SelectSlaveMode(TIM2, TIM_SlaveMode_Reset);   // 上升沿复位计数器
//    TIM_SelectMasterSlaveMode(TIM2, TIM_MasterSlaveMode_Enable); // 启用触发
//    
//    TIM_Cmd(TIM2, ENABLE); 
//}

///**
//  * 函数：获取输入捕获的频率
//  * 参数：无
//  * 返回值：捕获得到的频率
//  */
//uint32_t IC_GetFreq(void)
//{
//	uint32_t freq =0;
//	uint32_t capture =0;
//     capture = TIM_GetCapture2(TIM2);
//    
//    // 处理无效捕获值
//    if (capture == 0) return 0;  // 防止除零错误
//    
//    // 基础计算：f = 500000 / capture
//    freq = 500000 / capture;
//    
//    return freq;
//}




////定时器3 CH1 在PA6(测低频率)
//void TIM3_IC_Init(void)
//{  
//	GPIO_InitTypeDef GPIO_InitStructure;
//	TIM_TimeBaseInitTypeDef  TIM_TimeBaseStructure;
//	TIM_ICInitTypeDef  TIM_ICInitStructure;
//	//NVIC_InitTypeDef NVIC_InitStructure;
//	
//	RCC_APB1PeriphClockCmd(RCC_APB1Periph_TIM3, ENABLE);	
// 	RCC_APB2PeriphClockCmd(RCC_APB2Periph_GPIOA, ENABLE); 
// //GPIO
//	GPIO_InitStructure.GPIO_Pin = GPIO_Pin_6; //配置输入捕获
//	GPIO_InitStructure.GPIO_Mode = GPIO_Mode_IPU;  
//	GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;
//	GPIO_Init(GPIOA, &GPIO_InitStructure);
//	//时基单元
//	TIM_TimeBaseStructure.TIM_Period = 65536-1; 
//	TIM_TimeBaseStructure.TIM_Prescaler =144-1;  //72 000 000/144 = 500 000Hz,也就是1/500 000s计数加1
//	TIM_TimeBaseStructure.TIM_ClockDivision = TIM_ICPSC_DIV1; 
//	TIM_TimeBaseStructure.TIM_CounterMode = TIM_CounterMode_Up;  
//	TIM_TimeBaseInit(TIM3, &TIM_TimeBaseStructure); 
//	//输入捕获
//	TIM_ICInitStructure.TIM_Channel = TIM_Channel_1;
//	TIM_ICInitStructure.TIM_ICFilter =0xF;//滤波
//	TIM_ICInitStructure.TIM_ICPolarity =TIM_ICPolarity_Rising;
//	TIM_ICInitStructure.TIM_ICPrescaler = TIM_ICPSC_DIV1;
//	TIM_ICInitStructure.TIM_ICSelection = TIM_ICSelection_DirectTI;
//	TIM_ICInit(TIM3,&TIM_ICInitStructure);
//	//开启输入通道2，与通道1相反
//	TIM_PWMIConfig(TIM3, &TIM_ICInitStructure);				

//	
//	//定时器计数单元触发模式为输入捕获的信号
//	TIM_SelectInputTrigger(TIM3, TIM_TS_TI1FP1);		//选择输入捕获CH1为计数器的触发源			
//	TIM_SelectSlaveMode(TIM3, TIM_SlaveMode_Reset);	//从模式选择定时器3的计数器更新
//	
//	TIM_Cmd(TIM3, ENABLE); 
//}



///**
//  * 函    数：获取输入捕获的频率
//  * 参    数：无
//  * 返 回 值：捕获得到的频率
//  */

////理论值
////最小测的频率不得低于：500 000/65536 = 7.6
////最大测试频率不得高于 500 000Hz
//u32 IC_GetFreq(void)
//{
//	if(500000 / (TIM_GetCapture1(TIM3))<50) 
//		return (500000 / (TIM_GetCapture1(TIM3)))+1;		//测周法得到频率fx = fc / N，这里不执行+1的操作也可
//	else
//		return (500000 / (TIM_GetCapture1(TIM3)));
//	
//}





//播报用：

////通用定时器7中断初始化
////这里时钟选择为APB1的2倍，而APB1为42M
////arr：自动重装值。
////psc：时钟预分频数
////定时器溢出时间计算方法:Tout=((arr+1)*(psc+1))/Ft us.
////Ft=定时器工作频率,单位:Mhz 
////通用定时器中断初始化
////这里始终选择为APB1的2倍，而APB1为36M
////arr：自动重装值。
////psc：时钟预分频数		 
//void TIM3_Int_Init(u16 arr,u16 psc)
//{	
//	NVIC_InitTypeDef NVIC_InitStructure;
//	TIM_TimeBaseInitTypeDef  TIM_TimeBaseStructure;

//	RCC_APB1PeriphClockCmd(RCC_APB1Periph_TIM3, ENABLE);//TIM3时钟使能    
//	
//	//定时器TIM3初始化
//	TIM_TimeBaseStructure.TIM_Period = arr; //设置在下一个更新事件装入活动的自动重装载寄存器周期的值	
//	TIM_TimeBaseStructure.TIM_Prescaler =psc; //设置用来作为TIMx时钟频率除数的预分频值
//	TIM_TimeBaseStructure.TIM_ClockDivision = TIM_CKD_DIV1; //设置时钟分割:TDTS = Tck_tim
//	TIM_TimeBaseStructure.TIM_CounterMode = TIM_CounterMode_Up;  //TIM向上计数模式
//	TIM_TimeBaseInit(TIM3, &TIM_TimeBaseStructure); //根据指定的参数初始化TIMx的时间基数单位
// 
//	TIM_ITConfig(TIM3,TIM_IT_Update,ENABLE ); //使能指定的TIM3中断,允许更新中断
//	
//	TIM_Cmd(TIM3,ENABLE);//开启定时器7
//	
//	NVIC_InitStructure.NVIC_IRQChannel = TIM3_IRQn;
//	NVIC_InitStructure.NVIC_IRQChannelPreemptionPriority=0 ;//抢占优先级0
//	NVIC_InitStructure.NVIC_IRQChannelSubPriority = 2;		//子优先级2
//	NVIC_InitStructure.NVIC_IRQChannelCmd = ENABLE;			//IRQ通道使能
//	NVIC_Init(&NVIC_InitStructure);	//根据指定的参数初始化VIC寄存器
//	
//}

////定时器7中断服务程序		    
//void TIM3_IRQHandler(void)
//{ 	
//	if (TIM_GetITStatus(TIM3, TIM_IT_Update) != RESET)//是更新中断
//	{	 			   
//		USART3_RX_STA|=1<<15;	//标记接收完成
//		TIM_ClearITPendingBit(TIM3, TIM_IT_Update  );  //清除TIM3更新中断标志    
//		TIM_Cmd(TIM3, DISABLE);  //关闭TIM3 
//	}	    
//}






// 使用 TIM4 替代 TIM3 作为 USART3 的超时定时器
// 通用定时器4中断初始化
void TIM4_Int_Init(u16 arr, u16 psc)
{
    NVIC_InitTypeDef NVIC_InitStructure;
    TIM_TimeBaseInitTypeDef TIM_TimeBaseStructure;
    
    // 使能TIM4时钟
    RCC_APB1PeriphClockCmd(RCC_APB1Periph_TIM4, ENABLE);
    
    // 定时器TIM4初始化
    TIM_TimeBaseStructure.TIM_Period = arr;
    TIM_TimeBaseStructure.TIM_Prescaler = psc;
    TIM_TimeBaseStructure.TIM_ClockDivision = TIM_CKD_DIV1;
    TIM_TimeBaseStructure.TIM_CounterMode = TIM_CounterMode_Up;
    TIM_TimeBaseInit(TIM4, &TIM_TimeBaseStructure);
 
    TIM_ITConfig(TIM4, TIM_IT_Update, ENABLE); // 使能更新中断
    
    // TIM4中断优先级配置
    NVIC_InitStructure.NVIC_IRQChannel = TIM4_IRQn;
    NVIC_InitStructure.NVIC_IRQChannelPreemptionPriority = 3;  // 低于ADC/DMA
    NVIC_InitStructure.NVIC_IRQChannelSubPriority = 3;
    NVIC_InitStructure.NVIC_IRQChannelCmd = ENABLE;
    NVIC_Init(&NVIC_InitStructure);
    
    // 注意：不在此处开启定时器，在需要时开启
}

// TIM4中断服务程序
void TIM4_IRQHandler(void)
{
    if (TIM_GetITStatus(TIM4, TIM_IT_Update) != RESET)
    {
        USART3_RX_STA |= 1<<15;  // 标记接收完成
        TIM_ClearITPendingBit(TIM4, TIM_IT_Update);  // 清除中断标志
        TIM_Cmd(TIM4, DISABLE);  // 关闭TIM4
    }
}




































// 定时器2 CH2 在PA1(测量方波占空比)
void TIM2_IC_Init(void)
{  
    GPIO_InitTypeDef GPIO_InitStructure;
    TIM_TimeBaseInitTypeDef TIM_TimeBaseStructure;
    TIM_ICInitTypeDef TIM_ICInitStructure;
    NVIC_InitTypeDef NVIC_InitStructure;
    
    // 1. 使能时钟
    RCC_APB1PeriphClockCmd(RCC_APB1Periph_TIM2, ENABLE);    
    RCC_APB2PeriphClockCmd(RCC_APB2Periph_GPIOA | RCC_APB2Periph_AFIO, ENABLE); 
    
    // 2. 配置GPIO PA1 (TIM2_CH2)
    GPIO_InitStructure.GPIO_Pin = GPIO_Pin_1;
    GPIO_InitStructure.GPIO_Mode = GPIO_Mode_IN_FLOATING;  // 浮空输入模式
    GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;
    GPIO_Init(GPIOA, &GPIO_InitStructure);
    
    // 3. 配置时基单元
    TIM_TimeBaseStructure.TIM_Period = 0xFFFF;          // 最大计数值
    TIM_TimeBaseStructure.TIM_Prescaler = 72 - 1;       // 72MHz/72 = 1MHz计数频率
    TIM_TimeBaseStructure.TIM_ClockDivision = 0;
    TIM_TimeBaseStructure.TIM_CounterMode = TIM_CounterMode_Up;
    TIM_TimeBaseInit(TIM2, &TIM_TimeBaseStructure);
    
    // 4. 配置输入捕获通道2 (PA1)
    TIM_ICInitStructure.TIM_Channel = TIM_Channel_2;     // 通道2对应PA1
    TIM_ICInitStructure.TIM_ICPolarity = TIM_ICPolarity_Rising; // 上升沿捕获
    TIM_ICInitStructure.TIM_ICSelection = TIM_ICSelection_DirectTI; // 直接输入
    TIM_ICInitStructure.TIM_ICPrescaler = TIM_ICPSC_DIV1; // 不分频
    TIM_ICInitStructure.TIM_ICFilter = 0x0F;             // 最大滤波
    TIM_ICInit(TIM2, &TIM_ICInitStructure);
    
    // 5. 配置PWM输入模式（使用通道2作为主输入）
    TIM_PWMIConfig(TIM2, &TIM_ICInitStructure);
    
    // 6. 选择触发源和从模式
    TIM_SelectInputTrigger(TIM2, TIM_TS_TI2FP2);         // TI2作为触发源
    TIM_SelectSlaveMode(TIM2, TIM_SlaveMode_Reset);      // 从模式：复位模式
    
    // 7. 使能中断
    NVIC_InitStructure.NVIC_IRQChannel = TIM2_IRQn;
    NVIC_InitStructure.NVIC_IRQChannelPreemptionPriority = 1;
    NVIC_InitStructure.NVIC_IRQChannelSubPriority = 1;
    NVIC_InitStructure.NVIC_IRQChannelCmd = ENABLE;
    NVIC_Init(&NVIC_InitStructure);
    
    TIM_ITConfig(TIM2, TIM_IT_CC2, ENABLE);             // 使能捕获中断
    
    // 8. 使能定时器
    TIM_Cmd(TIM2, ENABLE);
}

///**
//  * 函    数：获取输入捕获的频率
//  * 参    数：无
//  * 返 回 值：捕获得到的频率
//  */
//u32 IC_GetFreq(void)
//{
//    // 捕获值 = 周期计数
//    u32 capture = TIM_GetCapture1(TIM2);
//    
//    // 计算频率：计数频率1MHz / 周期计数值
//    if (capture > 0) {
//        return 1000000 / capture;  // 1MHz / 计数值
//    }
//    return 0;
//}

///**
//  * 函    数：获取输入捕获的占空比
//  * 参    数：无
//  * 返 回 值：捕获得到的占空比 (0-100)
//  */
//u32 IC_GetDuty(void)
//{
//    u32 period = TIM_GetCapture1(TIM2);  // 周期值 (CCR1)
//    u32 pulse = TIM_GetCapture2(TIM2);   // 脉宽值 (CCR2)
//    
//    if (period > 0 && pulse <= period) {
//        return (pulse * 100) / period;  // 占空比 = (脉宽/周期)*100
//    }
//    return 0;
//}

//// TIM2中断处理函数
////void TIM2_IRQHandler(void)
////{
////    if (TIM_GetITStatus(TIM2, TIM_IT_CC2) != RESET) {
////        // 处理捕获中断
////        TIM_ClearITPendingBit(TIM2, TIM_IT_CC2);
////        
////        // 这里可以添加自定义处理逻辑
////        // 例如：更新占空比显示等
////    }
////}










