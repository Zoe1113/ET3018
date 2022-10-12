/**************************************************************************
文件名称：	App_TestMode.c
说    明：	测量模式（应用层）
作    者:	Liaoy
版    本：	V1.0
芯	  片:	SN8P29XX
备    注:
修订记录：
**************************************************************************/
#include "Include.h"

#define Measure_Method 1	//0：3s测量，1：1s长按保持

//测量模式状态
enum eTestmode_Status
{
    Test_Init = 0,
    Test_Get_Tp ,
    Test_Get_Ntc ,
    Test_Calculate ,
    Test_Disp ,
    Test_End
}eTestTask_Sta;

eTestmode eTestmode_num;

bit F_Disp_Dash;	//滚屏标志位
static uint8 g_measure_time;	//测量时间计数器
static int16 g_TpStep_max;	//最大值暂存区
static int16 g_TpStep_Disp;  //目标温度0.1分辨率

/*****************本程序部分介绍*******************
1、必须非常熟悉耳温、额温、物温、黑体、检验5大模式的区别才可以修改程序；
2、修改本程序必须递交科长审核，并提供测试样品和报告；
3、本程序大致流程为：ntc计算→不同模式tp采集→ntc采集→不同模式选择参数→计算→出结果
4、还要注意后面的采集平台架构，最好翻看下  貌似是ntc  tp  ntc tp？？
5、滤波算法要特别留意（filter和probe move）
probe move额温可能会有一定投诉，因为最大值已经出来了，Er3会导致清屏，耳温不会出现大幅移动概率极低；
可以考虑：
①、耳温有probe move，额温没有；---已实施；
②、Er3报错可以考虑使用POS替代，降低用户担心；
③、额温可以增加filter判断组数很低有Er3报错（接触扫描的过程中会有0.4度的变化吗）；
*************************************************/
void App_TestModeInit(void)
{
    eTestTask_Sta = Test_Init;
}

void App_TestingMode(void)
{
    switch(eTestTask_Sta)
    {
        //按下测量键立即初始化任务
        case Test_Init:

            g_measure_time = 2;
            //关背光
            LED_CloseAll();
            #if Focus_Distance
            if( Blackbodymode != eTestmode_num && Insptectmode != eTestmode_num)
                LED_Orange_En();
            #endif

            #if Have_Voice_Func
                PlayStatueParam(2 , 0 , 0);
                PlayStatueParam(1 , Play_Stop,0);
                /*eAMK_PlayStatus = Play_Stop;
                App_PlayVoice3();*/
            #endif

            //退出记忆模式，则还原变量
            if( F_MemoryMode )
            {
                F_MemoryMode = 0;
                F_Mem_FirstEnter = 0;	//清首次进入记忆模式标志位
                lcd_mem_clr();	//消隐记忆符号
            }

            //保存按下时ntc数据
            Ntc_Caculate();
            NtcTable_Check();
            if( uErrFlag.bits.Er2)
            {
                Clr_Disp888();
                Disp_ErN(2);
                eTestTask_Sta = Test_Disp;
            }
            else
            {
                //备份相关参数
//				Backup_Testing_Param();
                //除耳温外，均需切换到tp
                g_TpStep_max = 0x8000;		//负值最小值
                Drv_PGA_Init(Adc_PGA_Gain);
                Drv_Adc_Channel_Set(AI3_AI4);	//切换到Tp采集
                F_First_Enter_ForeheadTp = 0;
//				F_First_Enter_EarTp = 0;

                eTestTask_Sta = Test_Get_Tp;
            }

        #if Func_debug
            Uart_Transmit(0x90, g_NtcCount);
        #endif

            break;

        //采集thermopile电压
        case Test_Get_Tp:
            if( Get_Adc_SingleRead() )
            {
                g_AdcCount ++;
                Get_Forehead_Tp( g_AdcData );
                if( g_AdcCount == Forehead_Num )
                {
                    g_AdcCount = Adc_Filter(Forehead_array, Forehead_Num);
                    if( g_AdcCount <= 8 )
                    {
                        g_AdcCount =0;
                        // lcd16 ^= lcd_bat;
                        // uErrFlag.g_ErrFlag = 0;		//清除其他错误
                        // uErrFlag.bits.Er3 = 1;
                        eTestTask_Sta = Test_Get_Tp;	//额温出错继续采集
                    }
                    else
                    {
                        // uErrFlag.bits.Er3 = 0;
                        g_TpCount = Get_Forehead_Tp_Max_Avg(g_AdcCount);	//计算最大值平均值
                        g_AdcCount = 0;		//清0保证下次可以继续循环
                        eTestTask_Sta = Test_Calculate;		//额温不采集测量后ntc
                    }
                }
            }
            break;


        //最终计算部分
        case Test_Calculate:

            NtcTable_Find();
            Tp_Caculate();
            TpTable_Find();
            BlackBodyOffset();

            eTestTask_Sta = Test_Disp;	//默认测量结束
            switch( eTestmode_num )
            {
                case Foreheadmode:
                    Forehead_Compensate();
                    Temp_Relate();
                    #if !nation
					LowTemp_Compensate();
				    #endif

                    //选择额温测量方法
                    #if Measure_Method
                    /*******额温长按保持释放结束写法********/
                    #if Focus_Distance
                    Body_MeasureRange_Check();
                    if( uKeyPress.bits.TKeyPress && !uErrFlag.bits.Hi )
                    {
                        Body_MeasureRange_Check();
                        if( uErrFlag.bits.Lo )
                        {
                            Disp_Lo();
                        }
                        else
                        {
                            g_TpStep_Disp = CToF(g_TpStep);
                            g_TpStep_Disp = Temp_Resolution_Adjust(g_TpStep_Disp);
                            Disp_Temp(1,0,uSetFlag.bits.Unit,g_TpStep_Disp);	//显示温度
                        }
                        eTestTask_Sta = Test_Get_Tp;
                    }
                    else
                    {
                        F_First_Enter_ForeheadTp = 0;	//清0保证下次可以采集
                        Body_MeasureRange_Check();
                        g_TpStep_Disp = CToF(g_TpStep);
                        g_TpStep_Disp = Temp_Resolution_Adjust(g_TpStep_Disp);
                        Fever_alarm(g_TpStep_Disp);
                        LED_Orange_Dis();
                        eTestTask_Sta = Test_Disp;
                    }
                    #else
                    if( g_TpStep > g_TpStep_max )
                    {
                        g_TpStep_max = g_TpStep;
                    }
                    Body_MeasureRange_Check();
                    {
                        F_First_Enter_ForeheadTp = 0;	//清0保证下次可以采集
                        g_TpStep = g_TpStep_max;
                        Body_MeasureRange_Check();
                        g_TpStep_Disp = CToF(g_TpStep);
                        g_TpStep_Disp = Temp_Resolution_Adjust(g_TpStep_Disp);
                        Fever_alarm(g_TpStep_Disp);
                        eTestTask_Sta = Test_Disp;
                    }
                    #endif
                    /************************************/

                    #else

                    /********** 额温固定N秒写法 **********/
                    if( g_TpStep > g_TpStep_max )
                    {
                        g_TpStep_max = g_TpStep;
                    }
                    g_measure_time --;
                    if( g_measure_time )
                    {

        #if Func_debug
            Uart_Transmit(0x99, g_TpStep_max);
        #endif
                        eTestTask_Sta = Test_Get_Tp;
                    }
                    else
                    {
                        F_Disp_Dash = Disable;	//停止刷屏
                        F_First_Enter_ForeheadTp = 0;	//清0保证下次可以采集
                        g_TpStep = g_TpStep_max;
                        Body_MeasureRange_Check();
                        g_TpStep_Disp = CToF(g_TpStep);
                        g_TpStep_Disp = Temp_Resolution_Adjust(g_TpStep_Disp);
                        Fever_alarm(g_TpStep_Disp);
                        eTestTask_Sta = Test_Disp;
                    }
                    /***********************************/
                    #endif

                    break;
                case Objectmode:
                    Temp_Relate();			
                    

        #if Func_debug
            Uart_Transmit(0x98, g_TpStep);
        #endif

                    //选择额温测量方法
                    #if Measure_Method

                    /*******额温长按保持释放结束写法********/
                    #if Focus_Distance
                    Obj_MeasureRange_Check();
                    if( uKeyPress.bits.TKeyPress && !uErrFlag.bits.Hi )
                    {
                        Obj_MeasureRange_Check();
                        if( uErrFlag.bits.Lo )
                        {
                            Disp_Lo();
                        }
                        else
                        {
                            g_TpStep_Disp = CToF(g_TpStep);
                            g_TpStep_Disp = Temp_Resolution_Adjust(g_TpStep_Disp);
                            Disp_Temp(1,0,uSetFlag.bits.Unit,g_TpStep_Disp);	//显示温度
                        }
                        eTestTask_Sta = Test_Get_Tp;
                    }
                    else
                    {
                        F_First_Enter_ForeheadTp = 0;	//清0保证下次可以采集
                        Obj_MeasureRange_Check();
                        g_TpStep_Disp = CToF(g_TpStep);
                        g_TpStep_Disp = Temp_Resolution_Adjust(g_TpStep_Disp);
                        LED_Orange_Dis();
                        //LED_White_Dis();
                        #if Func_LED_White
                            LED_White_En();
                        #elif Func_3color
                            LED_Green_En();
                        #else
                            LED_White_Dis();
                            LED_Green_Dis();
                        #endif
                        eTestTask_Sta = Test_Disp;
                    }
                    #else
                    if( g_TpStep > g_TpStep_max )
                    {
                        g_TpStep_max = g_TpStep;
                    }
                    Obj_MeasureRange_Check();
                    F_First_Enter_ForeheadTp = 0;	//清0保证下次可以采集
                    g_TpStep = g_TpStep_max;
                    Obj_MeasureRange_Check();
                    g_TpStep_Disp = CToF(g_TpStep);
                    g_TpStep_Disp = Temp_Resolution_Adjust(g_TpStep_Disp);
                    //LED_White_Dis();
                    #if Func_LED_White
                        LED_White_En();
                    #elif Func_3color
                        LED_Green_En();
                    #else
                        LED_White_Dis();
                        LED_Green_Dis();
                    #endif
                    eTestTask_Sta = Test_Disp;
                    #endif
                    /************************************/

                    #else

                    /********** 额温固定N秒写法 **********/
                    if( g_TpStep > g_TpStep_max )
                    {
                        g_TpStep_max = g_TpStep;
                    }
                    g_measure_time --;
                    if( g_measure_time )
                    {

        #if Func_debug
            Uart_Transmit(0x99, g_TpStep_max);
        #endif
                        eTestTask_Sta = Test_Get_Tp;
                    }
                    else
                    {
                        F_Disp_Dash = Disable;	//停止刷屏
                        F_First_Enter_ForeheadTp = 0;	//清0保证下次可以采集
                        g_TpStep = g_TpStep_max;
                        Obj_MeasureRange_Check();
                        g_TpStep_Disp = CToF(g_TpStep);
                        g_TpStep_Disp = Temp_Resolution_Adjust(g_TpStep_Disp);
                        //LED_White_Dis();
                        #if Func_LED_White
                            LED_White_En();
                        #elif Func_3color
                            LED_Green_En();
                        #else
                            LED_White_Dis();
                            LED_Green_Dis();
                        #endif
                        eTestTask_Sta = Test_Disp;
                    }
                    /***********************************/
                    #endif

                    break;
                case Blackbodymode:
                    Temp_Relate();
                    Body_MeasureRange_Check();
                    g_TpStep_Disp = CToF(g_TpStep);
                    g_TpStep_Disp = Temp_Resolution_Adjust(g_TpStep_Disp);
                    LED_CloseAll();
                    #if Func_LED_White
                        LED_White_En();
                    #elif Func_3color
                        LED_Green_En();
                    #else
                        LED_White_Dis();
                        LED_Green_Dis();
                    #endif
                    break;
                case Insptectmode:
                    Obj_MeasureRange_Check();
                    g_TpStep_Disp = g_TpStep;
                    break;
                default:
                    break;
            }
            break;

        //显示处理
        case Test_Disp:
            Clr_Disp888();
            //不可以优化本程序，因为错误存在优先级（Er2>Lo/Hi>Er3/Er4）
            if( uErrFlag.g_ErrFlag )
            {
                Disp_ErrMsg();
            }
            else
            {
                #if Vibration
                    if(uSetFlag.bits.Voiceflag == 0)                    
			            g_MotorSystick = Vibration_time;                    
                    else
                        g_MotorSystick =0;
                #endif

                #if Screen_Time
                    if( eTestmode_num == Insptectmode )                   
                        Disp_Temp(1,1,uSetFlag.bits.Unit,g_TpStep_Disp);	//显示温度                       
                    else
                        Disp_Temp(1,0,uSetFlag.bits.Unit,g_TpStep_Disp);	//显示温度
                #else
                    if( eTestmode_num == Insptectmode )
                    {                    
					    if(High_Type)
					    {
					    	High_Precision = g_TpStep_Disp;
					    	FrameFlag = 1;
					    	High_Precision_Flag =1;
					    }
					    else
                        {
                            High_Type = 0;
                            High_Precision_Flag =0;
                            Disp_High_Precision(uSetFlag.bits.Unit,g_TpStep_Disp);	//显示温度
                        }					    	
                    }	
                    else
                        Disp_Temp(1,0,uSetFlag.bits.Unit,g_TpStep_Disp);	//显示温度                   
                #endif

                Mem_Store(g_TpStep);	//存放的是0.01精度的

                //只有有测量结果时才会上传记忆
                #if Func_Ble
                    eBle_Sta = Ble_UploadData;
                #endif
            }
            if( uSetFlag.bits.Voiceflag==1)
            {
                #if Have_Voice_Func
                    if( uErrFlag.bits.Hi || uErrFlag.bits.Lo )
                    {
                        PlayStatueParam(2 , 0 , 0);
                        PlayStatueParam(1 , Play_Di,0);
                        //eAMK_PlayStatus = Play_Di;
                    }
                    else if( uErrFlag.g_ErrFlag )
                    {
                        PlayStatueParam(2 , 0 , 0);
                        g_DiDo = (uint16)uErrFlag.g_ErrFlag;
                        PlayStatueParam(1 , Play_Errmsg,0);
                       //eAMK_PlayStatus = Play_Errmsg;
                    }
                    else
                    {
                        PlayStatueParam(2 , 0 , 0);
                        g_DiDo = g_TpStep_Disp;
                        PlayStatueParam(1 , Play_Temp,0);
                        //eAMK_PlayStatus = Play_Temp;
                    }
                #else
                    if( uErrFlag.bits.Hi || uStaFlag.bits.Fever)
                    {
                        BZ_Beep400();
                        BZ_Beep125();
                        BZ_Beep125();
                        BZ_Beep125();	
                    }
                    else if( uErrFlag.g_ErrFlag )
                    {
                        BZ_Beep125();
                        BZ_Beep125();
                        BZ_Beep125();
                        BZ_Beep125();
                    }
                    else
                    {
                        BZ_Beep125();
                    }
                #endif
            }
            
            eTestTask_Sta = Test_End;
            break;

        //测量结束回到Task_Ready准备就绪模式
        case Test_End:
            if(Port_Test==1)
            {
                eTestTask_Sta = Test_Init;		//当前任务状态初始化
                eMain_Task = Task_ReadyMode;	//切换到下个任务
                // eReadyTask_Sta = Ready_NtcMeas;	//下个任务状态初始化
                F_Enter_Get_Ntc = 0;			//切换到ntc通道
                // g_5s_Count = CountDown_3s;	//开启5s等待
                g_3s_Count = CountDown_3s;		//开启背光3s倒计时
                F_ReadyOk = 0;		//清准备好标志位
                // F_ReadyWait = 0;	//清进入准备好状态标志位
                // HalKey_KeyClr();	//清除所有按键信息
                uKeyRelease.bits.TKeyRelease = 1;	//必须抬起按下才可以触发第二次切换

                //更改为无测量间隔
                eReadyTask_Sta = Ready_ErrMsg;	//下个任务状态初始化
                F_ReadyWait = 1;	//清进入准备好状态标志位				
            }

            break;

        default:
            break;
    }

}