/*
 * @Author: your name
 * @Date: 2020-12-16 09:36:22
 * @LastEditTime: 2020-12-16 11:42:59
 * @LastEditors: your name
 * @Description: In User Settings Edit
 * @FilePath: \ET3011-V1.63大货版本\Include\App_Setmode.h
 */
#ifndef _App_SetMode_H
#define _App_SetMode_H

#include "Variable.h"
//设置态任务
typedef enum
{
	Set_Unit=0 ,		//设置单位
#if Screen_Time
	Set_TimeFormate,	//设置时制
	Set_Hour ,			//设置小时
	Set_Minute ,		//设置分钟
	Set_Year ,			//设置年份
	Set_Month ,			//设置月份
	Set_Day ,			//设置天
#endif
	Set_VoiceLang ,		//设置语种
	//Set_VoiceOnOff ,	//设置语音开关
	//Set_Emission ,		//设置发射率
	Set_TableNum ,		//设置黑体表格
	Set_End 			//设置退出保存
}eSetModeTask;

extern eSetModeTask eSetTask;
extern bit F_FirstEnter_SetMode;

void App_SetMode(void);
void Time_Blink(void);
void Data_Handle(void);

#endif
