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
    static uint8 Far_Count=0;			//距离过远计时
    //Disp_VoiceFlag();
    switch( eReadyTask_Sta )
    {
        //初始化
        case Ready_Init:
            Clr_Disp();
            Disp_Ready();	//首次开机必须显示_ _._
            Disp_Unit();	//显示单位
            HalKey_KeyClr();	//清除所有按键信息		
            F_ReadyOk = 0;		//置未准备好标志位
            F_Disp_Ready = 0;	//置不刷新_ _._标志位
            g_50ms_Count = DispTime_Init;	//循环显示时间、日期、ntc计时器赋初值
            if( eTestmode_num != Insptectmode )
                F_DispNtc_Time_Date_En = 1;		//使能显示环温、日期、时间
            Far_Count = 0;
            #if Func_Ble
                F_Ble_En = Enable;		//开启蓝牙
            #endif

            eReadyTask_Sta = Ready_NtcMeas;
            break;

        //ntc温度采集状态
        case Ready_NtcMeas:
            //计算ntc，保证环温可以显示，256*2=512ms（实测700ms）
            //这里有个很明显和源程序的区别在于物温、生产、黑体模式，并非一定要等到ntc一组采集结束才继续
            if( Get_Ntc_Count() )
            {
                Ntc_Caculate();
                NtcTable_Check();
                if( eTestmode_num == Insptectmode )
                {
                    NtcTableWider_Check();
                }
                NtcTable_Find();
                eReadyTask_Sta = Ready_ErrMsg;
            }
            break;

        //错误处理状态
        case Ready_ErrMsg:

            if( F_ReadyOk )
                eReadyTask_Sta = Ready_NtcMeas;
            else
                eReadyTask_Sta = Ready_WaitReady;			//默认跳转到下个任务，等待


            //有错则未就绪并退出记忆模式
            if( uErrFlag.g_ErrFlag )
            {
                F_MemoryMode = 0;	//退出记忆模式
                F_ReadyOk = 0;		//置未准备好标志位

                //Er2需恢复才继续
                if( uErrFlag.bits.Er2 )
                {
                    eReadyTask_Sta = Ready_NtcMeas;	//ntc错误循环采集Er2
                    F_Disp_Ready = 1;	//便于Er2恢复直接更新显示
                    if( !F_Er2_First )
                    {
                        Auto_TurnOff_Time_Sel();	//关机时间选择
                        F_Er2_First = 1;
                        
                        if(  uSetFlag.bits.Voiceflag ==1 )
                        {
                            #if Have_Voice_Func
                            PlayStatueParam(2 , 0 , 0);
                                g_DiDo = uErrFlag.g_ErrFlag;
                                PlayStatueParam(1 , Play_Errmsg,0);
                                //eAMK_PlayStatus = Play_Errmsg;
                            #else
                                BZ_Beep125();
                                BZ_Beep125();
                                BZ_Beep125();
                                BZ_Beep125();
                            #endif

                        }
                    Disp_ErrMsg();		//显示错误代码
                    }
                }
                else
                {
                    uErrFlag.g_ErrFlag=0;
                }
                
            }
            else
            {
                if(( F_Er2_First==1 )&&( uErrFlag.bits.Er2==0 ))   //ER2出现过错误并且已经恢复
                {
                    if(  uSetFlag.bits.Voiceflag ==1 )
                    {
                        #if Have_Voice_Func
                        PlayStatueParam(2 , 0 , 0);
                            PlayStatueParam(1 , Play_Di,0);
                            //eAMK_PlayStatus = Play_Di;
                        #else
                            BZ_Beep50();
                            BZ_Beep50();		//蜂鸣2声
                        #endif							
                    }
    

                }				
            }
            
            break;

        //等待就绪状态更新显示
        case Ready_WaitReady:
            //判断是否更新显示
            if( F_Disp_Ready )
            {
                F_Er2_First = 0;
                Disp_Ready();
            }
            Disp_Unit();		//显示单位
            if( !F_MemoryMode )								//不在记忆模式
            {
                lcd_forehead_clr();	//清除额温标志
                lcd_obj_clr();		//清除物温标志
                if(eTestmode_num == Foreheadmode)
                {
                    lcd_forehead_en();
                }
                else
                {
                    lcd_obj_en();
                } 
            }

            eReadyTask_Sta = Ready_ReadyOk;		//当准备好，才可以跳到Ready_ReadyOk
            break;

        //已就绪状态
        case Ready_ReadyOk:
            F_ReadyOk = 1;									//置已准备好标志位
            F_Disp_Ready = 0;								//显示_ _._清0，以便发生错误重新等待5s
            Auto_TurnOff_Time_Sel();						//设置自动关机时间
            eReadyTask_Sta = Ready_NtcMeas;					//空闲的时候循环采集NTC
            break;

        case Ready_NearObject:								//等待靠近物体
            App_TestModeInit();
            High_Precision_Flag = 0;
            #if Distence_En==1								//带距离功能
                if(eTestmode_num == Foreheadmode)			//21/04/24 新增只有额温模式进行距离检测
                {
                    if(LTR553_Disval_back()>g_Distance)
                    {
                        Disp_Testing();
                        eMain_Task = Task_Testingmode;			//进入测量模式	
                        LCD_Location_Hints_Disshow();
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
                    Disp_Testing();
                    eMain_Task = Task_Testingmode;			//进入测量模式	
                    LCD_Location_Hints_Disshow();
                    Disp_Unit();
                    LTR553_DisInit();
                }
            #else				//不带距离功能
                Disp_Testing();
                eMain_Task = Task_Testingmode;			//进入测量模式
            #endif

            break;

        //核心采集子任务
        case Ready_Testing:
            eReadyTask_Sta = Ready_NtcMeas;
            break;

        default:
            break;
    }

    //已准备就绪开始判定
    if( F_ReadyOk )
    {
        //绑定检测模式、校准模式判断
        Cal_Inspect_Detect();
    }

    //记忆态（该模式和其他模式属于并行关系）
    if ( F_MemoryMode )
    {
        App_Memory();
    }
    else
    {
        //退出记忆模式，则还原变量
        F_Mem_FirstEnter = 0;		//首次进入记忆模式标志位
    }

}
