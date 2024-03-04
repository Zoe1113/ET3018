/**************************************************************************
文件名称：	App_InitMode.c
说    明：	待机模式（应用层）
作    者:	Liaoy
版    本：	V1.0
芯	  片:	SN8P29XX
备    注:
修订记录：
**************************************************************************/
#include "Include.h"

eInitModeTask eInitTask_Sta;

void App_InitMode(void)
{
    switch( eInitTask_Sta )
    {
        //初始化设置
        case Init_Set:
            g_voicenum = 0 ;

            Drv_Adc_Init();	//AD设置
            Drv_Adc_Channel_Set(ACM_ACM);
            Delay1ms(5);

            #if Func_debug
                Drv_UartTX_Init();
            #endif

            //默认跳到下个状态
            eInitTask_Sta = Init_Disp;

            //EEPROM参数校验(如果校验和识别码都错则初始化数据，如果仅校验和错误则报错)
            Parm_AutoCheck();
            Voice_Check();//声音拨动开关状态确认

            break;

        //全显蜂鸣，并读取参数（实测500ms）
        case Init_Disp:
            //低电压检测
            LBD_Chk();
            if( uStaFlag.bits.LowBat )
            {
                Clr_Disp();
                lcd_bat_en();	//显示低电压符号；
                Auto_TurnOff_Time_Sel();	//关机时间选择
                eInitTask_Sta = Init_Err;
                if(  uSetFlag.bits.Voiceflag ==1 )
                {
                    #if Have_Voice_Func
                        PlayStatueParam(2 , 0 , 0);
                        PlayStatueParam(1 , Play_Lowbat,0);
                    #endif					
                }

                if(g_Memorymode_Flag)
                {
                    uKeyRelease.bits.TKeyRelease = 1;	//防止上电低电按两下才关机
                    g_Memorymode_Flag = 0;
                    g_MemoryToTest_counter = 0;
                }
            }
            else
            {
                if(!g_Memorymode_Flag)
                {
                    Disp_All();
                    F_LED_Enable = Enable;	//开启背光
                    lcd_voice_en();				//显示喇叭
                    if(  uSetFlag.bits.Voiceflag ==1 )
                    {
                        #if Have_Voice_Func
                        PlayStatueParam(2 , 0 , 0);
                        PlayStatueParam(1 , Play_VolumeMax,0);
                        PlayStatueParam(1 , Play_Di,0);
                        #else
                            BZ_Beep125();
                        #endif					
                    }
                }
                //默认跳到下个状态
                eInitTask_Sta = Init_ADDoff;
                if(g_Memorymode_Flag)
                {
                    eInitTask_Sta = Init_End;
                    Adc_Channel_Init(TPTONTC);//ADC初始化和通道切换
                }
            }
            break;

        //采集Adc的Doff值
        case Init_ADDoff:
            //Adc Doff采集，14笔*0.016ms=224ms(采14，丢4，去最大最小，求8平均)，实测300ms
            if( Get_Adc_Avg() )
            {
                g_AdcDoff = g_AdcSum;
                Drv_PGA_Init(Adc_PGA_Gain);
                Drv_Adc_Channel_Set(ACM_ACM);
                eInitTask_Sta = Init_OpDoff;
            }
            break;

        //采集PGA的Doff值
        case Init_OpDoff:
            //Adc offset采集，14笔*0.016ms=224ms(采14，丢4，去最大最小，求8平均)，实测300ms
            if( Get_Adc_Avg() )
            {
                g_OpDoff = g_AdcSum;
                // Drv_Adc_Offset_Set( Offset_25 );
                // eInitTask_Sta = Init_OpOffsetDoff;
                Adc_Channel_Init(TPTONTC);//ADC初始化和通道切换
                eInitTask_Sta = Init_Ntc;
            }
            break;


        //采集thermistor温度
        case Init_Ntc:
            //计算ntc，保证环温可以显示，224*2=448ms（实测700ms）
            if( Get_Ntc_Count() )
            {
                Ntc_Caculate();
                NtcTable_Check();
                if( !uErrFlag.bits.Er2 )	//此处错误不做处理
                {
                    NtcTable_Find();
                }

                eInitTask_Sta = Init_Wait;
                HalKey_Set_KeyMode(Func_Short_Long, &sModeKey);	//模式键为短长按
    
            }
            break;

        //错误处理
        case Init_Err:
            //等待关机
			if ( uKeyPress.bits.TKeyPress & uKeyRelease.bits.TKeyRelease )
            {
                eInitTask_Sta = Init_Set;	//将当前状态设置为初始状态
                eMain_Task = Task_Sleepmode;
            }
            break;

        //1.5s全显背光等待
        case Init_Wait:
            if( !F_LED_Enable )
            {
                #if Func_LED_White
                    LED_White_En();
                #else
                    LED_White_Dis();
                #endif
                g_3s_Count = CountDown_3s;	//开启背光3s倒计时
                eInitTask_Sta = Init_Key;
            }
            break;

        //按键判断
        case Init_Key:
            if( uKeyPress.bits.TKeyPress )				//判断celiang键是否按下
            {
                if(Port_Set)
                {
                    if(!uSetFlag.bits.Voiceflag)
                    {
                        g_voicenum++;
                    }
                    uSetFlag.bits.Voiceflag = 1;
                }
                else
                {
                    if(uSetFlag.bits.Voiceflag)
                    {
                        g_voicenum++;
                    }
                    uSetFlag.bits.Voiceflag = 0;
                }
                //必须等待on键释放才退出判断,否则进入ready会立刻关机
                if( uKeyRelease.bits.TKeyRelease )      //如果按键松开了
                {
                    eInitTask_Sta = Init_End;           //进入结束任务
                }
                else if(( uKeyHold.bits.MKeyHold  )&&( uKeyRelease.bits.MKeyRelease  ))
                {
                    Clr_Disp();
                    lcd_obj_en();
                    Clr_All_Memory();
                    uSetFlag.bits.Unit = Unit_C;	//进入检验态默认C
                    NtcTableWider_Check();
                    eTestmode_num = Insptectmode;	//非任务切换，仅改变测量模式而已		
                }
                #if Distence_En
                    else if( g_voicenum >= 2)
                    {
                        g_voicenum = 0 ;
                        Clr_Disp();
			            Disp_JLI();
			            eMain_Task = Task_Discali;	
                    }
                #endif
            }
            else
                eInitTask_Sta = Init_End;

            break;

        //初始化任务结束，还原当前任务为初始状态
        case Init_End:
        
            eInitTask_Sta = Init_Set;		//任务切换必须将当前任务状态设定为初始状态
            if(g_Memorymode_Flag)
            {
                eMain_Task = Task_Memorymode;	//切换到下一个任务
                eReadyTask_Sta = Ready_ReadyOk;
                g_Memorymode_Flag = 0;
            }
            else
            {
                HalKey_KeyClr();	//清除所有按键信息
                eMain_Task = Task_ReadyMode;	//切换到下一个任务
                eReadyTask_Sta = Ready_Init;
                #if !Nation
                    lcd_bat_clr();
                #endif
                //白色背光亮起时，显示待测量界面

                Clr_Disp888();
                Disp_Ready();	//首次开机必须显示_ _._
                Disp_Unit();		//显示单位
                Disp_ModeSign();	//显示模式符号	
                App_SKeyProcess(); //设置键
                Disp_Gge_Select(3);

                HalKey_Set_KeyMode(Func_Long, &sModeKey);	//模式键为短长按
                #if Distence_En==1								//带距离功能
                    LTR553_DisInit();	
                #endif
                #if Vibration
                    if(uSetFlag.bits.Voiceflag == 0)                
                        g_MotorSystick =Vibration_time;                
                    else
                        g_MotorSystick =0;
                #endif
           } 
            break;

        //默认保留
        default:
            break;
    }
}


void Set_Reset(void)
{
	g_Hour = 0;
	g_Minute = 0;
	g_Day = 1;
	g_Month = 1;
	g_Year = Default_Year;
	g_Second = 0;
	uSetFlag.bits.TimeFormat = TimeFormat_24H;	//默认24小时制
	uSetFlag.bits.Unit_Change = Unit_Change_En;	//默认单位可切换
	
	#if Func_Ble
		uSetFlag.bits.BleEnable = Enable;
	#endif

}