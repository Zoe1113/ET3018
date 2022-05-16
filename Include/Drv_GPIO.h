/*
 * @Author: your name
 * @Date: 2020-12-25 12:22:02
 * @LastEditTime: 2020-12-28 09:42:47
 * @LastEditors: your name
 * @Description: In User Settings Edit
 * @FilePath: \ET3011-V1.64大货版本，新屏幕\Include\Drv_GPIO.h
 */
#ifndef _Drv_GPIO_H
#define _Drv_GPIO_H

#define Port_Test       FP00    //开机键
#define Port_Set        FP01    //声音键
#define Port_Mode       FP04    //模式键
//#define Port_Touch      FP16    //触摸
#define Port_Change_CF 	FP51	//高电平：可切换，低电平：不可切换
//#define Port_CF 	    FP52	//高电平：C，低电平：F
#define Port_Cal 	    FP53	//校准模式检测入口
#define Port_Debug 	    FP54	//绑定检测模式入口
#define Port_BZ         FP11    //蜂鸣口
#define Port_I2C_Power  FP15    //I2C供电口
#define Port_Motor      FP22    //震动电机

extern int8 g_MotorSystick;		//振动马达的剩余时间

void Cal_Inspect_Detect(void);
void CF_Check(void);
void Voice_Check(void);
void GPIO_Init(void);
void GPIO_PowerDown( void );
void Motor_Run(void);

#endif
