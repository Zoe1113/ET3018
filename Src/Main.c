/**************************************************************************
文件名称：	ET3018 & ET3017-2988
说    明：	三色背光、语音、蓝牙、单位焊接选择、非接触、1s无间隔测量
程序编码：	
		
版    本：	V1.0
适用 PCB:	ET18 PCB(Z)
芯	  片:	SN8P2988
作    者:	WangZhuang
修订记录：
V1.0：
    

**************************************************************************/
#include "Include.h"
extern uint8 Ble_Waittostart;      //等待重连的延时
//主程序
uint8 Text_Readyok;			//准备进入测量模式
uint16 distance_get;	
uint16 Key_Time_Count;					//测量键按下的时间计数
void main(void)
{
	//系统时钟设定
 	OSCM = 0x00;		//开启内置IHRC=8M，外置低速晶振32768，Fcpu=Normal mode
	Delay1ms(5);

	//部分参数设置，如年月日时分秒
	g_Hour = 0;
	g_Minute = 0;
	g_Day = 1;
	g_Month = 1;
	g_Year = 2023;
	g_Second = 0;
	uSetFlag.bits.TimeFormat = TimeFormat_24H;	//默认24小时制
	uSetFlag.bits.Unit = Unit_C;	//默认C单位
	
	#if Soft_Code == 453
		uSetFlag.bits.Unit = Unit_F;	//默认F单位
	#endif
	#if Soft_Code == 454
		uSetFlag.bits.Unit = Unit_F;	//默认F单位
	#endif

	uSetFlag.bits.Unit_Change = Unit_Change_En;	//默认单位可切换

	uSetFlag.bits.BleEnable = Enable;

	GPIO_Init();//IO口设置
	Lcd_Init();	//Lcd设置
	//LVD_Init();	//低电压设置
	CF_Check();	//单位状态确认

	TC1Init();	//TC1设置（10ms）
	T0Init();	//开启RTC中断
	FGIE = 1;	//使能总中断等

	

	eTestmode_num = Foreheadmode;	//默认额温模式

	//低电压检测
	//LVD_Chk();
	LBD_Chk();
	if( uStaFlag.bits.LowBat )
	{
		Clr_Disp();
		lcd_bat_en();
		Auto_TurnOff_Time_Sel();	//关机时间选择
		eMain_Task = Task_InitMode;
		eInitTask_Sta = Init_Err;
	}
	else
	{
		eMain_Task = Task_Sleepmode;
		eSleepTask_Sta = Sleep_true;
	}

	//EEPROM参数校验(如果校验和识别码都错则初始化数据，如果仅校验和错误则报错)
	Param_Check();
	if( uErrFlag.bits.Er5 )
	{
		if( uStaFlag.bits.Identify )
		{
			Param_Init();
			Param_Check();
			if( uErrFlag.bits.Er5 )
			{
				Clr_Disp();
				Disp_ErrMsg();	//显示错误信息(此处设计为如果初始化成功，则不会显示错误信息，如果依然Er1则报错)
				while ( Port_Mode );
				eMain_Task = Task_Sleepmode;
			}
		}
		else
		{
			Clr_Disp();
			Disp_ErrMsg();	//显示错误信息
			while ( Port_Mode )
			{
				if( !Port_Debug && !Port_Cal )
				{
					Param_Init();
					Disp_PAS();
				}
			}
			eMain_Task = Task_Sleepmode;
		}
	}

	

   
		if( !Port_Debug && Port_Cal )
		{
			eSetTask = Set_Unit;		//设置态恢复状态
			F_FirstEnter_SetMode = 0;
			eMain_Task = Task_BondTestmode;	//用户模式下短路debug进入绑定检测模式
		}


    #if Have_Voice_Func
		#if Nation == 0
			g_LLCode = lang_Ch;
		#else
			g_LLCode = lang_En;
		#endif
        I2C_masterInit();
        if( g_LLCode == lang_En)
            I2C_Byte_W(I2C_Add_Voice, lang_En);		//保存当前语音语言
        else
            I2C_Byte_W(I2C_Add_Voice, lang_Ch);		//保存当前语音语言
        I2C_Disable();
	#endif
    
    Voice_Check();//声音拨动开关状态确认

	while(1)
	{
		//10ms基本定时器
		if(F_10ms)
		{
			F_10ms=0;
			Time_Creat_20ms_50ms();
			//App_Beep();	//蜂鸣 取消轮询，改为硬延时蜂鸣20221012，防止快按测量报错一直蜂鸣
            #if Vibration
			Motor_Run();
            #endif
		}

		//20ms任务轮询
		if(F_20ms)
		{
			F_20ms = 0;

			//扫描按键状态
			HalKey_KeyScan();

			//具体按键处理
			App_KeyProcess();	

			//三色背光
			if( F_LED_Enable )
				Light_RGB();

			if( (eMain_Task == Task_ReadyMode )||( eMain_Task == Task_Momorymode ))
			{
				//3s背光倒计时
				Led_CountDown_3s();
			}

			//自动关机
			if (eMain_Task == Task_Momorymode ||eMain_Task == Task_ReadyMode || eMain_Task == Task_Setmode || eMain_Task == Task_InitMode || eMain_Task == Task_Unitmode  )  //||  eMain_Task == Task_ParamModifymode
				Auto_TurnOff();
		}

		//50ms更新显示时间
 		if(F_50ms)
		{
			F_50ms = 0;

			//开机全显外都可以使能日期、时间、环温循环显示
			if( F_DispNtc_Time_Date_En )
				Disp_Time_Date_Ambient();
			
			//额温滚屏
			if(F_Disp_Dash)
				Disp_Dash();

			//蓝牙超时计数器
			#if Func_Ble
				g_ble_ack_timeout ++;
			#endif
		}

		//500ms更新显示
 		if(F_500ms)
		{
			F_500ms = 0;

			//系统时间更新
			Update_SysTime();

			#if !Screen_Time
				if(High_Precision_Flag)
				Disp_High_Precision(uSetFlag.bits.Unit,High_Precision);
			#endif

			//开机全显外都可以使能闪烁
			if( F_DispNtc_Time_Date_En )
				Disp_Colon();
#if Nation
			//低电压闪烁
			if( eMain_Task==Task_InitMode|| eMain_Task == Task_BondTestmode )//避免全显时闪烁
			{
			}
			else if( eMain_Task==Task_Setmode || eMain_Task==Task_Sleepmode|| eMain_Task==Task_Calimode)//设置和关机，校准时不显示
			{
				lcd_bat_clr();
				lcd_fullbat_clr();
			}
			else
			{
				if(uStaFlag.bits.midBat != 1 && uStaFlag.bits.LowBat != 1)
				{//正常电压
					lcd_fullbat_en();
					lcd_bat_en();
				}
				else if(uStaFlag.bits.LowBat != 1 && uStaFlag.bits.midBat == 1)
				{
					lcd_bat_xor();
					lcd_fullbat_clr();
				}
			}
#endif
			#if Func_Ble
				//蓝牙超时时间累加
				g_ble_timeout ++;
				//蓝牙标志闪烁
				if( F_Ble_Blink && F_Ble_En && eMain_Task != Task_Calimode && eMain_Task != Task_Sleepmode && eMain_Task != Task_BondTestmode)
					lcd_ble_xor();
				if( Ble_TimeoutErr==eBle_Sta )    //如果在断线状态，长时间拉低
				{
					Ble_Waittostart++;
				}				
			#endif
		}
		if(  uSetFlag.bits.Voiceflag==1)
		{
			#if Have_Voice_Func
				if(  uSetFlag.bits.Voiceflag )
					App_PlayVoice3();
			#endif			
		}


		//仅用户模式的耳温、额温、物温启用蓝牙传输，其他均不启动蓝牙传输
		#if Func_Ble
			if( uSetFlag.bits.BleEnable == Enable )
			{
				if( eMain_Task != Task_BondTestmode && ( eTestmode_num == Foreheadmode || eTestmode_num == Objectmode ) )
					App_BleMode();
			}
		#endif
		
		//主任务(10ms轮询，因为ADC基本是16ms，不可以20ms）
		if( F_10ms_task )
		{
			F_10ms_task = 0;

			switch(eMain_Task)
			{
				//开机初始化状态（即全显前的流程）
				case Task_InitMode:
					App_InitMode();
					break;

				//全显后测量前这一阶段等待就绪状态
				case Task_ReadyMode:
					App_ReadyMode();
					break;

				//测量模式任务（里面细分耳温、额温、物温、生产、黑体）
				case Task_Testingmode:
					App_TestingMode();
					break;

				//设置模式任务
				case Task_Setmode:
					App_SetMode();
					break;

				//校准模式任务
				case Task_Calimode:
					App_CaliMode();
					break;

				//绑定模式任务
				case Task_BondTestmode:
					App_BondTestMode();
					break;

				//参数调整模式任务
				//case Task_ParamModifymode:
				//	App_SetMode();
				//	break;

				//关机模式任务
				case Task_Sleepmode:
					if(eTestmode_num == Insptectmode )
						Clr_All_Memory();				
					App_Sleep();
					break;

				//标配保留
				default:
					break;
			}
		}
	}
}

