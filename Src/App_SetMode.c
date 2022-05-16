/**************************************************************************
文件名称：	App_SetMode.c
说    明：	设置模式（应用层）
作    者:	Liaoy
版    本：	V1.0
芯	  片:	SN8P29XX
备    注:
修订记录：
**************************************************************************/
#include "Include.h"

//消隐用的变量， left表示左边消隐，right为右边消隐
#define left 0
#define right 1


uint8 g_Blink;				//消隐的位  0：左边  1：右边
uint8 g_Blink_count;		//消隐时间(10ms时间基准)，此处设定为50，意为500ms
bit F_UpdateValue;			//更新设置值
bit F_UpdateMenu;			//更新设置项，即为是否需要更新显示屏
bit F_FirstEnter_SetMode;	//首次进入设置态标志位，主要时初始化按键等一次就可
eSetModeTask eSetTask;		//创建参数设置结构体


void App_SetMode(void)
{
    static uint8 L_MaxDay;			//日期偏移，判断2月是否需要多一天
    uint8 L_Buf;

    //第一次进入必须刷新，原RatioModify和unit模式合并到设置态
    //单位切换能否合并关键在于按键的功能是否一样
    if( !F_FirstEnter_SetMode )									//如果是第一次进入
    {
        F_DispNtc_Time_Date_En = 0;								//关闭日期环温显示的标志位
        F_FirstEnter_SetMode = 1;								//打开标志位，防止多次执行
        F_UpdateMenu = 1;										//首次需显示设置项
        g_Blink_count = 0;										//10ms消隐用计数器清空

/*初始化侧按键为短按 （之前为开机键，新款3011由于改为旋转头开机取消了开机按钮，改为侧按键）*/
         HalKey_Set_KeyMode(Func_Short, &sModeKey);

/*初始化测量键为加速按,此处3011没有做改动*/
         HalKey_Set_KeyMode(Func_Short_Continue, &sTestKey);
        Auto_TurnOff_Time_Sel();	//自动关机的时间从新开始倒计时

        /*** 请特别注意不同型号此处设定 ***/
        // HalKey_KeyClr();	//清除所有按键信息
        // //保证首次设置键长按不快进
        // uKeyRelease.bits.TKeyRelease = 1;
        //保证首次开机键长按不切换（开机长按进设置态适用）
        //uKeyPress.bits.OKeyPress = 0;
        /*******************************/

        //上电复位由于未使能，故无法播报（设计就是无法播报）
        Voice_Check();
        if(  uSetFlag.bits.Voiceflag ==1 )
        {
            #if Have_Voice_Func
            PlayStatueParam(2 , 0 , 0);
                PlayStatueParam(1 , Play_Stop,0);
                PlayStatueParam(1 , Play_Di,0);
            #endif			
        }



       //if( eMain_Task == Task_ParamModifymode )
       //    eSetTask = Set_Emission;
       //else
       //{
            /*****  判断当前月的最大值  ****/
            L_MaxDay = MonthTable[g_Month-1];
            if( g_Month == 2)
            {
                if( LeapYear_Judge(g_Year) )
                    L_MaxDay ++;	//闰年2月份加1天
            }
            if( g_Day > L_MaxDay )
                g_Day = L_MaxDay;

            if( uSetFlag.bits.Unit_Change == Unit_Change_En )
                eSetTask = Set_Unit;
#if Screen_Time
            else
                eSetTask = Set_TimeFormate;
#else
            else                                //使用过内屏 没有时间设置 所以只有国外版有设置 单位和语种
				eSetTask = Set_VoiceLang;
#endif
        //}
            

        //绑定检测判断，放这里的作用(只允许绑定厂在设置态进入，逼员工必须开机全显后进入)
        Cal_Inspect_Detect();
    }

    //侧按键按下并抬起后才触发切换设置项并更新显示(ET3011首发)
    if( uKeyPress.bits.MKeyPress )							//如果侧按键按下了
    {
        uKeyPress.bits.MKeyPress = 0;						//清除按下标志位，只是已经执行
        Auto_TurnOff_Time_Sel();							//自动关机时间重新赋值
        F_UpdateMenu = 1;									//跟新显示屏的标志位
        eSetTask ++;										//切换到下一个参数设置

        if (eMain_Task == Task_Setmode)
        {
#if Have_VoiceLang_Change
                if (eSetTask > Set_VoiceLang)	//删除设置界面对声音开关的设置
                    eSetTask = Set_End;
#else
    #if Screen_Time
                if (eSetTask > Set_Day)
                    eSetTask = Set_End;
    #else
                if (eSetTask > Set_Unit)
					eSetTask = Set_End;
    #endif
#endif		
        }
        else
        {
            if (eSetTask > Set_TableNum)
                eSetTask = Set_End;
        }
    }

    if( uKeyPress.bits.TKeyPress )						//如果测量键按下					
    {
        uKeyRelease.bits.TKeyRelease = 0;				//清除按键松开标志位
        Auto_TurnOff_Time_Sel();						//按下关机时间清0
    }

    //测量键按下则立即触发累加并更新显示（ET06）
    if( !uKeyRelease.bits.TKeyRelease )					//如果测量键没有抬起
    {
        if( uKeyPress.bits.TKeyPress )					//如果测量按键按下
        {
            uKeyPress.bits.TKeyPress = 0;				//清除按下标志位
            F_UpdateValue = 1;							//打开数值增加标志位
        }

        if( uKeyHold.bits.TKeyHold )					//如果测量键长按
        {
            F_UpdateValue = 1;							//打开数值增加标志位
            uKeyHold.bits.TKeyHold = 0;					//清除长按标志位
        }
    }

    //当前设置项处理(短按递增/长按快进递增)
    if( F_UpdateValue )									//如果设置值得标志位有打开
    {
        F_UpdateValue = 0;								//关闭标志位
        F_UpdateMenu = 1;								//修改参数后必须立刻更新显示
        switch( eSetTask )								//当前的模式
        {
#if Screen_Time
            //时制
            case Set_TimeFormate:						//12或者24小时设置模式
                uSetFlag.bits.TimeFormat = ~uSetFlag.bits.TimeFormat;
                break;

              //时
            case Set_Hour:
                g_Hour ++;
                if( g_Hour > 23 )
                    g_Hour = 0;
                break;

              //分
            case Set_Minute:
                g_Minute ++;
                if( g_Minute > 59 )
                    g_Minute = 0;
                break;

              //年
            case Set_Year:
                g_Year ++;
                if( g_Year > 2099 )
                    g_Year = 2019;
                //判定日是否要更新
                L_MaxDay = MonthTable[g_Month-1];
                if( g_Day > L_MaxDay )
                    g_Day = L_MaxDay;
                break;

              //月
            case Set_Month:
                g_Month ++;
                if( g_Month > 12 )
                    g_Month = 1;

                L_MaxDay = MonthTable[g_Month-1];
                if( g_Month == 2)
                {
                    if( LeapYear_Judge(g_Year) )
                        L_MaxDay ++;	//闰年2月份加1天
                }
                if( g_Day > L_MaxDay )
                {
                    g_Day = L_MaxDay;
                    Disp_Time(0,uSetFlag.bits.TimeFormat,g_Month,g_Day);
                }
                break;

               //日
            case Set_Day:
                g_Day ++;
                if( g_Day > L_MaxDay )
                    g_Day = 1;
                break;

              //发射率
            // case Set_Emission:
            //    g_Emission ++;
            //    if( g_Emission > 100 )
            //        g_Emission = 96;
            //    break;
#endif
              //单位
            case Set_Unit:
                uSetFlag.bits.Unit = ~uSetFlag.bits.Unit;
                break;

              //语种
            #if Have_Voice_Func
            case Set_VoiceLang:
                if( g_LLCode == lang_En)
                    g_LLCode = lang_Ch;
                else
                    g_LLCode = lang_En;
                break;

              //语音开关
            /*case Set_VoiceOnOff:
                uSetFlag.bits.Voiceflag = ~uSetFlag.bits.Voiceflag;
                break;*/
            #endif



             //表格选项
            case Set_TableNum:
                uStaFlag.bits.TableNum = ~uStaFlag.bits.TableNum;
                break;

              //关机
            default:
                break;
        }
    }

    //设置项切换处理(更新显示)
    if( F_UpdateMenu )
    {
        F_UpdateMenu = 0;
        switch( eSetTask )
        {
#if Screen_Time
            //时制
            case Set_TimeFormate:
                if( uSetFlag.bits.TimeFormat )
                    Disp_12H();
                else
                    Disp_24H();
                break;

              //时
            case Set_Hour:
                Disp_Time(1,uSetFlag.bits.TimeFormat,g_Hour,g_Minute);
                g_Blink = left;		//左消隐
                break;

              //分
            case Set_Minute:
                Disp_Time(1,uSetFlag.bits.TimeFormat,g_Hour,g_Minute);
                g_Blink = right;	//右消隐
                break;

              //年
            case Set_Year:
                Disp_Year(g_Year);
                g_Blink = right;	//右消隐
                break;

              //月
            case Set_Month:
                Disp_Time(0,uSetFlag.bits.TimeFormat,g_Month,g_Day);
                g_Blink = left;		//左消隐
                break;

               //日
            case Set_Day:
                Disp_Time(0,uSetFlag.bits.TimeFormat,g_Month,g_Day);
                g_Blink = right;	//右消隐
                break;

              //发射率
            // case Set_Emission:
            //    Clr_Disp();
            //    Disp_Temp(0,0,0, (uint16)g_Emission*10);
            //    break;
#endif

              //语种
            #if Have_Voice_Func
            case Set_VoiceLang:
                if( g_LLCode == lang_En)
                    Disp_En();
                else
                    Disp_Ch();
                lcd_voice_en();
    
                break;

              //语音开关
            /*case Set_VoiceOnOff:
                if(  uSetFlag.bits.Voiceflag )
                {
                    Disp_On();
                    lcd_voice_en();

                    AM5BA_SPI_Init();
                    AM5BA_Power_Enable();
                    PlayStatueParam(2 , 0 , 0);
                    PlayStatueParam(1 , Play_VolumeMax,0);
                    PlayStatueParam(1 , Play_Di,0);
                }
                else
                {
                    Disp_OFF();
                    lcd_voice_en();
                }
                break;*/
            #endif

              //单位
            case Set_Unit:
                if(g_Blink_count>51)
                    Disp_Unit();
                else
                    Clr_Disp();		
                F_UpdateMenu =1;	
                break;


             //表格选项
            case Set_TableNum:
                if( uStaFlag.bits.TableNum )
                    Disp_Table2();
                else
                    Disp_Table1();
                break;

              //关机保存参数，并还原当前任务变量
            default:
                I2C_masterInit();
                L_Buf = (uStaFlag.g_StatusFlag >> 2) & 0x01;
                I2C_Byte_W(I2C_Add_Table, L_Buf);				//保存黑体修正表格
                Delay1ms(5);

                //语种
                #if Have_Voice_Func
                    if( g_LLCode == lang_En)
                        I2C_Byte_W(I2C_Add_Voice, lang_En);		//保存当前语音语言
                    else
                        I2C_Byte_W(I2C_Add_Voice, lang_Ch);		//保存当前语音语言
                    Delay1ms(5);
                    AM5BA_Power_Disable();
                #endif

                I2C_Disable();

                //还原变量，保证下次进入首先初始化起始设置项
                F_FirstEnter_SetMode = 0;
                //Port_Ble_En = 1;  //蓝牙断电，失能
                Port_Power = 1; //蓝牙断电，失能
                
                //进入关机
                eMain_Task = Task_Sleepmode;
                break;
        }
    }

    //非加速按时启动消隐
    if( !uKeyContinue.bits.TKeyContinue )
        Time_Blink();
}

/**************************************************************************
函数名称：	void Time_Blink(void)
函数功能：	消隐、显示当前设置项
输入参数：	g_Blink
输出参数：	lcd
返回值  ：	无
占用空间：	TBD
备    注：	20ms作为时基
**************************************************************************/
void Time_Blink(void)
{
    g_Blink_count ++;
#if Screen_Time
    //消隐
    if( g_Blink_count == 1 )
    {
        //年月日时分使能消隐
        switch( eSetTask )
        {
            case Set_Hour:
            case Set_Minute:
            case Set_Year:
            case Set_Month:
            case Set_Day:
                Clr_SetTime(g_Blink);	//消隐当前设置项
                break;
            default:
                break;
        }
    }
    //显示
    if( g_Blink_count == 51 )
    {
        switch( eSetTask )
        {
              //时
            case Set_Hour:
              //分
            case Set_Minute:
                Disp_Time(1,uSetFlag.bits.TimeFormat,g_Hour,g_Minute);
                break;

              //年
            case Set_Year:
                Disp_Year(g_Year);
                break;

              //月
            case Set_Month:
               //日
            case Set_Day:
                Disp_Time(0,uSetFlag.bits.TimeFormat,g_Month,g_Day);
                break;

            default:
                break;
        }
    }
#endif
    if(	g_Blink_count >= 102 )
        g_Blink_count = 0;
}
