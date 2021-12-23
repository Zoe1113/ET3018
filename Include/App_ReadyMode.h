#ifndef _App_ReadyMode_H
#define _App_ReadyMode_H


//测量前等待就绪模式任务
typedef enum
{
	Ready_Init = 0,
	Ready_NtcMeas ,		//ntc采集子任务
	Ready_ErrMsg ,		//错误处理子任务
	Ready_Timeout ,		//5s超时判断
	Ready_WaitReady ,	//等待就绪处理子任务
	Ready_ReadyOk ,		//就绪处理子任务
	Ready_Testing, 		//等待测量子任务
	Ready_NearObject
}eReadyModeTask;

extern eReadyModeTask eReadyTask_Sta;

extern bit F_Er2_First;		//第一次进Er2检测
extern bit F_FirstBroadcast;

void App_ReadyMode(void);

#endif
