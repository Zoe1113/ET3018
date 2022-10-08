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
**************************************************************************/
void App_KeyProcess(void)
{
    static int16 sTKey_Time_Count=0,sMKey_Time_Count = 0;
    static char KEY_Mode_Save=0;
    //ready模式使能
    if(( eMain_Task == Task_ReadyMode )||( eMain_Task == Task_Testingmode ))						//在ready模式下
    {
//------------------------------------测量键功能-------------------------------------	
        if( Port_Test==0 && uKeyPress.bits.MKeyPress == 0 && (( eMain_Task == Task_ReadyMode )||( eMain_Task == Task_Testingmode )) )					//测量键处理部分,单次测量
        {
            #if Focus_Distance
                if( F_ReadyOk && sTKey_Time_Count==0)				//如果已经准备好了
                {
                    lcd_mem_clr();
                    F_MemoryMode = 0;		//退出记忆模式标志位
                    eReadyTask_Sta=Ready_NearObject;	//准备进入测量模式							
                }
                else if( sTKey_Time_Count==250 && (Blackbodymode == eTestmode_num || Insptectmode == eTestmode_num))//生产校验模式和黑体模式可以长按关机
                {
                    eMain_Task=Task_Sleepmode;
                    sTKey_Time_Count =0;
                }
            #else
                if( F_ReadyOk && sTKey_Time_Count==0 && g_MotorSystick == 0 )				//如果已经准备好了
                {

                    #if Distence_En==1								//带距离功能
                    LTR553_Init();			//初始化测距传感器
                    #endif
                    lcd_mem_clr();
                    F_MemoryMode = 0;		//退出记忆模式标志位
                    eReadyTask_Sta=Ready_NearObject;	//准备进入测量模式							
                    if( uSetFlag.bits.Voiceflag==1 )
                    {
                        #if Have_Voice_Func
                        PlayStatueParam(2 , 0 , 0);
                        AM5BA_Send_Cmd(LL_Stop, SS_Stop, Nodata); //发送命令强制打断，防止出现语音播报时测量
                        #endif
                    }	
                }
                else if( sTKey_Time_Count==250 )
                {
                    eMain_Task=Task_Sleepmode;
                    sTKey_Time_Count =0;
                }
            #endif

            sTKey_Time_Count++;							//20ms时基
            Auto_TurnOff_Time_Sel();					//按下关机时间清0				
        }
        else
        {
            sTKey_Time_Count =0;
            /************* 声音拨动开关 *****************/
            if(Port_Set)
            {
                if(!uSetFlag.bits.Voiceflag)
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
                //lcd_voiceban_clr();			//熄灭语音关闭标志
            }
            else
            {
                if(uSetFlag.bits.Voiceflag)
                {
                    #if Have_Voice_Func
                        PlayStatueParam(2 , 0 , 0);
                        PlayStatueParam(1 , Play_Stop,0);
                        App_PlayVoice3();
                    #endif
                    Auto_TurnOff_Time_Sel();
                }
                uSetFlag.bits.Voiceflag = 0;
                lcd_voice_en();				//显示喇叭
                //lcd_voiceban_en();
            }

            /************ 模式键 ***********************/           
            if( uKeyPress.bits.MKeyPress  && 0 == F_MemoryMode && 0 == uKeyHold.bits.MKeyHold)   //如果设置按键按下
            {
                F_MemoryMode = 1;					//置进入记忆模式标志位
                uErrFlag.g_ErrFlag = 0;				//清错误标志位
                F_ReadyOk = 1;						//保证不会刷屏和哔哔
                eReadyTask_Sta = Ready_WaitReady;	//保证能够进行通道切换。
                HalKey_Set_KeyMode(Func_Long, &sModeKey);	//模式键为长按                    
                KEY_Mode_Save =0;	     
                uKeyRelease.bits.MKeyRelease = 0;                             
            }
            else if( uKeyPress.bits.MKeyPress && KEY_Mode_Save == 0  && uKeyHold.bits.MKeyHold && Blackbodymode != eTestmode_num && Insptectmode != eTestmode_num)
            {
                KEY_Mode_Save = 2;
                uKeyPress.bits.MKeyPress = 0;
                uKeyRelease.bits.MKeyRelease = 0;
                sMKey_Time_Count++;
            }
            
            if(uKeyRelease.bits.MKeyRelease)
            {
                KEY_Mode_Save = 1;
            }

            if(sMKey_Time_Count)
            {
                sMKey_Time_Count++;
                if(0 == uKeyHold.bits.MKeyHold)
                    sMKey_Time_Count = 0;
                if(sMKey_Time_Count >250)
                {
                    sMKey_Time_Count = 0;
                    Clr_Disp();
                    lcd_point_en();	//显示小数点
                    if( uSetFlag.bits.Voiceflag )
                    {
                        #if Have_Voice_Func
                            PlayStatueParam(2 , 0 , 0);
                            PlayStatueParam(1 , Play_Stop,0);
                            PlayStatueParam(1 , Play_Di,0);
                        #else
                            BZ_Beep400();
                            BZ_Beep400();
                            BZ_Beep400();
                        #endif
                    }
                    else
                    {
                        #if Vibration
			                g_MotorSystick =Vibration_time;
                        #endif
                    }
                    while( !Port_Mode );	//等待释放进入
                    Disp_CAL();	//显示CAL表示进入黑体模式
                    Delay10ms(100);
                    Disp_Code(Soft_Code);	//显示程序编码
                    Disp_Version(Soft_External_Version);	//显示对外程序版本
                    Delay10ms(100);
                    #if !Screen_Time //国内屏增加版本显示
                    Disp_Version(Soft_External_Version);	//显示对外程序版本
                    Delay10ms(100);
                    #endif
                    HalKey_KeyClr();
                    #if Func_Ble
                    eBle_Sta = Ble_Disable;	
                    F_Ble_En = Disable;
			        F_Ble_Blink = Disable;	//关闪烁
                    #endif
                    F_Enter_Get_Ntc = 0;	//某些模式会只采集tp故必须切回ntc采集
                    eTestmode_num = Blackbodymode;	//代表进入黑体模式
                    eSleepTask_Sta = Sleep_false;	//设置当前任务状态为初始状态
                    eMain_Task = Task_ReadyMode;
                    eReadyTask_Sta = Ready_Init;	//进入ready模式
                }
            }
            if( KEY_Mode_Save==2 )
            {
                #if Func_Obj
                    //按下设置键，耳温、额温互相切换
                    if( (eTestmode_num == Objectmode || eTestmode_num == Foreheadmode) )
                    {
                        uKeyHold.bits.MKeyHold = 0;
                        //uKeyRelease.bits.MKeyRelease = 1;
                        Disp_Testing();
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
                        //切换模式，各标志位初始化
                        F_FirstBroadcast = 0;
                        F_DispNtc_Time_Date_En = 1;		//使能显示环温、日期、时间(记忆序号显示时会禁用)
                        g_50ms_Count = DispTime_Init;	//循环显示时间、日期、ntc计时器赋初值
                        F_Enter_Get_Ntc = 0;	//重新采集ntc
                        F_MemoryMode = 0;	//退出记忆模式（可能）
                        F_ReadyOk = 0;		//置未准备好标志位
                        F_Disp_Ready = 1;	//置刷新_ _._标志位
                        F_ReadyWait = 1;	//置立即进入Readywait标志位
                        uErrFlag.g_ErrFlag = 0;	//清除所有错误
                        eMain_Task == Task_ReadyMode;
                        eReadyTask_Sta = Ready_NtcMeas;
                        LED_CloseAll();
                        #if Func_LED_White
                            LED_White_En();
                        #else
                            LED_White_Dis();
                        #endif
                        g_3s_Count = CountDown_3s;	//开启背光3s倒计时
                        if(  uSetFlag.bits.Voiceflag==1)
                        {
                            #if Have_Voice_Func
                                PlayStatueParam(2 , 0 , 0);
                                PlayStatueParam(1 , Play_Stop,0);
                                PlayStatueParam(1 , Play_Di,0);
                                    //eAMK_PlayStatus = Play_Di;
                                
                            #else
                                BZ_Beep50();
                                BZ_Beep50();		//蜂鸣2声
                            #endif						
                        }
                    }
                #else
                    uKeyHold.bits.MKeyHold = 0;
                    //切换模式，各标志位初始化                  
                    F_MemoryMode = 0;	//退出记忆模式（可能）
                    //F_ReadyOk = 0;		//置未准备好标志位
                    //F_Disp_Ready = 1;	//置刷新_ _._标志位
                    //F_ReadyWait = 1;	//置立即进入Readywait标志位
                    uErrFlag.g_ErrFlag = 0;	//清除所有错误
                    LED_CloseAll();
                #endif	
                KEY_Mode_Save =0;
            }
        }
    }

//增加距离校准新进入方式
    if(( eMain_Task == Task_InitMode )&&( eInitTask_Sta != Init_Set))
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
