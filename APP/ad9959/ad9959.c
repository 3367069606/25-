#include "ad9959.h"
//// AD9959 驱动模块 ////

#define AD9959_System_Clk 500000000	 //AD9959工作频率设定为500MHz

/**
 * @brief       AD9959延时
 * @param       无
 * @retval      无
 */
void ad9959_delay(uint32_t nns)
{
	for(; nns != 0; nns--)
	{
		__NOP();
		__NOP();
		__NOP();
	}
}

/**
 * @brief       AD9959引脚初始化
 * @param       无
 * @retval      无
 */


//// HAL库 /////
//void ad9959_gpio_init(void)
//{
//	GPIO_InitTypeDef gpio_init_struct;
//	__HAL_RCC_GPIOE_CLK_ENABLE();					  /* 开启GPIOE时钟使能 */
//	__HAL_RCC_GPIOF_CLK_ENABLE();					  /* 开启GPIOF时钟使能 */
//	
//	gpio_init_struct.Pin = GPIO_PIN_0|GPIO_PIN_1|GPIO_PIN_2|GPIO_PIN_3|GPIO_PIN_4|GPIO_PIN_5|GPIO_PIN_6|GPIO_PIN_7
//						   |GPIO_PIN_12|GPIO_PIN_13|GPIO_PIN_14|GPIO_PIN_15;
//	gpio_init_struct.Mode = GPIO_MODE_OUTPUT_PP;      /* 推挽输出 */
//	gpio_init_struct.Pull = GPIO_PULLUP;              /* 上拉 */
//	gpio_init_struct.Speed = GPIO_SPEED_FREQ_HIGH;     /* 高速 */
//	HAL_GPIO_Init(GPIOF, &gpio_init_struct);       	  /* 初始化引脚 */
//	
//	gpio_init_struct.Pin = GPIO_PIN_0;
//	gpio_init_struct.Mode = GPIO_MODE_OUTPUT_PP;      /* 推挽输出 */
//	gpio_init_struct.Pull = GPIO_PULLUP;              /* 上拉 */
//	gpio_init_struct.Speed = GPIO_SPEED_FREQ_HIGH;     /* 高速 */
//	HAL_GPIO_Init(GPIOE, &gpio_init_struct);       	  /* 初始化引脚 */
//	
//	ad9959_PDC_l;
//	ad9959_init();
//}


////AD9959引脚初始化,标准库
void ad9959_gpio_init(void)
{
    GPIO_InitTypeDef gpio_init_struct;
    
    /* 开启GPIOE & GPIOF时钟 (标准库方式) */
    RCC_APB2PeriphClockCmd(RCC_APB2Periph_GPIOE | RCC_APB2Periph_GPIOF, ENABLE);

    /* 配置GPIOF所有控制引脚：
     * PF0: RST  复位
     * PF1: SD3  串行数据3
     * PF2: SD2  串行数据2
     * PF3: SD1  串行数据1
     * PF4: SD0  串行数据0
     * PF5: CLK  串行时钟
     * PF6: UD   更新
     * PF7: CS   片选
     * PF12-P15: P0-P3 并行数据/功能选择
     */
    gpio_init_struct.GPIO_Pin = GPIO_Pin_0 | GPIO_Pin_1 | GPIO_Pin_2 | GPIO_Pin_3 | 
                               GPIO_Pin_4 | GPIO_Pin_5 | GPIO_Pin_6 | GPIO_Pin_7 |
                               GPIO_Pin_12 | GPIO_Pin_13 | GPIO_Pin_14 | GPIO_Pin_15;
    gpio_init_struct.GPIO_Mode = GPIO_Mode_Out_PP;      // 推挽输出
    gpio_init_struct.GPIO_Speed = GPIO_Speed_50MHz;     // 高速（标准库最高50MHz）
    GPIO_Init(GPIOF, &gpio_init_struct);

    /* 单独配置GPIOE_PIN0 */
    gpio_init_struct.GPIO_Pin = GPIO_Pin_0;
    GPIO_Init(GPIOE, &gpio_init_struct);

    /* 保留原有控制逻辑 */
    ad9959_PDC_l;    // 假设是宏定义的置低操作
    ad9959_init();   // 后续初始化函数
}

/**
 * @brief       AD9959初始化
 * @param       无
 * @retval      无
 */
void ad9959_init(void)
{
	ad9959_CS_h;//片选高
	ad9959_CLK_l;//时钟高
	ad9959_UD_l;//更新低
	
	// 拉低P0-P3数据引脚
	ad9959_P0_l;
	ad9959_P1_l;
	ad9959_P2_l;
	ad9959_P3_l;
	
	// 拉低SD0-SD3串行数据引脚
	ad9959_SD0_l;
	ad9959_SD1_l;
	ad9959_SD2_l;
	ad9959_SD3_l;
	
	
	// 复位操作
 	ad9959_RST_l; // 拉低复位引脚
 	ad9959_delay(3);
 	ad9959_RST_h;// 拉高复位引脚
 	ad9959_delay(500);
 	ad9959_RST_l;// 再次拉低复位引脚
}

/**
 * @brief       数据更新
 * @param       无
 * @retval      无
 */
void IO_update(void)   
{
	ad9959_UD_l;
	ad9959_delay(6);
	ad9959_UD_h;
	ad9959_delay(12);
	ad9959_UD_l;
}

/**
 * @brief       向AD9959写入数据
 * @param       reg：寄存器地址
				DataNumber：写入的数据个数
				Data：写入数据
 * @retval      无
 */
void AD9959_WriteData(uint8_t reg, uint8_t DataNumber, uint8_t *Data) 
{
	uint8_t	CMD, Value, cnt, i;
	
	CMD = reg;// 寄存器地址

	// 开始传输：时钟低，片选低
	ad9959_CLK_l;
	ad9959_CS_l;
	
	//写入8位寄存器地址
	for(i=0; i<8; i++)
	{
		ad9959_CLK_l;// 时钟线拉低（准备数据）
		
		// 输出当前最高位
		if(0x80 == (CMD & 0x80))
			ad9959_SD0_h;// 数据线置高（逻辑1）
		else
			ad9959_SD0_l; // 数据线置低（逻辑0）
		ad9959_CLK_h; // 时钟线拉高（上升沿采样数据)
		CMD <<= 1;
	}
	ad9959_CLK_l;// 最后保持时钟低电平
	
	//写入数据
	for (cnt=0; cnt<DataNumber; cnt++)
	{
		Value = Data[cnt];// 获取当前数据字节
		for (i=0; i<8; i++)
		{
			ad9959_CLK_l;// 时钟线拉低
			
			// 输出当前最高位
			if(0x80 == (Value & 0x80))
				ad9959_SD0_h;
			else
				ad9959_SD0_l;
			ad9959_CLK_h;
			Value <<= 1;
		}
		ad9959_CLK_l;		
	}	
	ad9959_CS_h;
}

/**
 * @brief       计算频率转换字
 * @param       fre：频率
				CFTW0_Data：频率转换字
 * @retval      无
 */
/// 将频率值转换为AD9959可接受的32位频率控制字 
    /* 频率转换公式：
     * FTW = (f_out * 2^32) / f_sysclk
     * 其中f_sysclk = 500MHz
     */
void AD9959_Get_CFTW0_Data(double fre, uint8_t *CFTW0_Data)
{
	double buff;
	uint32_t Value;
	
	buff=4294967296.0/AD9959_System_Clk;
	buff = buff * fre;
	Value = (uint32_t)buff;
	CFTW0_Data[0] = (uint8_t)(Value>>24);
	CFTW0_Data[1] = (uint8_t)(Value>>16);
	CFTW0_Data[2] = (uint8_t)(Value>>8);
	CFTW0_Data[3] = (uint8_t)Value;
}

/**
 * @brief       计算相位转换字
 * @param       fre：频率
				CFTW0_Data：频率转换字
 * @retval      无
 */
/// 将角度（0~360°）转换为12位相位控制字（范围 0~4095）。
    /* 相位转换公式：
     * POW = (phase / 360) * 16384
     */
void AD9959_Get_CPOW0_Data(int phase, uint8_t *CPOW0_Data)
{
	double buff;
	uint32_t Value;
	
	buff = 16384.0/360;
	buff = phase*buff;                      
	Value= (uint32_t)buff;
	CPOW0_Data[0] = (uint8_t)(Value>>8);
	CPOW0_Data[1] = (uint8_t)(Value>>0);
}

/**
 * @brief       计算幅度转换字
 * @param       fre：频率
				CFTW0_Data：频率转换字
 * @retval      无
 */
/// 将幅度值（0~1023）转换为AD9959的12位ACR寄存器格式
void AD9959_Get_ACR_Data(uint16_t amp, uint8_t *ACR_Data)
{
	uint16_t Value;
	                   
	Value = amp & 0x03FF;
	
	ACR_Data[0] = ACR_Data[0];
	ACR_Data[1] = (ACR_Data[1] |  (uint8_t)(Value>>8));
	ACR_Data[2] = (uint8_t)(Value>>0);
}

/**
 * @brief       选择通道使能
 * @param       无
 * @retval      无
 */
void ad9959_channel_sel_enable(uint8_t ch)                   
{
	uint8_t ch_sel[4] = {0x10, 0x20, 0x40, 0x80};	// 通道选择值														
	AD9959_WriteData(CSR, 1, &ch_sel[ch]);  // 写入通道选择寄存器
}

/**
 * @brief       输出频率
 * @param       ch：选择的输出通道
				        fre：输出的频率
								phase：输出的相位，范围为0~360
								amp：输出的幅度，范围1~1023
 * @retval      无
 */
////设置AD9959某个通道输出指定频率、相位、幅度的正弦波
void ad9959_set_signal_out(uint8_t ch, double fre, uint16_t phase, uint16_t amp)
{ 
	uint8_t CFTW0_Data[4];// 频率控制字
	uint8_t CPOW0_Data[2];// 相位控制字
	uint8_t ACR_Data[3] = {0x00,0x10,0x00};// 幅度控制字初始值
	uint8_t CFR_Data[3] = {0x00,0x23,0x35};// 配置寄存器初始值
	uint8_t FR1_Data[3] = {0xD0,0x00,0x00}; // 频率寄存器1初始值
		
	ad9959_channel_sel_enable(ch);// 使能指定通道
	
	// 写入寄存器初始配置
	AD9959_WriteData(FR1, 3, FR1_Data);
	AD9959_WriteData(CFR, 3, CFR_Data);
	
	AD9959_Get_ACR_Data(amp, ACR_Data);
	AD9959_WriteData(ACR, 3, ACR_Data);         // 写入幅度控制字
	
	AD9959_Get_CPOW0_Data(phase, CPOW0_Data);
	AD9959_WriteData(CPOW0, 2, CPOW0_Data);		// 写入相位控制字
	
	AD9959_Get_CFTW0_Data(fre, CFTW0_Data);
	AD9959_WriteData(CFTW0, 4, CFTW0_Data);		// 写入频率控制字
	
	IO_update();//更新数据
}

/**
 * @brief       扫频
 * @param       ch：选择的输出通道
				fre1：起始频率
				fre2：终止频率
				rdw：上升步进频率
				fdw：下降步进频率
				phase：输出的相位，范围为0~360
				amp：输出的幅度，范围1~1023
 * @retval      无
 */
void ad9959_sweep_frequency(uint8_t ch, double fre1, double fre2, double rdw, double fdw, uint16_t phase, uint16_t amp)
{ 
	uint8_t RDW_Data[4];
	uint8_t FDW_Data[4];
	uint8_t CFTW0_Data[4];
	uint8_t CPOW0_Data[2];
	uint8_t SRR_Data[2] = {0xFF,0xFF};
	uint8_t ACR_Data[3] = {0x00,0x10,0x00};
	uint8_t CFR_Data[3] = {0x80,0x43,0x20};
	uint8_t FR1_Data[3] = {0xD0,0x00,0x00};  
		
	ad9959_channel_sel_enable(ch);
	
	AD9959_WriteData(FR1, 3, FR1_Data);
	AD9959_WriteData(CFR, 3, CFR_Data);
	
	// 起始频率
	AD9959_Get_CFTW0_Data(fre1, CFTW0_Data);
	AD9959_WriteData(CFTW0, 4, CFTW0_Data);
	
	// 终止频率
	AD9959_Get_CFTW0_Data(fre2, CFTW0_Data);
	AD9959_WriteData(0x0A, 4, CFTW0_Data);
	
	// 上升步进频率
	AD9959_Get_CFTW0_Data(rdw, RDW_Data);
	AD9959_WriteData(RDW, 4, RDW_Data);
	
	// 下降步进频率
	AD9959_Get_CFTW0_Data(fdw, FDW_Data);
	AD9959_WriteData(FDW, 4, FDW_Data);
	
	// 设置上升斜率下降斜率	
	AD9959_WriteData(SRR,2,SRR_Data);										 
	
	// 设置幅度
	AD9959_Get_ACR_Data(amp, ACR_Data);
	AD9959_WriteData(ACR, 3, ACR_Data);
	
	// 设置相位
	AD9959_Get_CPOW0_Data(phase, CPOW0_Data);
	AD9959_WriteData(CPOW0, 2, CPOW0_Data);
	IO_update();
}

/**
 * @brief       扫相
 * @param       ch：选择的输出通道
				fre：输出频率
				phase1：起始相位
				phase2：终止相位
				rdw：上升步进相位
				fdw：下降步进相位
				amp：输出的幅度，范围1~1023
 * @retval      无
 */
void ad9959_sweep_phase(uint8_t ch, double fre, uint16_t phase1, uint16_t phase2, uint16_t rdw, uint16_t fdw, uint16_t amp)
{ 
	uint8_t RDW_Data[4] = {0x00,0x00,0x00,0x00};
	uint8_t FDW_Data[4] = {0x00,0x00,0x00,0x00};
	uint8_t CFTW0_Data[4] = {0x00,0x00,0x00,0x00};
	uint8_t CPOW0_Data[4] = {0x00,0x00,0x00,0x00};
	uint8_t SRR_Data[2] = {0xFF,0xFF};
	uint8_t ACR_Data[3] = {0x00,0x10,0x00};
	uint8_t CFR_Data[3] = {0xc0,0xC3,0x30};
	uint8_t FR1_Data[3] = {0xD0,0x00,0x00};  
		
	ad9959_channel_sel_enable(ch);
	
	AD9959_WriteData(FR1, 3, FR1_Data);
	AD9959_WriteData(CFR, 3, CFR_Data);
	
	// 起始频率
	AD9959_Get_CFTW0_Data(fre, CFTW0_Data);
	AD9959_WriteData(CFTW0, 4, CFTW0_Data);
	
	// 起始相位
	AD9959_Get_CPOW0_Data(phase1, CPOW0_Data);
	AD9959_WriteData(CPOW0, 2, CFTW0_Data);
	
	// 终止相位相位
	AD9959_Get_CPOW0_Data(phase2, CPOW0_Data);
	AD9959_WriteData(0x0A, 4, CFTW0_Data);
	
	// 上升步进相位
	AD9959_Get_CPOW0_Data(rdw, RDW_Data);
	AD9959_WriteData(RDW, 4, RDW_Data);
	
	// 下降步进相位
	AD9959_Get_CPOW0_Data(fdw, FDW_Data);
	AD9959_WriteData(FDW, 4, FDW_Data);
	
	// 设置上升斜率下降斜率	
	AD9959_WriteData(SRR,2,SRR_Data);										 
	
	// 设置幅度
	AD9959_Get_ACR_Data(amp, ACR_Data);
	AD9959_WriteData(ACR, 3, ACR_Data);
	IO_update();
}

/**
 * @brief       获取幅度控制字
 * @param       fre：频率
				CFTW0_Data：频率转换字
 * @retval      无
 */
void AD9959_Get_Amp_Data(uint16_t amp, uint8_t *Amp_Data)
{
	uint16_t Value;
	
	Value = amp & 0x03FF;
	Amp_Data[0] = (uint8_t)(Value >> 2);
	Amp_Data[1] = (uint8_t)(Value << 6);
	Amp_Data[2] = 0x00;
	Amp_Data[3] = 0x00;
}

/**
 * @brief       扫幅
 * @param       ch：选择的输出通道
				fre：输出频率
				phase1：起始相位
				phase2：终止相位
				rdw：上升步进相位
				fdw：下降步进相位
				amp：输出的幅度，范围1~1023
 * @retval      无
 */
void ad9959_sweep_amplitude(uint8_t ch, double fre, uint16_t phase, uint16_t amp1, uint16_t amp2, uint16_t rdw, uint16_t fdw)
{ 
	uint8_t Amp_Data[4];
	uint8_t RDW_Data[4];
	uint8_t FDW_Data[4];
	uint8_t CFTW0_Data[4];
	uint8_t CPOW0_Data[2];
	uint8_t SRR_Data[2] = {0xFF,0xFF};
	uint8_t ACR_Data[3] = {0x00,0x00,0x00};
	uint8_t CFR_Data[3] = {0x40,0x43,0x20};
	uint8_t FR1_Data[3] = {0xD0,0x00,0x00};  
		
	ad9959_channel_sel_enable(ch);
	
	AD9959_WriteData(FR1, 3, FR1_Data);
	AD9959_WriteData(CFR, 3, CFR_Data);
	
	// 起始幅度
	AD9959_Get_ACR_Data(amp1, ACR_Data);
	AD9959_WriteData(ACR, 3, ACR_Data);
	
	// 终止幅度
	AD9959_Get_Amp_Data(amp2, Amp_Data);
	AD9959_WriteData(0x0A, 4, Amp_Data);
	
	// 上升步进幅度
	AD9959_Get_Amp_Data(rdw, RDW_Data);
	AD9959_WriteData(RDW, 4, RDW_Data);
	
	// 下降步进幅度
	AD9959_Get_Amp_Data(fdw, FDW_Data);
	AD9959_WriteData(FDW, 4, FDW_Data);
	
	// 设置上升斜率下降斜率	
	AD9959_WriteData(SRR,2,SRR_Data);	

	// 起始相位
	AD9959_Get_CPOW0_Data(phase, CPOW0_Data);
	AD9959_WriteData(CPOW0, 2, CFTW0_Data);
	
	// 起始频率
	AD9959_Get_CFTW0_Data(fre, CFTW0_Data);
	AD9959_WriteData(CFTW0, 4, CFTW0_Data);
	IO_update();
}





