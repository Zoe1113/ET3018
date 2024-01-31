/**************************************************************************
文件名称：	App_DiscaliMode.c
说    明：	距离校准模式（应用层）
作    者:	Liaoy
版    本：	V1.0
芯	  片:	SN8P29XX
备    注:
修订记录：
**************************************************************************/
#include "Include.h"


enum eDiscaliTask
{
    Discail_Dis =0,
    Discali_Store ,
    Discali_Err ,
    Discali_End     
}eDiscaliTask;



//此流程属于顺序执行的死循环程序，所有主程序所有时间轮询函数失效，请留意！
#if Distence_En
void App_Discali(void)
{
    uint16 distance_get;

    switch( eDiscaliTask )
    {
        //5cm的距离矫正
        case Discail_Dis:
            LED_CloseAll();
            Disp_JLI();					//显示距离
            LTR553_Init();
            Delay10ms(100);
            Clr_Disp();
            do
            {
                distance_get = LTR553_Disval_back();
                Disp_Text_num(distance_get);
                Delay10ms(10);
            }while( Port_Test );
            g_Distance = LTR553_Disval_Cail();
            Clr_Disp();
            Disp_PAS();
            Disp_Text_num(g_Distance);	
            Tone_Init();
            LTR553_DisInit();
            Delay10ms(100);
            //有错直接跳到错误处理状态
            if(( g_Distance<50 ) || ( g_Distance>1800 ) )
            {
                Clr_Disp();
                Disp_ErN(9);
                eDiscaliTask = Discali_Err;	
            }	
            else
            {
                eDiscaliTask = Discali_Store;
            }
                
            break;

        //存储校准值和校验和
        case Discali_Store:
            Param_Calistore();
            eDiscaliTask = Discali_End;	//默认正常退出
            //判定校验和是否错误，错误则显示Er5
            if( uErrFlag.bits.Er5 )
            {
                Disp_ErN(1);
                I2C_masterInit();			
                I2C_Byte_W(I2C_Add_IdentifyCode, 0xFF);		//识别码清除保证可以复位擦除
                Delay1ms(5);
                I2C_Disable();
                eDiscaliTask = Discali_Err;
            }
            break;

        //校准出错等待关机
        case Discali_Err:
            Delay10ms(100);
            while( Port_Test )
            {
                //喂狗
		        WDTR = 0x5A;
            }
            eDiscaliTask = Discail_Dis;			//恢复当前任务以便下回从第一个任务开始
            eMain_Task = Task_Sleepmode;        //ER9 报错按键关机
            break;

        //还原当前模式任务状态及各变量，并回到生产模式
        case Discali_End:
            eDiscaliTask = Discail_Dis;			//恢复当前任务以便下回从第一个任务开始
            eMain_Task = Task_Sleepmode;        //校准完成后关机
            break;

        default:
            break;
    }
}
#endif