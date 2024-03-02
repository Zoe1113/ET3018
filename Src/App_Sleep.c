/**************************************************************************
文件名称：	App_Sleep.c
说    明：	关机模式（应用层）
作    者:	Liaoy
版    本：	V1.0
芯	  片:	SN8P29XX
修订记录：
**************************************************************************/
#include "Include.h"

eSleep_Status eSleepTask_Sta;


void App_Sleep(void)
{
    static uint8 l_buf;
    static uint16 L_TestPressTime=0;
    
    switch ( eSleepTask_Sta )
    {
        //关机初始化
        case Sleep_false:
            //请养成习惯，还原主任务相关变量
            //如果进入过检验模式或黑体模式，则需初始化
            if( eTestmode_num == Insptectmode)
            {
                eTestmode_num = Foreheadmode; //防止生产模式关机后直接进入设置模式自动关机时间错误
                Set_Reset();    //重置日期设置
                CF_Check();     //重置单位设置
	            Clr_All_Memory(); //清除记忆
            }
            //如果进入过检验模式或黑体模式，则需初始化
			if( eTestmode_num == Blackbodymode )
			{
                eTestmode_num = Foreheadmode; //防止生产模式关机后直接进入设置模式自动关机时间错误
			}
            //主要变量初始化（错误清0）
            uStaFlag.g_StatusFlag &= 0x02;
            uErrFlag.g_ErrFlag = 0;
            F_Er2_First = 0;
            g_MotorSystick =0;
            High_Precision_Flag = 0;
            Er2_Display_Sound(RESET);
            //各任务状态初始化
            eReadyTask_Sta = Ready_Init;
            eInitTask_Sta = Init_Set;
            eBle_Sta = Ble_Disable;	

            if(  uSetFlag.bits.Voiceflag ==1 )
            {
                #if Have_Voice_Func
                    F_FirstBroadcast = 0;
                    PlayStatueParam(2 , 0 , 0);
                    PlayStatueParam(1 , Play_Stop,0);
                #endif				
            }

            //记忆状态初始化
            F_Mem_FirstEnter = 0;
            //时间、日期、环温循环清0
            F_FirstEnter_SetMode = 0;
            #if !Have_Voice_Func
                Drv_BZ_Disable();
            #endif
            LED_CloseAll();	//关背光

            Disp_OFF();
            Delay10ms(50);
            Clr_Disp();
            uSetFlag.bits.PowerFirst = 1;
            eSleepTask_Sta = Sleep_waitkey;

            break;

        //等待按键释放
        case Sleep_waitkey:     	//如果关机时长按测量键，进入黑体

        if( uKeyPress.bits.TKeyPress || uKeyPress.bits.MKeyPress)
        {
           
        }
        else
        {
            eSleepTask_Sta = Sleep_true;
        }
        break;

        //完全关机状态
        case Sleep_true:
            #if Distence_En				//带距离功能
                 LTR553_DisInit();//关闭测距
            #endif
       
            Drv_UartTX_Disable();	//关UART功能
            I2C_Disable();		//关I2C
            GPIO_PowerDown();	//IO口省电设置

            FCLKMD = 1;			//切到Slow mode
            NOP(2);
            FSTPHX = 1;			//关IHRC
            NOP(2);
            FDA1EN = 0;			//关DAC1
            FDA2EN = 0;			//关DAC2
            FOPA1EN = 0;		//关OP1
            FOPA2EN = 0;		//关OP2
            FAMPEN = 0 ;		//关PGA
            FPCHPEN = 0 ;		//关PGA chopper
            FACHPEN = 0 ;		//关ADC chopper
            FADC1EN = 0 ;		//关ADC1
            FADC2EN = 0;		//关ADC2
            FAVEN = 0 ;			//关AVE电压
            FACMEN = 0 ;		//关ACM电压
            FAVDDREN = 0 ;		//关avddr电压
            FBGCHP = 0;			//关bandgap chooper
            FBGREN = 0 ;		//关bandgap电压
            FLCDBNK = 1 ;		//All of the LCD dots off
            FLCDEN = 0 ;		//关LCD
            FLCDMOD0 = 1 ;
            FLCDMOD1 = 1 ;		//LCD Mode All OFF
            FLBTEN = 0 ;		//关低电压检测
            FTC0ENB = 0;		//关TC0 timer
            FTC1ENB = 0;		//关TC1 timer
            FTC2ENB = 0;		//关TC2 timer
            INTEN0 = 0;			//所有中断除能
            INTEN1 = 0;			//所有中断除能
            FGIE = 0 ;			//关总中断
            FCPUM1 = 1;		//Green mode（不能关T0模块）
            NOP(2);

            //无按键按下
            l_buf = 1;
            //Port_Ble_En = 1;  //蓝牙断电，失能
            Port_Power = 1;   //蓝牙断电，失能
            while(l_buf)
            {
                #if Nation
                    while(Port_Test && Port_Mode)//如果按键没有按下 && Port_Test
                    {	
                        //喂狗
		                WDTR = 0x5A;				
                        if( FT0IRQ )
                        {
                            FT0IRQ = 0;
                            //Update_SysTime();	//系统时间更新
                            FCPUM1 = 1;		//Green mode（不能关T0模块）
                            NOP(2);
                        }
                    }
                    Delayus(40);	//green mode fcpu=32768/4=8k，是normal模式的250分之一，故实际延迟去抖为50ms
                    if(!Port_Mode || !Port_Test)
                    {
                        l_buf = 0;
                    } 
                #else
                    #if Soft_Code == 751
                        while(Port_Test && Port_Mode)//如果按键没有按下 && Port_Test
                        {		
                            //喂狗
		                    WDTR = 0x5A;				
                            if( FT0IRQ )
                            {
                                FT0IRQ = 0;
                                Update_SysTime();	//系统时间更新
                                FCPUM1 = 1;		//Green mode（不能关T0模块）
                                NOP(2);
                            }
                        }
                        Delayus(40);	//green mode fcpu=32768/4=8k，是normal模式的250分之一，故实际延迟去抖为50ms
                        if(!Port_Mode || !Port_Test)
                        {
                            l_buf = 0;
                        } 
                    #else 
                        while(Port_Test)//如果按键没有按下 && Port_Test
                        {	
                            //喂狗
		                    WDTR = 0x5A;					
                            if( FT0IRQ )
                            {
                                FT0IRQ = 0;
                                Update_SysTime();	//系统时间更新
                                FCPUM1 = 1;		//Green mode（不能关T0模块）
                                NOP(2);
                            }
                        }
                        Delayus(40);	//green mode fcpu=32768/4=8k，是normal模式的250分之一，故实际延迟去抖为50ms
                        if(!Port_Test)
                        {
                            l_buf = 0;
                        } 
                    #endif
                	
                #endif	
            }

            FSTPHX = 0;		//开IHRC
            NOP(2);
            FCLKMD = 0;		//关Slow模式
            NOP(2);

            GPIO_Init();	//IO口设置
            Lcd_Init();		//Lcd设置
            TC1Init();		//TC1设置（10ms）
            FGIE = 1;

            HalKey_KeyClr();	//清所有按键信息
            HalKey_Set_KeyMode(Func_Long, &sTestKey);	//测量键设为短长按
            HalKey_Set_KeyMode(Func_Long, &sModeKey);	//模式键为短长按
            l_buf = 0;
            eSleepTask_Sta = Sleep_wakeup;
            break;

        //按键唤醒等待
        case Sleep_wakeup:
            l_buf ++;
            //去抖80ms，保证扫键程序执行
            if( l_buf > 8 )
            {
                //模式键长按3s切换单位进入设置
                if( uKeyPress.bits.MKeyPress )
                {
                    if( uKeyHold.bits.MKeyHold && !uStaFlag.bits.LowBat)
                    {
                        Voice_Check();
                        if( uSetFlag.bits.Voiceflag == 1 )
                        {
                            #if Have_Voice_Func
                                PlayStatueParam(2 , 0 , 0);
                                PlayStatueParam(1 , Play_Stop,0);
                                PlayStatueParam(1 , Play_Di,0);
                            #else		
                                BZ_Beep125();
                            #endif
                        }
                        #if Vibration
                            else
                            {
                                //振动
                                Port_Motor = 1;
                                Delay10ms(25);
                                Port_Motor = 0;
                                
                            }
                        #endif  
                        eSleepTask_Sta = Sleep_false;	//还原当前任务状态
                        eMain_Task = Task_Setmode;
                        #if !Nation
                            if( uSetFlag.bits.Unit_Change == Unit_Change_En)
                            {
                                Disp_Unit();
                            }
                            #if Have_VoiceLang_Change
                                else
                                {
                                    if( g_LLCode == lang_En)
                                        Disp_En();
                                    else
                                        Disp_Ch();
                                }
                            #else
                                else
                                #if Soft_Code == 751
                                    eMain_Task = Task_Setmode;
                                #else 
                                    eMain_Task = Task_Sleepmode;
                                #endif
                            #endif
                        #endif
                        //进入设置态和快进为同一按键适用（当然非同一个按键也适用这样的写法）
                        HalKey_KeyClr();	//清除所有按键信息
                        if( uSetFlag.bits.Unit_Change == Unit_Change_En)
                            Disp_Unit();
                        else
                        {
                            Disp_24H();
                        }
                        
                        while(!Port_Mode)
                        {
                            //喂狗
		                    WDTR = 0x5A;
                        }
                        //F_MemoryMode=1;
                    }
                }
                else
                {
                    eSleepTask_Sta = Sleep_true;	//默认关机
                    if( uKeyPress.bits.TKeyPress )
                    {
                        eSleepTask_Sta = Sleep_End;	//只有开机键运行开机
                        Auto_TurnOff_Time_Sel();
                    }
                }

            }
            break;

        //结束睡眠
        case Sleep_End:
            eSleepTask_Sta = Sleep_false;
            eMain_Task = Task_InitMode;
            eTestmode_num = Foreheadmode;	//开机进入额温模式
            Port_Ble_En = 0;  //蓝牙使能准备
            g_AgeSelectNum = 3;//开机时默认年龄选择36+
            HalKey_Set_KeyMode(Func_Long, &sTestKey);	//测量键设为短长按
            HalKey_Set_KeyMode(Func_Short_Long, &sModeKey);	//模式键为短长按
            #if Have_Voice_Func
                AM5BA_SPI_Init();
                AM5BA_Power_Enable();
                PlayStatueParam(2 , 0 , 0);
                PlayStatueParam(1 , Play_Stop,0);

            #endif
            break;
        default:
            break;
    }
}
