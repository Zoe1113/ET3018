#ifndef _Drv_LCD_ET19_H
#define _Drv_LCD_ET19_H

//底层驱动
sfr	lcd0 = 0xf00 ;
sfr	lcd1 = 0xf01 ;
sfr	lcd2 = 0xf02 ;
sfr	lcd3 = 0xf03 ;
sfr	lcd4 = 0xf04 ;
sfr	lcd5 = 0xf05 ;
sfr	lcd6 = 0xf06 ;
sfr	lcd7 = 0xf07 ;
sfr	lcd8 = 0xf08 ;
sfr	lcd9 = 0xf09 ;
sfr	lcd10 = 0xf0a ;
sfr	lcd11 = 0xf0b ;
sfr	lcd12 = 0xf0c ;
sfr	lcd13 = 0xf0d ;
sfr	lcd14 = 0xf0e ;
sfr	lcd15 = 0xf0f ;
sfr lcd16 = 0xf10 ;

//常用lcd符号宏定义
#define lcd_mem 0x02        //记忆符号
#define lcd_bat 0x04        //低电压标志
#define lcd_full_bat 0x08       //电池内部显示

#define lcd_ble 0x08        //蓝牙符号
#define lcd_ntc 0x01        //环温符号


#define lcd_dash 0x02       //- (数字8中间的一横)

#define lcd_point 0x08      //小数点的标志
#define lcd_forehead 0x08   //额温标志
#if Func_Ambient
#define lcd_obj 0x08        //物温标志
#else
#define lcd_obj 0x01        //物温标志
#endif
#define lcd_voice 0x04      //语音标志

#define lcd_c 0x02          //摄氏度标志
#define lcd_f 0x01          //华氏度标志

#define lcd_age0 0x04          //0-3月图标
#define lcd_age3 0x02          //3-36月图标
#define lcd_age36 0x01          //36+图标
#define lcd_age 0x08          //年龄分段外框


//显示指定lcd图标
#define lcd_mem_en()        { lcd0 |= lcd_mem; }	            //记忆符号点亮
#define lcd_bat_en()        { lcd1|= lcd_bat; }                 //低电压符号点亮
#define lcd_fullbat_en()    { lcd1|= lcd_full_bat; }                 //电池内部符号点亮

#define lcd_ble_en()        { lcd0 |= lcd_ble; }	            //蓝牙符号点亮
#define lcd_ntc_en()        { lcd0 |= lcd_ntc; }                 //环温符号点亮

#define lcd_point_en()      { lcd5 |= lcd_point; }              //点亮小数点
#define lcd_forehead_en()   { lcd2 |= lcd_forehead; }           //点亮额温标志
#define lcd_obj_en()        { lcd0|= lcd_obj; }                 //点亮物温标志
#define lcd_voice_en()      { lcd0|= lcd_voice; }               //语音标志显示     
//#define lcd_voiceban_en()   { lcd0|= lcd_voiceban; }            //点亮语音禁止符号  

#define lcd_unit_c_en()     { lcd1 |= lcd_c; }                  //显示摄氏度
#define lcd_unit_f_en()     { lcd1 |= lcd_f; }                  //显示华氏度

#define lcd_age0_en()       {lcd9 |= lcd_age0;}     //显示0-3月图标
#define lcd_age3_en()       {lcd9 |= lcd_age3;}     //显示3-6月图标
#define lcd_age36_en()       {lcd9 |= lcd_age36;}     //显示36+月图标
#define lcd_age_en()       {lcd9 |= lcd_age;}     //显示年龄外框图标

//清除指定lcd图标
#define lcd_mem_clr() 	    { lcd0 &= ~lcd_mem; }	            //记忆符号熄灭
#define lcd_bat_clr()       { lcd1 &= ~lcd_bat; }               //低电压符号关闭
#define lcd_fullbat_clr()   { lcd1 &= ~lcd_full_bat; }           //电池内部符号关闭

#define lcd_ble_clr() 	    { lcd0 &= ~lcd_ble; }	            //记忆符号熄灭
#define lcd_ntc_clr()            { lcd0 &= ~lcd_ntc; }                   //环温符号熄灭



#define lcd_point_clr()     { lcd5 &= ~lcd_point; }             //点亮小数点
#define lcd_forehead_clr()  { lcd2 &= ~lcd_forehead; }          //额温标志
#define lcd_obj_clr()       { lcd0 &= ~lcd_obj; }               //物温标志
#define lcd_voice_clr()     { lcd0 &= ~lcd_voice; }             //语音标志
//#define lcd_voiceban_clr()  { lcd0 &= ~lcd_voiceban; }          //熄灭语音关闭符号     

#define lcd_unit_c_clr()    { lcd1 &= ~lcd_c;}                  //清除摄氏度标志
#define lcd_unit_f_clr()    { lcd1 &= ~lcd_f; }                 //清除华氏度标志

#define lcd_age0_clr()       {lcd9 &= ~lcd_age0;}       //清除0-3月图标
#define lcd_age3_clr()       {lcd9 &= ~lcd_age3;}       //清除3-36月图标
#define lcd_age36_clr()       {lcd9 &= ~lcd_age36;}       //清除36+月图标
#define lcd_age_clr()       {lcd9 &= ~lcd_age;}       //清除年龄外框



//消隐指定lcd图标
// #define lcd_colon_xor()     { lcd11 ^= lcd_colon; }

#define lcd_ble_xor()        { lcd0 ^= lcd_ble; }

#define lcd_bat_xor()        { lcd1 ^= lcd_bat; } 

extern uint16 	DispTable[];
extern int16 High_Precision;
extern bit High_Precision_Flag,FrameFlag, High_Type;

void Lcd_Init(void);                                            //显示屏初始化
void Disp_Version(uint16 num);                                  //显示程序版本 例如 U1.0
void Disp_Code(uint16 num);                                     //显示程序编码 例如142
void Clr_Disp(void);                                            //全屏熄灭
void Clr_Disp888(void);                                         //清除显示温度的3个8
void Disp_All(void);                                            //开机全显界面，没有开启的功能，图标将不再点亮
void Disp_Unit(void);                                           //显示温度单位
//void Disp_LowBat(void);                                         //显示低电压符号
//void Disp_BadFace(void);                                        //显示哭脸
//void Disp_SmileFace(void);                                      //显示笑脸
void Disp_ModeSign(void);                                       //显示额温还是物温的标志
//void Clr_ModeSign(void);                                        //清除额温物温标志
void Disp_VoiceFlag(void);                                      //显示声音的标志
void Disp_OFF(void);                                            //显示关闭符号 OFF
void Disp_On(void);                                             //显示打开标志 On
void Disp_Lo(void);                                             //显示低温
void Disp_Hi(void);                                             //显示高温
void Disp_Ready(void);                                          //首次测温的准备 显示_ _ 、_
void Disp_Null(void);                                           //显示空 - - -，记忆模式使用
void Disp_ErN(uint8 num);                                       //显示ERx的错误
void Disp_ErrMsg(void);                                         //根据错误序号显示ER几或者lo或者hi
void Disp_CAL(void);                                            //显示黑体的CAL                                   
void Disp_Ab(void);                                             //显示Ab
void Disp_PAS(void);                                            //显示PAS
void Disp_Err(void);                                            //显示ERR
void Disp_Debug1(void);                                         //显示绑定测试画面1
void Disp_Debug2(void);                                         //显示绑定测试画面2
void Disp_DebugPASn(uint8 num);                                 //绑定模式显示PASx
void Disp_12H(void);                                            //显示12H
void Disp_24H(void);                                            //显示24H
void Disp_Ch(void);                                             //显示Ch，表示中文
void Disp_En(void);                                             //显示EN，表示英文
void Disp_Table1(void);                                         //显示Table1
void Disp_Table2(void);                                         //显示Table2
void Disp_Temp(bit Point, bit High, bit Unit, int16 Temp);      //显示温度
void Disp_Ntc(uint16 Temp);                                     //显示NTC温度
void Disp_Time(bit F_time, bit F_Format, uint8 left, uint8 right);//显示时间
void Disp_Year(uint16 L_buf);                                   //显示年份
void Clr_SetTime(uint8 L_Blink);                                //小的数字的半边消隐，设置用
void Disp_Testing(void);                                        //
void Disp_Dis_err(void);                                   //显示距离错误 0-5
void Disp_Text_num(uint16  num);                                 //显示一个测试数值
void Disp_JLI(void);
void LCD_Location_Hints_Show(void);
void LCD_Location_Hints_Disshow(void);
//void LCD_Location_Pause(void);
void Disp_High_Precision(bit Unit, int16 Temp);
void LVD_Display(void);
void Disp_Gge_Select(uint8 num , uint8 mode);
void Clr_Gge_Select(void);
#endif
/*************************************************************************/