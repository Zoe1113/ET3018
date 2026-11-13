/**************************************************************************
文件名称：	Drv_Key.c
说    明：	按键处理相关函数集合（驱动层、应用层）
作    者:	Liaoy
版    本：	V1.0
芯	  片:	SN8P29XX
备	  注：	请留意本程序release的用法。
修订记录：
**************************************************************************/
#include "Include.h"

#if Func_Ambient
unsigned long L_Disp_Ntc;

void Switch_Temp(void)
{
	L_Disp_Ntc = CToF(g_NtcStep);
	L_Disp_Ntc = Temp_Resolution_Adjust(L_Disp_Ntc);
	Disp_Temp(1,0,uSetFlag.bits.Unit,L_Disp_Ntc);
}
#endif

//按键状态eKeySta
enum eKeyStatus
{
    KeySta_Init = 0,	//按键初始化状态
    KeySta_Dither = 1,	//按键去抖状态
    KeySta_Comfirm = 2,	//按键确认状态
    KeySta_Release = 3	//按键释放状态
} eKeySta;

//按键键值eKeyVal
enum eKeyValue
{
    //OnKey = 0x01,		 //On Key value
    TestKey = 0x01,		 //Test Key value
    ModeKey = 0x10,		 //Mode Key value	
//    SetKey = 0x20,		 //Set Key value  //额温不用
    KeyMask = 0x11		 //按键掩码（ p00 p04 ）
}eKeyVal;

uKey1 uKeyPress;
uKey2 uKeyHold;
uKey3 uKeyRelease;
uKey4 uKeyContinue;

strKey  sTestKey, sModeKey;  //sOnKey,sSetKey,

uint8 g_voicenum;	
/**************************************************************************
函数名称：	void App_KeyProcess(void)
函数功能：	按键功能组合处理子程序（应用层）
输入参数：	无
输出参数：	无
返回值  ：	无
占用空间：	TBD
备    注：	仅适用于Task_ReadyMode状态
与扫键程序不同的是，此函数属于应用层，用于识别不同事件产生对应的任务标志位
比如：
1、长按测量键开机3s进入单位切换；→ 在sleep中处理;ok
2、短按开机键开机；→ ok；
3、长按开机键3s进入设置，或长按设置键3s进入设置；→ 全显的在init模式处理，不全显的在sleep处理；ok
4、Ready模式长按开机键3s进入记忆；→ ok，在本程序中处理；ok
5、Ready模式长按开机键3s到关机再长按3s进入校准；→ ok，在sleep中处理；
6、Ready模式长按开机键并立即长按测量键1.2s进行耳物温切换；→ ok
7、Ready模式检测io进入绑定、系数调整等；ok
8、Ready模式检测耳套；ok
9、长按开机、两次按下测量进入生产态；ok；
**************************************************************************

/**************************************************************************
    函数名称：	void Select_Age(void)
    函数功能：	选择不同年龄分段
    输入参数：	g_AgeSelectNum
    输出参数：	g_AgeSelectNum
    返回值  ：	无
    占用空间：	TBD
****************************************************************************/
void  Select_Age(void)
{
    g_AgeSelectNum ++;
    if(g_AgeSelectNum >3)
    {
        g_AgeSelectNum = 1;
    }

}



/**************************************************************************
    函数名称：	void App_ReadymodeTKeyProcess(void)
    函数功能：	Reaymode下测量键按下，开始测量
    输入参数：	
    输出参数：	无
    返回值  ：	无
    占用空间：	TBD
****************************************************************************/
void App_ReadymodeTKeyProcess(void)
{
    if(uKeyPress.bits.TKeyPress && uKeyRelease.bits.TKeyRelease == 0  && eReadyTask_Sta == Ready_ReadyOk)
    {
        #if Have_Voice_Func  //关闭语音
            PlayStatueParam(2 , 0 , 0);
            PlayStatueParam(1 , Play_Stop,0);
        #endif

        #if Distence_En				//带距离功能
            LTR553_Init();			//初始化测距传感器
        #endif
        eReadyTask_Sta = Ready_DistanceCheck;
        Auto_TurnOff_Time_Sel();
    }


    if((eTestmode_num == Insptectmode || eTestmode_num ==Blackbodymode) && uKeyHold.bits.TKeyHold)
    {
        eMain_Task = Task_Sleepmode;
    }

        //ER2报错长按测量键关机
    if(uKeyHold.bits.TKeyHold && eReadyTask_Sta == Ready_DisEr2)
    {
        eMain_Task = Task_Sleepmode;
        eSleepTask_Sta = Sleep_false;
    }

}

//记忆模式下按测量键的功能
void App_MemModeTKeyProcess(void) 
{
    if(uKeyPress.bits.TKeyPress && eTestmode_num != Insptectmode)
    {
        eSleepTask_Sta = Sleep_false;
        eMain_Task = Task_Sleepmode;
    }

    if(uKeyPress.bits.TKeyPress  && eTestmode_num == Insptectmode && eMain_Task == Task_Memorymode && eReadyTask_Sta == Ready_ReadyOk)
    {
        #if Have_Voice_Func  //关闭语音
            PlayStatueParam(2 , 0 , 0);
            PlayStatueParam(1 , Play_Stop,0);
        #endif

        #if Distence_En				//带距离功能
            LTR553_Init();			//初始化测距传感器
        #endif
        eReadyTask_Sta = Ready_DistanceCheck;
        eMain_Task = Task_ReadyMode;
        lcd_mem_clr();
         Auto_TurnOff_Time_Sel();
    }
}

/**************************************************************************
    函数名称：	void App_SKeyProcess(void)
    函数功能：	开启声音和关闭声音
    输入参数：	
    输出参数：	无
    返回值  ：	无
    占用空间：	TBD
****************************************************************************/
void App_SKeyProcess(void)
{
    if(Port_Set)
    {
        if(!uSetFlag.bits.Voiceflag && !uErrFlag.bits.Er2)
        {
            #if Have_Voice_Func
                PlayStatueParam(2 , 0 , 0);
                PlayStatueParam(1 , Play_VolumeMax,0);
                PlayStatueParam(1 , Play_Stop,0);
                PlayStatueParam(1 , Play_Di,0);
            #else
                BZ_Beep125();
            #endif
            Auto_TurnOff_Time_Sel();
        }
        uSetFlag.bits.Voiceflag = 1;
        lcd_voice_en();				//显示喇叭

    }
    else
    {
        if(uSetFlag.bits.Voiceflag && !uErrFlag.bits.Er2)
        {
            #if Have_Voice_Func
                PlayStatueParam(2 , 0 , 0);
                PlayStatueParam(1 , Play_Stop,0);
                App_PlayVoice3();
            #endif

            #if Vibration
                g_MotorSystick = Vibration_time;   
            #endif  
            Auto_TurnOff_Time_Sel();
        }
        uSetFlag.bits.Voiceflag = 0;
        lcd_voice_clr();				//关闭喇叭

    }

}

//清除按键抬起标志位
void App_KeysReleaseClear(void)
{
    //清除测试键抬起标志位
    if(!uKeyPress.bits.TKeyPress)
    {
        uKeyRelease.bits.TKeyRelease = 0;
    }
    //清除记忆键抬起标志位
    if(!uKeyPress.bits.MKeyPress)
    {
        uKeyRelease.bits.MKeyRelease = 0;
    }
    //清除设置键抬起标志位
    if(!uKeyPress.bits.SKeyPress)
    {
        uKeyRelease.bits.SKeyRelease = 0;
    }   
}   


/**************************************************************************
    函数名称：	void App_MKeyProcess(void)
    函数功能：	记忆键，短按进入记忆。第一次进记忆长按3秒切换模式，长按8秒进入黑体
    输入参数：	
    输出参数：	无
    返回值  ：	无
    占用空间：	TBD
****************************************************************************/
void App_MKeyProcess(void)
{
    static int KEY_Forehead_Obj_Save = 0; //额温和物温切换标志 ，0表示刚进入记忆模式；1表示不是刚入记忆模式或不是记忆模式；2表示进行额物温切换
    static int KEY_Blackbody_Save = 0;	  //黑体切换标志位，0表示不能进行黑体切换，1表示可以进行黑体切换
    if(eReadyTask_Sta == Ready_DisEr2)
    {
        KEY_Forehead_Obj_Save = 0;
    }
    if(uKeyPress.bits.MKeyPress && eTestmode_num == Insptectmode && eMain_Task == Task_ReadyMode && eReadyTask_Sta == Ready_ReadyOk)
    {
        eMain_Task = Task_Memorymode;
    }
    //记忆键按下进入记忆模式
    #if Func_Ambient
    if(uKeyHold.bits.MKeyHold && eMain_Task == Task_ReadyMode &&
        (eReadyTask_Sta == Ready_ReadyOk || eReadyTask_Sta == Ready_DisAir || eReadyTask_Sta == Ready_DisEr2))
    #else
    if(uKeyHold.bits.MKeyHold && eMain_Task == Task_ReadyMode &&
        (eReadyTask_Sta == Ready_ReadyOk || eReadyTask_Sta == Ready_DisEr2))
    #endif
     //额物标志位为0,且记忆键长按；额物标志位置2进行模式切换
    {
        KEY_Forehead_Obj_Save = 2;
        #if Func_Obj //没有物温长按抬起会在显示记忆序号的同时显示时间
            uKeyPress.bits.MKeyPress = 0;
        #endif 
        uKeyRelease.bits.MKeyRelease = 0;
    }
    else if(uKeyRelease.bits.MKeyRelease &&  KEY_Blackbody_Save == 0)
    {
        #if AgeSelectFlag
            if((eTestmode_num == Foreheadmode || eTestmode_num == Blackbodymode) && !uErrFlag.bits.Er2 && eReadyTask_Sta == Ready_ReadyOk) 
            {
                Select_Age();// 年龄选择
                Disp_Gge_Select(g_AgeSelectNum , eTestmode_num);
                Auto_TurnOff_Time_Sel(); // 自动关机
                LED_CloseAll();
                LED_Green_En();		//开启绿光
                g_3s_Count = CountDown_3s;	//开启背光3s倒计时
                Clr_Disp888();
                Disp_Ready();	//首次开机必须显示_ _._
                Disp_ModeSign();	//显示模式符号	
                eMain_Task = Task_ReadyMode;
                eReadyTask_Sta = Ready_Refresh;      //等待时间到后不需要更新显示
                if(uSetFlag.bits.Voiceflag)
                {
                    BZ_Beep125();
                }
                #if Vibration
                else
                {                
                    if(uSetFlag.bits.Voiceflag == 0)                    
                        g_MotorSystick = Vibration_time;                    
                    else
                        g_MotorSystick =0;
                }
                #endif
                
            }
        #endif
    }
    if(uKeyRelease.bits.MKeyRelease)
    {
        uKeyRelease.bits.MKeyRelease = 0;
        KEY_Forehead_Obj_Save = 1;  //额物标志位为1,表示不是刚进入记忆；该标志位在刚进入记忆是置0
        KEY_Blackbody_Save = 0;
        HalKey_Set_KeyMode(Func_Long, &sModeKey);	//模式键为短长按
    }

    if((eTestmode_num == Insptectmode || eTestmode_num ==Blackbodymode) && uKeyHold.bits.MKeyHold)
    {
        KEY_Forehead_Obj_Save = 0;
        KEY_Blackbody_Save = 0;
        HalKey_Set_KeyMode(Func_Long, &sModeKey);	//模式键为短长按
    }

    //生产和黑体模式下，长按测量键关机
    if((eTestmode_num == Insptectmode || eTestmode_num ==Blackbodymode) && uKeyHold.bits.TKeyHold)
    {
        eMain_Task = Task_Sleepmode;
    }
    //第一次进记忆并长按,为额温和物温切换
    if( KEY_Forehead_Obj_Save == 2 && KEY_Blackbody_Save == 0 && eTestmode_num !=Insptectmode && eTestmode_num !=Blackbodymode)
    {
        KEY_Forehead_Obj_Save = 1;//额温和物温切换完成后为1
        KEY_Blackbody_Save = 1; 
        HalKey_Set_KeyMode(Func_Super_Long, &sModeKey);	//记忆键设为超长按
        uKeyHold.bits.MKeyHold = 0;
        sModeKey.g_Key_Hold_cnt = 0;//重新计数
        #if Func_Obj
        #if Func_Ambient
        if((eTestmode_num == Objectmode || eTestmode_num == Foreheadmode ||
            eTestmode_num == Airmode) && !uErrFlag.bits.Er2)
        #else
        if( (eTestmode_num == Objectmode || eTestmode_num == Foreheadmode) && !uErrFlag.bits.Er2 )
        #endif
        {
            lcd_mem_clr();	//M熄灭
            Disp_Testing();
            #if Func_Ambient
            if(eTestmode_num == Objectmode)
            {
                eTestmode_num = Airmode;
            }
            else if(eTestmode_num == Airmode)
            {
                eTestmode_num = Foreheadmode;
            }
            else
            {
                eTestmode_num = Objectmode;
            }
            High_Precision_Flag = 0;
            Clr_Disp888();
            if(eTestmode_num != Airmode)
                Disp_Ready();
            Disp_ModeSign();
            #else
            if( eTestmode_num == Objectmode )
            {
                eTestmode_num = Foreheadmode;
                lcd_forehead_en();	//清除额温标志
                lcd_obj_clr();		//清除物温标志					
            }
            else
            {
                eTestmode_num = Objectmode;
                lcd_forehead_clr();	//清除额温标志
                lcd_obj_en();		//清除物温标志					
            }
            #endif
            Adc_Channel_Init(TPTONTC);//ADC初始化和通道切换
            LED_CloseAll();
            #if Func_LED_White
                LED_White_En();
            #else
                LED_White_Dis();
                LED_Green_En();		//开启绿光
            #endif
            g_3s_Count = CountDown_3s;	//开启背光3s倒计时
            #if AgeSelectFlag
                Disp_Gge_Select(g_AgeSelectNum , eTestmode_num);
            #endif
            eMain_Task = Task_ReadyMode;
            eReadyTask_Sta = Ready_NoRefresh;      //等待时间到后不需要更新显示
            if( uSetFlag.bits.Voiceflag)
            {
                #if Have_Voice_Func
                    PlayStatueParam(2 , 0 , 0);
                    PlayStatueParam(1 , Play_Stop,0);
                    PlayStatueParam(1 , Play_Di,0);
                    App_PlayVoice3();
                #else
                    BZ_Beep50();
                    BZ_Beep50();		//蜂鸣2声
                #endif						
            }
            #if Vibration
            else
            {              
			    g_MotorSystick = Vibration_time;                    
            }
            #endif
        }
        #endif
    }
    //额温切换到物温后
    if(KEY_Blackbody_Save == 1 && uKeyHold.bits.MKeyHold)
    {
        HalKey_Set_KeyMode(Func_Long, &sModeKey);	//模式键为短长按
        KEY_Forehead_Obj_Save = 0;
        KEY_Blackbody_Save = 0;
        //进入黑体
        Clr_Disp();
        lcd_point_en();	//显示小数点
        if( uSetFlag.bits.Voiceflag )
        {
            #if Have_Voice_Func
                AM5BA_Send_Cmd(LL_Stop, SS_Stop, Nodata);
                Delay10ms(5);
                AM5BA_Send_Cmd(LL_Broadcast, SS_Di, Nodata);
            #else
                BZ_Beep400();
                BZ_Beep400();
                BZ_Beep400();
            #endif
        }
        while( !Port_Mode )	//等待释放进入
        {
            //喂狗
            WDTR = 0x5A;
        }
        Disp_CAL();	//显示CAL表示进入黑体模式
        Delay10ms(100);
        Disp_Code(Soft_Code);	//显示程序编码
        #if !Screen_Time //有时间的屏，不需要等待。
            Delay10ms(100);
        #endif
        Disp_Version(Soft_External_Version);	//显示对外程序版本
        Delay10ms(100);
        HalKey_KeyClr();
        Adc_Channel_Init(TPTONTC);//ADC初始化和通道切换	//某些模式会只采集tp故必须切回ntc采集
        #if Func_Ble
            F_Ble_En = Enable;
            if( !Port_Ble_Link && eTestmode_num != Insptectmode)
                lcd_ble_en();//防止连接上之后进入记忆模式蓝牙符号丢失
        #endif
        eTestmode_num = Blackbodymode;	//代表进入黑体模式
        Er2_Display_Sound(RESET);
        eSleepTask_Sta = Sleep_false;	//设置当前任务状态为初始状态
        eMain_Task = Task_ReadyMode;
        eReadyTask_Sta = Ready_Init;	//进入ready模式
    }

}

/**************************************************************************
函数名称：	uint8 HalKey_ReadKeyVal(void)
函数功能：	读取按键键值
输入参数：	P0
输出参数：	无
返回值  ：	L_keydata（按键键值）
占用空间：	TBD
备    注：	无
**************************************************************************/
uint8 HalKey_ReadKeyVal(void)
{
    uint8 L_keydata;
    L_keydata = P0 & KeyMask;
    L_keydata ^= KeyMask;	//低电平按下需异或处理
    return L_keydata;
}

/**************************************************************************
函数名称：	void HalKey_KeyScan(void)
函数功能：	扫键函数
输入参数：	无
输出参数：	uOTKeyFlag、uSMKeyFlag
返回值  ：	无
占用空间：	TBD
备    注：	无
**************************************************************************/
void HalKey_KeyScan(void)
{
    uint8 L_Keydata;
    L_Keydata = HalKey_ReadKeyVal();
//	HalKey_Scan(L_Keydata & OnKey, &sOnKey);
    HalKey_Scan(L_Keydata & TestKey, &sTestKey);
//	HalKey_Scan(L_Keydata & SetKey,  &sSetKey);
    HalKey_Scan(L_Keydata & ModeKey, &sModeKey);
}

/**************************************************************************
函数名称：	void HalKey_KeyScan(void)
函数功能：	扫键函数
输入参数：	无
输出参数：	uOTKeyFlag、uSMKeyFlag、uKeyRelease、g_KeyContinue_Flag、g_KeyPress_Flag、g_KeyHold_Flag
返回值  ：	无
占用空间：	TBD
备    注：	uKeyRelease必须手动清除
**************************************************************************/
void HalKey_Scan(uint8 L_Keydata, strKey *sKey)
{
    switch (sKey->g_Key_Status)
    {
        //按键等待状态
        case KeySta_Init:
            if (L_Keydata) //如有按键按下
            {
                sKey->g_Key_Hold_cnt = 0;
                sKey->g_Key_Val = L_Keydata;
                //uKeyRelease.g_KeyRelease_Flag &= ~L_Keydata;		//抬起必须手动清除
                sKey->g_Key_Status = KeySta_Dither;
            }
            break;
        //按键去抖状态
        case KeySta_Dither:
            if ( sKey->g_Key_Val == L_Keydata )
            {
                sKey->g_Key_Hold_cnt ++;
                if ( sKey->g_Key_Hold_cnt > CNT_Dither)
                {
                    sKey->g_Key_Status = KeySta_Comfirm;
                    uKeyPress.g_KeyPress_Flag |= L_Keydata;	//置已按下标志位
                }
            }
            else
            {
                sKey->g_Key_Status = KeySta_Init;
            }
            break;
        //按键确认状态
        case KeySta_Comfirm:
            if (L_Keydata == sKey->g_Key_Val)
            {
                if (sKey->g_Key_Hold_cnt < 0xFE) //不可超出否则从0开始
                {
                    sKey->g_Key_Hold_cnt ++;
                }
                if (sKey->g_Key_Hold_cnt > sKey->g_Key_preset_cnt)
                {
                    uKeyHold.g_KeyHold_Flag |= L_Keydata;	//置按键长按标志位
                    //如果使能加速按
                    if ( sKey->g_KeyFun & En_Cp )
                    {
                        uKeyContinue.g_KeyContinue_Flag |= L_Keydata;	//置按键加速按标志位
                        sKey->g_Key_Hold_cnt = sKey->g_Key_preset_cnt - CNT_CPInterval;
                    }
                }
            }
            else
            {
                sKey->g_Key_Status = KeySta_Release;
            }
            break;
        //按键释放状态
        case KeySta_Release:
            if (!L_Keydata)
            {
                uKeyHold.g_KeyHold_Flag &= ~sKey->g_Key_Val;
                uKeyPress.g_KeyPress_Flag &= ~sKey->g_Key_Val;
                uKeyContinue.g_KeyContinue_Flag &= ~sKey->g_Key_Val;
                uKeyRelease.g_KeyRelease_Flag |= sKey->g_Key_Val;
                sKey->g_Key_Status = KeySta_Init;
            }
            break;
        default:
            break;
    }
}

/**************************************************************************
函数名称：	void HalKey_Set_KeyMode(uint8 function, struct strKey *sKey )
函数功能：	开机键按键功能设置
输入参数：	mode（短按/长按/超长按/加速按/无设定默认为长按）
输出参数：	sKey->g_KeyFun（按键功能）、sKey->g_Key_preset_cnt（按键计数器初值）
返回值  ：	无
占用空间：	TBD
备    注：	无
**************************************************************************/
void HalKey_Set_KeyMode(uint8 function, strKey *sKey )
{
    switch (function)
    {
        case Func_Short:
            sKey->g_KeyFun &= ~En_Cp; 	//非加速按
            sKey->g_Key_preset_cnt = CNT_Invalid;
            break;
        case Func_Short_Long:
            sKey->g_KeyFun &= ~En_Cp;	//非加速按
            sKey->g_Key_preset_cnt = CNT_ShortLong;
            break;
        case Func_Long:
            sKey->g_KeyFun &= ~En_Cp;	//非加速按
            sKey->g_Key_preset_cnt = CNT_LongPress;
            break;
        case Func_Super_Long:
            sKey->g_KeyFun &= ~En_Cp;	//非加速按
            sKey->g_Key_preset_cnt = CNT_SuperLongPress;
            break;
        case Func_Short_Continue:
            sKey->g_KeyFun |= En_Cp; 	//加速按
            sKey->g_Key_preset_cnt = CNT_EnterCP;
            break;
        default:
            sKey->g_KeyFun &= ~En_Cp; 	//非加速按
            sKey->g_Key_preset_cnt = CNT_LongPress;
            break;
        }
}

/**************************************************************************
函数名称：	void HalKey_KeyClr(void)
函数功能：	清除所有按键信息（非所有，重点部分）
输入参数：	g_KeyHold_Flag、g_KeyPress_Flag、g_KeyRelease_Flag、g_KeyContinue_Flag、g_Key_Val（键值）、g_Key_Status（按键状态）
输出参数：	g_KeyHold_Flag、g_KeyPress_Flag、g_KeyRelease_Flag、g_KeyContinue_Flag、g_Key_Val（键值）、g_Key_Status（按键状态）
返回值  ：	无
占用空间：	TBD
备    注：	无
**************************************************************************/
void HalKey_KeyClr(void)
{
    uKeyHold.g_KeyHold_Flag = 0;
    uKeyPress.g_KeyPress_Flag = 0;
    uKeyRelease.g_KeyRelease_Flag = 0;
    uKeyContinue.g_KeyContinue_Flag = 0;
    //sOnKey.g_Key_Val = 0;
    sTestKey.g_Key_Val = 0;
    //sSetKey.g_Key_Val = 0;
    sModeKey.g_Key_Val = 0;
    //sOnKey.g_Key_Status = 0;
    sTestKey.g_Key_Status = 0;
    //sSetKey.g_Key_Status = 0;
    sModeKey.g_Key_Status = 0;
}
