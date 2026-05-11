#include "beep.h"
//////////////////////////////////////////////////////////////////////////////////	 
//本程序只供学习使用，未经作者许可，不得用于其它任何用途
//ALIENTEK战舰STM32开发板
//蜂鸣器驱动代码	   
//正点原子@ALIENTEK
//技术论坛:www.openedv.com
//修改日期:2012/9/2
//版本：V1.0
//版权所有，盗版必究。
//Copyright(C) 广州市星翼电子科技有限公司 2009-2019
//All rights reserved									  
////////////////////////////////////////////////////////////////////////////////// 	   

//初始化PB8为输出口.并使能这个口的时钟		    
//蜂鸣器初始化
//void BEEP_Init(void)
//{
// 
// GPIO_InitTypeDef  GPIO_InitStructure;
// 	
// RCC_APB2PeriphClockCmd(RCC_APB2Periph_GPIOB, ENABLE);	 //使能GPIOB端口时钟
// 
// GPIO_InitStructure.GPIO_Pin = GPIO_Pin_8;				 //BEEP-->PB.8 端口配置
// GPIO_InitStructure.GPIO_Mode = GPIO_Mode_Out_PP; 		 //推挽输出
// GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;	 //速度为50MHz
// GPIO_Init(GPIOB, &GPIO_InitStructure);	 //根据参数初始化GPIOB.8
// 
// GPIO_ResetBits(GPIOB,GPIO_Pin_8);//输出0，关闭蜂鸣器输出

//}



//#include "ad9959.h"

//TIM_TimeBaseInitTypeDef TIM_TimeBaseStructure;
//NVIC_InitTypeDef NVIC_InitStructure;

///**
// * @brief       通用定时器TIMX定时中断初始化函数
// * @note
// *              通用定时器的时钟来自APB1,当PPRE1 ≥ 2分频的时候
// *              通用定时器的时钟为APB1时钟的2倍, 而APB1为36M, 所以定时器时钟 = 72Mhz
// *              定时器溢出时间计算方法: Tout = ((arr + 1) * (psc + 1)) / Ft us.
// *              Ft=定时器工作频率,单位:Mhz
// *
// * @param       arr: 自动重装值
// * @param       psc: 时钟预分频数
// * @retval      无
// */
//void gtim_timx_int_init(uint16_t arr, uint16_t psc)
//{
//    GTIM_TIMX_INT_CLK_ENABLE();                                 /* 使能TIMx时钟 */

//    /* 定时器时基配置 */
//    TIM_TimeBaseStructure.TIM_Period = arr;                     /* 自动装载值 */
//    TIM_TimeBaseStructure.TIM_Prescaler = psc;                  /* 预分频系数 */
//    TIM_TimeBaseStructure.TIM_ClockDivision = TIM_CKD_DIV1;     /* 时钟分割 */
//    TIM_TimeBaseStructure.TIM_CounterMode = TIM_CounterMode_Up; /* 向上计数模式 */
//    TIM_TimeBaseInit(GTIM_TIMX_INT, &TIM_TimeBaseStructure);    /* 初始化定时器 */

//    /* 使能定时器更新中断 */
//    TIM_ITConfig(GTIM_TIMX_INT, TIM_IT_Update, ENABLE);

//    /* 配置中断优先级 */
//    NVIC_InitStructure.NVIC_IRQChannel = GTIM_TIMX_INT_IRQn;
//    NVIC_InitStructure.NVIC_IRQChannelPreemptionPriority = 1;   /* 抢占优先级1 */
//    NVIC_InitStructure.NVIC_IRQChannelSubPriority = 3;          /* 子优先级3 */
//    NVIC_InitStructure.NVIC_IRQChannelCmd = ENABLE;             /* 使能中断通道 */
//    NVIC_Init(&NVIC_InitStructure);

//    /* 启动定时器 */
//    TIM_Cmd(GTIM_TIMX_INT, ENABLE);
//}

///**
// * @brief       定时器中断服务函数
// * @param       无
// * @retval      无
// */
//void GTIM_TIMX_INT_IRQHandler(void)
//{
//    /* 检查定时器更新中断标志位 */
//    if (TIM_GetITStatus(GTIM_TIMX_INT, TIM_IT_Update) != RESET)
//    {
//        // 注意：原代码中的这些变量未定义，需根据实际需求处理
//         ad9959_P0_t;
//         ad9959_P1_t;
//         ad9959_P2_t;
//         ad9959_P3_t;
//        
//        TIM_ClearITPendingBit(GTIM_TIMX_INT, TIM_IT_Update);     /* 清除中断标志位 */
//    }
//}






