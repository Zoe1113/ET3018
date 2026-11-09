/**************************************************************************
文件名称：	App_ReadyMode.c
说    明：	测量前等待就绪模式（应用层）
作    者:	Liaoy
版    本：	V1.0
芯	  片:	SN8P29XX
备    注:
修订记录：
**************************************************************************/
#include "Include.h"

eReadyModeTask eReadyTask_Sta;

//bit F_Er1_First = 0;	//首次出现Er1错误
bit F_Er2_First = 0;	//首次出现Er2错误
bit F_FirstBroadcast = 0;	//首次开机播报clean语音

/*************** 关于本程序的说明 *******************
修改前请仔细阅读！！！
1、错误讯息规则：
Lo/HI/ER1/ER3/ER4：必须等待5s时间到，并更新ntc后，才会显示———，既可以关机、也可以进入记忆，也可以切换模式；
Er2：自更新，当错误消失后，无需等待5s，立即更新ntc后，才显示———，同时无法进入记忆模式，只能关机，也无法切换模式，同时也无法响应测量出Er1；
ER6：自更新，耳套拔出立即会恢复，无需等待5s，立即更新ntc后，才显示———，同时无法进入记忆模式，只能关机和切换模式，同时也无法响应测量出Er1；
正常测量结束（有温度显示）：汇编是测量结束立即采集ntc，5s完成后不会返回重新采集ntc，已修改成必须返回采集ntc，对临床无实质影响；
2、错误产生时机：
LO/HI/ER3/ER4发生在测量中，ER1/ER2/ER6发生在ready时，所以ER1/ER2/ER6时会刷新覆盖LO/HI/ER3/ER4，而ER2全显最高，其次ER6，再次ER1，最后LO/HI/ER3/ER4
3、错误讯息优先级：
Er2>Er6>Er1>Lo=Hi=Er3=Er4，这些错误可能会同时产生，但同时只会显示优先权高的错误，故可以用枚举替代
建议任何错误产生时都将上一个错误标志位清0，但本程序从长远考虑，不做枚举替代，防止出现错误同时产生，同时需要显示的情况---已修改都清0，因为ET不存在同时显示的情况
4、耳温模式：只采集一次ntc后，实时采集tp，其他模式均为实时采集ntc；
5、由于错误显示也可以进入记忆态，请特别注意第4点的通道切换；
6、尤其注意该程序这几个状态的跳转逻辑，修改程序必须测试该逻辑！
**************************************************/


/*************************************************
无间隔的改法：
1、Er1/Er3/Er4均取消，lo和hi不刷屏，注意说明书修改；
2、不再默认亮绿灯；
3、这种无间隔程序语音不合适！
*************************************************/

void App_ReadyMode(void)
{

    App_ReadymodeTKeyProcess();//测量键
    App_SKeyProcess(); //设置键
    App_MKeyProcess(); //模式键
    App_KeysReleaseClear(); //清除按键抬起标志位
    
    Cal_Inspect_Detect(); //进入绑定和校准

    #if AgeSelectFlag
        Disp_Gge_Select(g_AgeSelectNum , eTestmode_num);
    #endif



    static uint8 Far_Count=0;			//距离过远计时
    switch( eReadyTask_Sta )
    {
        //初始化
        case Ready_Init:
            #if !Nation
                lcd_bat_clr();
            #endif
            HalKey_KeyClr();	//清除所有按键信息		
            Far_Count = 0;
            #if Func_Ble
                F_Ble_En = Enable;		//开启蓝牙
            #endif
			eReadyTask_Sta = Ready_Refresh; 
            break;

		//这两个为人为增加的过渡状态
		case Ready_Refresh:
            Clr_Disp888();
			Disp_Ready();	//首次开机必须显示_ _._
            #if !Func_LED_White
                LED_CloseAll();
                LED_Green_En();		//开启绿光
                g_3s_Count = CountDown_3s;	//开启背光3s倒计时
            #endif 
            eReadyTask_Sta = Ready_WaitReady;
            
            break;
		//这两个为人为增加的过渡状态
		case Ready_NoRefresh:
            eReadyTask_Sta = Ready_WaitReady;
			break;
        //等待就绪状态更新显示
        case Ready_WaitReady:
            Disp_Unit();		//显示单位
            Disp_ModeSign();	//显示模式符号	
			// 开机时如果为耳温模式需要做已就绪提示
			uErrFlag.g_ErrFlag = 0;
            Auto_TurnOff_Time_Sel();//自动关机
            eReadyTask_Sta = Ready_ReadyOk;
            #if Func_Ambient
            if(eTestmode_num == Airmode)
                eReadyTask_Sta = Ready_DisAir;
            #endif		//当准备好，才可以跳到Ready_ReadyOk
            break;

        //已就绪状态
        #if Func_Ambient
        case Ready_DisAir:
            uStaFlag.bits.Fever = 0;
            F_Mem_FirstEnter = 0;
            if(!uErrFlag.bits.Er2)
            {
                Disp_Unit();
                Disp_ModeSign();
                Clr_Gge_Select();
                Switch_Temp();
            }
            break;
        #endif
        case Ready_ReadyOk:
            uStaFlag.bits.Fever = 0;
            F_Mem_FirstEnter = 0;
            break;

        //ER2报错处理
        case Ready_DisEr2:
            Er2_Display_Sound(RUN);      //Er2的声音显示
        break;

        case Ready_DistanceCheck:								//等待靠近物体
            LED_CloseAll();//关闭背光
            App_TestModeInit();
            High_Precision_Flag = 0;
            #if Distence_En==1								//带距离功能
                if(eTestmode_num == Foreheadmode)			//21/04/24 新增只有额温模式进行距离检测
                {
                    if(LTR553_Disval_back()>g_Distance)
                    {
                        Disp_Testing();
                        eMain_Task = Task_Testingmode;			//进入测量模式	
                        LCD_Location_Hints_Disshow();           //隐藏额温枪动画
                        Disp_Unit();
                        LTR553_DisInit();	
                        Far_Count = 0;		
                    }
                    else
                    {
                        if( Far_Count<50 )
                            Far_Count++;
                        else
                        {
                            Disp_Dis_err(); 
                            LCD_Location_Hints_Show();
                            lcd_unit_c_clr();
                            lcd_unit_f_clr();
                            lcd_forehead_en();
                        }
                    }	
                }
                else
                {
                    if(eTestmode_num == Insptectmode)//清除高精度显示第二位小数
                    {
                        lcd15 = 0x00;
                        lcd16 = 0x00;
                    }
                    Disp_Testing();
                    eMain_Task = Task_Testingmode;			//进入测量模式	
                    LCD_Location_Hints_Disshow();           //隐藏额温枪动画
                    Disp_Unit();
                    LTR553_DisInit();
                }
            #else				//不带距离功能
                if(eTestmode_num == Insptectmode)//清除高精度显示第二位小数
                {
                    lcd15 = 0x00;
                    lcd16 = 0x00;
                }
                Disp_Testing();
                eMain_Task = Task_Testingmode;			//进入测量模式
            #endif
            break;

        default:
            break;
    }


}

/**************************************************************************
函数名称：	void Er2_Display_Sound(bit cmd)
函数功能：	Er2错误的蜂鸣和显示
输入参数：	cmd->   0：运行蜂鸣和等待恢复   1：复位Er2错误
输出参数：	无
返回值  ：	无
占用空间：	TBD
**************************************************************************/
void Er2_Display_Sound(bit cmd)
{
    static uint8 Er2_First_Enter = 0;      //注意该标志需要在关机时清零，否则在报Er2时关机，开机后第一次出现Er2时没有蜂鸣。
    if(cmd == RESET)
    {
        Er2_First_Enter = 0;             //提前退出函数，防止在清零该标志位时会蜂鸣。
        goto END;                         //使用跳转语句跳到函数末尾，复位程序时蜂鸣
    }

    if(Er2_First_Enter == 0)
    {
        Disp_ErrMsg();		//显示错误代码
        Disp_ModeSign();	//显示模式符号	
        Er2_First_Enter = 1;
        Auto_TurnOff_Time_Sel();
        lcd_mem_clr();
        #if Have_Voice_Func
            PlayStatueParam(2 , 0 , 0);
            PlayStatueParam(1 , Play_Stop,0);
            g_DiDo = uErrFlag.g_ErrFlag;
            PlayStatueParam(1 , Play_Errmsg,0);
        #else
            BZ_Beep50();
            BZ_Beep50();
            BZ_Beep50();
            BZ_Beep50();
        #endif
    }
    else
    {
        if(uErrFlag.bits.Er2 == 0)
        {
            Er2_First_Enter = 0;
            #if Have_Voice_Func
                PlayStatueParam(2 , 0 , 0);
                PlayStatueParam(1 , Play_Di,0);
            #else
                BZ_Beep50();
                BZ_Beep50();		//蜂鸣2声
            #endif		
            eReadyTask_Sta = Ready_Refresh;         //Er2恢复，更新显示
        }
    }
END: ;        //跳转到此处。结束程序
}
