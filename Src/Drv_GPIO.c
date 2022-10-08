/**************************************************************************
文件名称：	Drv_GPIO.c
说    明：	GPIO初始化函数集合（驱动层）
作    者:	Liaoy
版    本：	V1.0
芯	  片:	SN8P29XX
修订记录：
**************************************************************************/
#include "Include.h"
int8 g_MotorSystick=0;		//振动马达的剩余时间
/**************************************************************************
函数名称：	Cal_Inspect_Detect()
函数功能：	校准模式、绑定模式入口检测
输入参数：	Port_Debug、Port_Cal
输出参数：	uSetFlag
返回值  ：	无
占用空间：	TBD
备    注：	无
**************************************************************************/
void Cal_Inspect_Detect(void)
{
	//绑定检测模式、校温检测模式、系数调整模式判断
	if( !Port_Debug && Port_Cal )
	{
		//if ( eTestmode_num == Insptectmode )
		//{
		//	LED_CloseAll();
		//	eMain_Task = Task_ParamModifymode;	//生产模式短路debug口则进入系数调整模式
		//}
		//else
		//{
			eSetTask = Set_Unit;		//设置态恢复状态
			F_FirstEnter_SetMode = 0;
			eMain_Task = Task_BondTestmode;	//用户模式下短路debug进入绑定检测模式
		//}
	}

	//设置态决不允许进入校温，汇编和C的程序结构不一样，未初始化adc
	if( !Port_Cal && !Port_Debug && eMain_Task == Task_ReadyMode )
	{
		eMain_Task = Task_Calimode;		//用户模式下短路debug和cal进入校温模式
	}
	
	if( !Port_Cal && Port_Debug && eTestmode_num == Insptectmode )//生产模式短路cal口使用高精度切屏显示
	{	
		High_Type =1;
	}
	if(eTestmode_num != Insptectmode)
	{
		High_Type = 0;
	}
}

/**************************************************************************
函数名称：	CF_Check()
函数功能：	单位状态、单位可切换状态查询
输入参数：	Port_CF、Port_Change_CF
输出参数：	uSetFlag
返回值  ：	无
占用空间：	TBD
备    注：	无
**************************************************************************/
void CF_Check(void)
{
	//单位状态检测
//	uSetFlag.bits.Unit = Unit_C;
//	if( !Port_CF )
//	{
//		uSetFlag.bits.Unit = Unit_F;
//	}

	//2022.0307修改：王琪；LCD闪烁增加电荷泵，IO口不够用，去除CF口，改为绑定
	#if( !Func_unit )
		uSetFlag.bits.Unit = Unit_C;
	#else
		uSetFlag.bits.Unit = Unit_F;
	#endif

	//单位可切换状态检测
	uSetFlag.bits.Unit_Change = Unit_Change_En;
	if( !Port_Change_CF )
	{
		uSetFlag.bits.Unit_Change = Unit_Change_Dis;
	}
}

/**************************************************************************
函数名称：	Voice_Check()
函数功能：	语音开关状态查询
输入参数：	Set_Port
输出参数：	uSetFlag.bits.Voiceflag
返回值  ：	无
占用空间：	TBD
备    注：	无
**************************************************************************/
void Voice_Check(void)
{
    if(Port_Set)
        uSetFlag.bits.Voiceflag = 1;
    else
        uSetFlag.bits.Voiceflag = 0;
}

/**************************************************************************
函数名称：	GPIO_Init()
函数功能：	IO口初始化设置
输入参数：	P0、P1、P2、P3、P4、P5
输出参数：	P0、P1、P2、P3、P4、P5
返回值  ：	无
占用空间：	TBD
备    注：	无
**************************************************************************/
void GPIO_Init(void)
{
	//SDA/SCL输出为0(因为采用的是硬体I2C),按键输入上拉高电平,XIN/XOUT输入不上拉低,白光输出不上拉低
	//0: input mode, 1: output mode
	P0M = 0x2C;			//0b0010 1100
	//0: disable pullup, 1: enable pullup, pull resistor = 200k
	P0UR = 0x13;		//0b0001 0011
	//0: low level, 1: high level
	P0 = 0x33;			//0b0011 0011

#if Have_Voice_Func
	//橙色不上拉输出0,MISO输入不上拉高电平,MOSI输出不上拉高电平,SCK输出不上拉高电平,TX输入不上拉高电平（防止向BLE供电）,RX输入不上拉,触摸输入上拉高电平,BLE_Busy输入不上拉
	//0: input mode, 1: output mode
	P1M = 0x4D;			//0b0100 1101
	//0: LCD functon pin, 1: IO pin
	P1SEG = 0xFF;		//均为普通IO口
	//0: disable pullup, 1: enable pullup, pull resistor = 200k
	P1UR = 0x40;		//0b0100 0000
	//0: low level, 1: high level
	P1 = 0xBF;			//0b1011 1111
#else
	//橙色不上拉输出0,MISO输入不上拉高电平,MOSI输出不上拉高电平,SCK输出不上拉高电平,TX输入不上拉高电平（防止向BLE供电）,RX输入不上拉,触摸输入上拉高电平,BLE_Busy输入不上拉
	//0: input mode, 1: output mode
	P1M = 0x4F;			//0b0100 1111
	//0: LCD functon pin, 1: IO pin
	P1SEG = 0xFF;		//均为普通IO口
	//0: disable pullup, 1: enable pullup, pull resistor = 200k
	P1UR = 0x40;		//0b0100 0000
	//0: low level, 1: high level
	P1 = 0xBD;			//0b1011 11101    //P16低电平语音使能
#endif

	//LVD输入不上拉低电平,CF/C/F/CAL/Debug输入上拉高电平,RGB输出不上拉高电平
	//0: input mode, 1: output mode
	P5M = 0xE4;			//0b11100100
	//0: LCD functon pin, 1: IO pin
	P5SEG = 0xFF;		//0b11111111
	//0: disable pullup, 1: enable pullup, pull resistor = 200k
	P5UR = 0x1A;		//0b00011010
	//0: low level, 1: high level
	P5 = 0xFA;			//0b11111010

	//P23-P27为seg口，LINK脚输入 不上拉 高,EN输出 上拉 低，MOTOR脚输出 不上拉 低
	//0: input mode, 1: output mode
	P2M = 0x05;			//0b0000 0101
	//0: LCD functon pin, 1: IO pin
	P2SEG = 0x07;		//0b0000 0111,P23-P27均为LCD口
	//0: disable pullup, 1: enable pullup, pull resistor = 200k
	P2UR = 0x00;		//0b0000 0000
	//0: low level, 1: high level
	P2 = 0x03;			//0b0000 0011

	//0: input mode, 1: output mode
	P3M = 0x00;			//均为LCD口
	//0: LCD functon pin, 1: IO pin
	P3SEG = 0x00;		//均为LCD口
	//0: disable pullup, 1: enable pullup, pull resistor = 200k
	P3UR = 0x00;		//均为LCD口
	//0: low level, 1: high level
	P3 = 0x00;			//均为LCD口

	//0: input mode, 1: output mode
	P4M = 0x00;			//均为LCD口
	//0: LCD functon pin, 1: IO pin
	P4SEG = 0x00;		//均为LCD口
	//0: disable pullup, 1: enable pullup, pull resistor = 200k
	P4UR = 0x00;		//均为LCD口
	//0: low level, 1: high level
	P4 = 0x00;			//均为LCD口
}


/**************************************************************************
函数名称：	GPIO_PowerDown()
函数功能：	IO口初始化设置
输入参数：	P0、P1、P2、P3、P4、P5
输出参数：	P0、P1、P2、P3、P4、P5
返回值  ：	无
占用空间：	TBD
备    注：	无
**************************************************************************/
void GPIO_PowerDown( void )
{
	//SDA/SCL输出为0(因为采用的是硬体I2C),按键输入上拉高电平,XIN/XOUT输入不上拉0,E2供电口输出不上拉0
	//0: input mode, 1: output mode
	P0M = 0x0C;			//0b00101100
	//0: disable pullup, 1: enable pullup, pull resistor = 200k
	P0UR = 0x33;		//0b00110011
	//0: low level, 1: high level
	P0 = 0x3F;			//0b00110011

#if !Func_Ble
	//BLE_BUSY输出0,BZ不上拉输出0,MISO/MOSI/SCK/TX均输出不上拉低电平,CE输出上拉高电平
	//0: input mode, 1: output mode
	P1M = 0x5E;			//0b01011110
	//0: LCD functon pin, 1: IO pin
	P1SEG = 0xFF;		//均为普通IO口
	//0: disable pullup, 1: enable pullup, pull resistor = 200k
	P1UR = 0x41;		//0b01000001
	//0: low level, 1: high level
	P1 = 0x41;			//0b 0100 0001

	//P23-P27为seg口，BLE_Link、BLE_EN、MOTOR均输出低电平,其他均为输入上拉高电平
	//0: input mode, 1: output mode
	P2M = 0x07;			//0b00000111
	//0: LCD functon pin, 1: IO pin
	P2SEG = 0x07;		//0b00000111,P23-P27均为LCD口
	//0: disable pullup, 1: enable pullup, pull resistor = 200k
	P2UR = 0x00;		//0b00000011
	//0: low level, 1: high level
	P2 = 0x00;			//0b00000000
#else
	//BLE_BUSY输出0,BZ不上拉输出0,MISO/MOSI/SCK/TX均输出不上拉低电平,CE输出上拉高电平
	//0: input mode, 1: output mode
	P1M = 0xFE;			//0b 1111 1110
	//0: LCD functon pin, 1: IO pin
	P1SEG = 0xFF;		//均为普通IO口
	//0: disable pullup, 1: enable pullup, pull resistor = 200k
	P1UR = 0x41;		//0b 0100 0001
	//0: low level, 1: high level
	P1 = 0x41;			//0b 0100 0001

	//P23-P27为seg口，BLE_Link、BLE_EN、MOTOR均输出低电平,其他均为输入上拉高电平
	//0: input mode, 1: output mode
	P2M = 0x07;			//0b 0000 0111
	//0: LCD functon pin, 1: IO pin
	P2SEG = 0x07;		//0b00000111,P23-P27均为LCD口
	//0: disable pullup, 1: enable pullup, pull resistor = 200k
	P2UR = 0x00;		//0b 0000 0000
	//0: low level, 1: high level
	P2 = 0x00;			//0b 0000 0000
#endif

    //LVD输入不上拉低电平,CF/C/F输出不上拉0，CAL/Debug输入上拉高电平,RGB输入上拉高
    //0: input mode, 1: output mode
    P5M = 0x06;			//0b00000110
    //0: LCD functon pin, 1: IO pin
    P5SEG = 0xFF;		//0b11111111
    //0: disable pullup, 1: enable pullup, pull resistor = 200k
    P5UR = 0xF9;		//0b11111001
    //0: low level, 1: high level
    P5 = 0xF9;			//0b11111001
	

	//0: input mode, 1: output mode
	P3M = 0x00;			//均为LCD口
	//0: LCD functon pin, 1: IO pin
	P3SEG = 0x00;		//均为LCD口
	//0: disable pullup, 1: enable pullup, pull resistor = 200k
	P3UR = 0x00;		//均为LCD口
	//0: low level, 1: high level
	P3 = 0x00;			//均为LCD口

	//0: input mode, 1: output mode
	P4M = 0x00;			//均为LCD口
	//0: LCD functon pin, 1: IO pin
	P4SEG = 0x00;		//均为LCD口
	//0: disable pullup, 1: enable pullup, pull resistor = 200k
	P4UR = 0x00;		//均为LCD口
	//0: low level, 1: high level
	P4 = 0x00;			//均为LCD口
}
void Motor_Run(void)
{
	if( g_MotorSystick>0 )
	{
		Port_Motor = 1;
	//	g_MotorSystick--;
	}
	else
	{
		Port_Motor =0;
	}
	
}