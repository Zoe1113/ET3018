/**************************************************************************
文件名称:	Drv_LCD_ET05.c
说    明:	液晶显示函数集合（驱动层）
作    者:	Liaoy
版    本:	V1.0
芯	  片:	SN8P29XX
修订记录:
**************************************************************************/
#include "Include.h"

uint8 L_Mode=0; 			//额温动画的计数变量
int16 High_Precision;
bit High_Precision_Flag = 0;	//高精度显示标志状态
bit High_Type = 0;				//高精度显示方式 1：切屏 0：低位显示
bit FrameFlag = 1;				//切屏标记 1：整数 0：小数

//只在本文件内使用的宏定义
#define	SA	1			//00000000 00000001 B
#define	SB	2			//00000000 00000010 B
#define	SC	4			//00000000 00000100 B
#define	SD	8			//00000000 00001000 B
#define	SE	1024		//00000100 00000000 B
#define	SF	256			//00000001 00000000 B
#define	SG	512			//00000010 00000000 B
#define	P	2048		//00001000 00000000 B

//常量定义
//后面应该用AbCdEF取代
uint16 	DispTable[10] =	 {	SA+SB+SC+SD+SE+SF,			//0		0
                                    SB+SC,						//1		1
                                    SA+SB+SD+SE+SG,				//2		2
                                    SA+SB+SC+SD+SG,				//3		3
                                    SB+SC+SF+SG,				//4		4
                                    SA+SC+SD+SF+SG,				//5		5
                                    SA+SC+SD+SE+SF+SG,			//6		6
                                    SA+SB+SC,					//7		7
                                    SA+SB+SC+SD+SE+SF+SG,		//8		8
                                    SA+SB+SC+SD+SF+SG,			//9		9
                                } ;

/**************************************************************************
函数名称:	Lcd_Init()
函数功能:	Lcd初始化
输入参数:	无
输出参数:	无
返回值  :	无
占用空间:	TBD
备    注:	无
**************************************************************************/
void Lcd_Init( void )
{
    P4SEG = 0x00 ;
    P3SEG = 0X00 ;
    P2SEG = 0x07 ;			//设置LCD显示IO

    LCDM1 = 0x03 ;			//1/3Bias,C-Type LCD Mode.
    LCDM2 = 0x04 ;			//VLCD = 3.0V,
    LCDM3 = 0X02 ;			//Disable LCD low power mode./0 = 4-COM
    Delay1ms(5) ;
    FLCDEN = 1 ;			//使能LCD
}

/**************************************************************************
函数名称:	Disp_Time()
函数功能:	显示时间子程序
输入参数:	日期时间标志（0为月日，1为时分）、时间制式（0位为24H，1为12H）、月-日、时:分
输出参数:	无
返回值  :	无
占用空间:	TBD
备    注:	其中月1-12，日1-31，时最大0-23，分0-59
特规品:	一般就是月日调换，形参传递互换left和right即可
**************************************************************************/
// void Disp_Time( bit F_time, bit F_Format, uint8 left, uint8 right)
// {
//     uint8 R_LCD1,R_LCD2,R_LCD3,R_LCD4;

//     //如果是时间且12小时制则进行转换
//     if( F_Format )
//     {
//         if ( left > 12 )
//         {
//             left = left - 12;
//             lcd_pm_en();		//点亮PM
//             lcd_am_clr();
//         }
//         else if ( left == 12 )
//         {
//             lcd_pm_en();		//点亮PM
//             lcd_am_clr();
//         }
//         else if ( left == 0 )
//         {
//             left = 12;
//             lcd_am_en();		//点亮AM
//             lcd_pm_clr();
//         }
//         else
//         {
//             lcd_am_en();		//点亮AM
//             lcd_pm_clr();
//         }
//     }

//     //取十位
//     R_LCD1 = left / 10;
//     //取个位
//     R_LCD2 = left % 10;
//     //取十位
//     R_LCD3 = right / 10;
//     //取个位
//     R_LCD4 = right % 10;

//     lcd9 &= 0X08;
//     lcd9 |= DispTable[ R_LCD1 ] >> 8;
//     lcd10 = DispTable[ R_LCD1 ];
//     lcd11 = DispTable[ R_LCD2 ] >> 8;
//     lcd12 = DispTable[ R_LCD2 ];
//     lcd13 = DispTable[ R_LCD3 ] >> 8;
//     lcd14 = DispTable[ R_LCD3 ];
//     lcd15 &= 0X08;
//     lcd15 |= DispTable[ R_LCD4 ] >> 8;
//     lcd16 = DispTable[ R_LCD4 ];

//     if(F_time)
//     {
//         lcd_colon_en();	//点亮:
//     }
//     else
//     {
//         lcd_pm_clr();
//         lcd_am_clr();	//清除AM PM
//         lcd_timedash_en();	//点亮-
//     }
// }

/**************************************************************************
函数名称:	Disp_Year()
函数功能:	显示时间子程序
输入参数:	g_Year
输出参数:	LCD
返回值  :	无
占用空间:	TBD
备    注:	无
**************************************************************************/
// void Disp_Year(uint16 L_buf)
// {
//     uint8 R_LCD1,R_LCD2;

//     L_buf -= 2000;

//     //取十位
//     R_LCD1 = L_buf /10;
//     //取个位
//     R_LCD2 = L_buf % 10;

//     lcd_pm_clr();
//     lcd_am_clr();	//清除AM PM

//     lcd9 = DispTable[ 2 ] >> 8;
//     lcd10 = DispTable[ 2 ];
//     lcd11 = DispTable[ 0 ] >> 8;
//     lcd12 = DispTable[ 0 ];
//     lcd13 = DispTable[ R_LCD1 ] >> 8;
//     lcd14 = DispTable[ R_LCD1 ];
//     lcd15 &= 0X08;
//     lcd15 |= DispTable[ R_LCD2 ] >> 8;
//     lcd16 = DispTable[ R_LCD2 ];
// }

/**************************************************************************
函数名称:	void Clr_SetTime( uint8 L_Blink )
函数功能:	设置模式当前设置项0.5s消隐
输入参数:	L_Blink（0为左边消隐，1为右边消隐）
输出参数:	无
返回值  :	无
占用空间:	TBD
备    注:	无
特规品:	修改左右消隐即可
**************************************************************************/
void Clr_SetTime( uint8 L_Blink )
{
    if( L_Blink )
    {
        lcd13 &= 0x08;
        lcd14 = 0x00;
        lcd15 &= 0x08;
        lcd16 = 0x00;
    }
    else
    {
        lcd9 &= 0x08;
        lcd10 = 0x00;
        lcd11 &= 0x08;
        lcd12 = 0x00;
    }
}
/**************************************************************************
函数名称:	Disp_JLI()
函数功能:	调试模式显示JLI
输入参数:	无
输出参数:	LCD
返回值  :	无
占用空间:	TBD
备    注:	无
**************************************************************************/
void Disp_JLI(void)
{
    Clr_Disp();
    lcd3 = 0x00;
    lcd4 = 0x0e;
    lcd5 = 0x05;
    lcd6 = 0x08;
    lcd7 = 0x00;
    lcd8 = 0x06;
}
/**************************************************************************
函数名称:	Disp_Temp()
函数功能:	显示测量值
输入参数:	point:0表示不显示小数点、1表示显示小数点
            High:0表示0.1显示模式，1表示0.01高精度模式
            Unit: 华氏＞=200判断标志位，此时High需置0
            temp:温度值（16进制）
输出参数:	LCD中188.88
返回值  :	无
占用空间:	411words
备    注:	0.01精度可能需要在其他地方显示，视不同机型决定
            F华氏单位当>=200时需移位处理
            适合低精度显示、高精度显示、无小数点显示
**************************************************************************/
void Disp_Temp(bit Point, bit High, bit Unit, int16 Temp)
{
    uint8 R_LCD1,R_LCD2,R_LCD3,R_LCD4,R_LCD5;
    bit F_NegFlag = 0;

    //如果为负数转出正数，同时-20.00禁止显示高精度
    if ( Temp < 0 )
    {
        F_NegFlag = 1;
        Temp = ~Temp + 1;
        if (Temp == 2000)
        {
            Temp = Temp / 10;
            Point = 0;		//强行置零以防用户误输入
        }
    }

    //如果是华氏且大于199.99则禁止高精度显示
    if( Unit && (Temp > 0x4E1F) )
    {
        Temp = Temp / 10;
        Point = 0;		//强行置零以防用户误输入
    }

    //强制转换成无符号数
    Temp = (uint16)Temp;

    HexToBcd(Temp);

    //取百位
    R_LCD1 = Hex2Bcd[2] & 0x0F;
    //取十位
    R_LCD2 = Hex2Bcd[1] >> 4;
    //取个位
    R_LCD3 = Hex2Bcd[1] & 0x0F;
    //取0.1位
    R_LCD4 = Hex2Bcd[0] >> 4;
    //取0.01位
    R_LCD5 = Hex2Bcd[0] & 0x0F;

    //R_LCD1如果非0，不管R_LCD2是否为0都要显示，如果R_LCD1为0，那么R_LCD2非0才会显示
    if( R_LCD2 !=0 || R_LCD1!=0)
    {
        lcd3 = DispTable[ R_LCD2 ] >> 8;
        lcd4 = DispTable[ R_LCD2 ];
    }
    else
    {
        lcd3 = 0x00;
        lcd4 = 0x00;
    }

    //对于温度来说8.8一定会显示的（当然要考虑校准态AD显示另算）
    lcd5 = DispTable[ R_LCD3 ] >> 8;
    lcd6 = DispTable[ R_LCD3 ];
    lcd7 = DispTable[ R_LCD4 ] >> 8;
    lcd8 = DispTable[ R_LCD4 ];



    //最高位置1
    if( R_LCD1 )
    {
        lcd3 |= 0x08;
    }

    //小数点点亮
    if( Point )
    {
        lcd_point_en();
    }

    //高精度点亮小8
    if( High )
    {
        lcd15 &= 0X08;
        lcd15 |= DispTable[ R_LCD5 ] >> 8;
        lcd16 = DispTable[ R_LCD5 ];
    }

    //负数显示﹣
    if( F_NegFlag )
    {
        lcd9 |= lcd_dash;
    }
}


/**************************************************************************
函数名称:	Disp_High_Precision()
函数功能:	显示高精度数值
输入参数:	AdValue:AD值
输出参数:	LCD中188.88
返回值  :	无
占用空间:	411words
备    注:	LCD屏幕限制最大只能显示199.9，使用双帧切换进行高精度显示 ----王壮21/8/16
**************************************************************************/
void Disp_High_Precision(bit Unit, int16 Temp)
{   
    uint8 R_LCD1,R_LCD2,R_LCD3,R_LCD4,R_LCD5;
    static bit FrameFlag = 0;
    //如果是华氏且大于199.99则禁止高精度显示

    if( Unit && (Temp > 0x4E1F) )
    {
        Temp = Temp / 10;
    }
    //强制转换成无符号数
    Temp = (uint16)Temp;
    HexToBcd(Temp);
    //取百位
    R_LCD1 = Hex2Bcd[2] & 0x0F;
    //取十位
    R_LCD2 = Hex2Bcd[1] >> 4;
    //取个位
    R_LCD3 = Hex2Bcd[1] & 0x0F;
    //取0.1位
    R_LCD4 = Hex2Bcd[0] >> 4;
    //取0.01位
    R_LCD5 = Hex2Bcd[0] & 0x0F;

    if(High_Precision_Flag)
    {
        if(High_Type)//切屏显示
        {
            FrameFlag = ~FrameFlag;
            if(FrameFlag)
            {
                //最高位置1
                if( R_LCD1 )
                {
                    lcd3 |= 0x08;
                }
                //R_LCD1如果非0，不管R_LCD2是否为0都要显示，如果R_LCD1为0，那么R_LCD2非0才会显示
                if( R_LCD2 !=0 || R_LCD1!=0)
                {
                    lcd3 = DispTable[ R_LCD2 ] >> 8;
                    lcd4 = DispTable[ R_LCD2 ];
                }
                else
                {
                    lcd3 = 0x00;
                    lcd4 = 0x00;	//不显示
                }
                //对于温度来说8.8一定会显示的（当然要考虑校准态AD显示另算）
                lcd5 = DispTable[ R_LCD3 ] >> 8;
                lcd6 = DispTable[ R_LCD3 ];
                lcd7 = DispTable[ R_LCD4 ] >> 8;
                lcd8 = DispTable[ R_LCD4 ];
                lcd_point_en();
            }
            else
            {
                lcd3 = 0x00;
                lcd4 = 0x00;
                lcd5 = 0x00;
                lcd6 = 0x00;
                lcd7 &= 0X08;
                lcd7 |= DispTable[ R_LCD5 ] >> 8;
                lcd8 = DispTable[ R_LCD5 ];
            }
            //小数点点亮
            //lcd_point_en();
        }
    }
    else    //只显示低位
    {
        if(High_Type == 0)
        {
            lcd3 = DispTable[ R_LCD3 ] >> 8;
	        lcd4 = DispTable[ R_LCD3 ];
	        lcd5 = DispTable[ R_LCD4 ] >> 8;
	        lcd6 = DispTable[ R_LCD4 ];
	        lcd7 = DispTable[ R_LCD5 ] >> 8;
	        lcd8 = DispTable[ R_LCD5 ];
	        if(R_LCD2>3)
	        {
	        	lcd3 |= 0x08;
	        }
	        else
	        {
	        	lcd3 &= 0x07;
	        }
	        lcd_point_clr();
        }
    }
}



/**************************************************************************
函数名称:	Disp_Code()
函数功能:	显示程序编码
输入参数:	程序编码（如142，则输入142）
输出参数:	LCD
返回值  :	无
占用空间:	TBD
备    注:	无
**************************************************************************/
void Disp_Code(uint16 num)
{
    uint8 R_LCD1,R_LCD2,R_LCD3;

    //取百位
    R_LCD1 = num / 100;
    //取十位
    num = num % 100;
    R_LCD2 = num / 10;
    //取个位
    R_LCD3 = num % 10;

    //对于程序编码888一定会显示的
    lcd3 = DispTable[ R_LCD1 ] >> 8;
    lcd4 = DispTable[ R_LCD1 ];
    lcd5 = DispTable[ R_LCD2 ] >> 8;
    lcd6 = DispTable[ R_LCD2 ];
    lcd7 = DispTable[ R_LCD3 ] >> 8;
    lcd8 = DispTable[ R_LCD3 ];
}

/**************************************************************************
函数名称:	Disp_Version()
函数功能:	显示程序版本
输入参数:	格式为U1.0，U和.为固定显示，10为输入的2位数字
输出参数:	LCD
返回值  :	无
占用空间:	TBD
备    注:	
            显示屏没有小数点 ，故不可展示
**************************************************************************/
void Disp_Version(uint16 num)
{
    uint8 R_LCD1,R_LCD2;

    //取十位
    R_LCD1 = num / 10;
    //取个位
    R_LCD2 = num % 10;


    lcd3 = 0x05;
    lcd4 = 0x0E;
    lcd5 = DispTable[ R_LCD1 ] >> 8;
    lcd6 = DispTable[ R_LCD1 ];
    lcd7 = DispTable[ R_LCD2 ] >> 8;
    lcd8 = DispTable[ R_LCD2 ];
    lcd5 |= 0x08;
}


/**************************************************************************
函数名称:	Clr_Disp()
函数功能:	完全清屏
输入参数:	无
输出参数:	LCD
返回值  :	无
占用空间:	TBD
备    注:	无
**************************************************************************/
void Clr_Disp(void)
{
    lcd0 = 0x00;
    lcd1 = 0x00;
    lcd2 = 0x00;
    lcd3 = 0x00;
    lcd4 = 0x00;
    lcd5 = 0x00;
    lcd6 = 0x00;
    lcd7 = 0x00;
    lcd8 = 0x00;
    lcd9 = 0x00;
}

/**************************************************************************
函数名称:	Clr_Disp888()
函数功能:	清除温度的3个888
输入参数:	无
输出参数:	LCD
返回值  :	无
占用空间:	TBD
备    注:	无
**************************************************************************/
void Clr_Disp888(void)
{
    lcd3 = 0x00;
    lcd4 = 0x00;
    lcd5 = 0x00;
    lcd6 = 0x00;
    lcd7 = 0x00;
    lcd8 = 0x00;
}

/**************************************************************************
函数名称:	Disp_All()
函数功能:	全显
输入参数:	无
输出参数:	LCD
返回值  :	无
占用空间:	TBD
备    注:	无
**************************************************************************/
void Disp_All(void)
{
    lcd0 = 0xff;
    lcd1 = 0xff;
    lcd2 = 0xff;
    lcd3 = 0xff;
    lcd4 = 0xff;
    lcd5 = 0xff;
    lcd6 = 0xff;
    lcd7 = 0xff;
    lcd8 = 0xff;
    lcd9 = 0xff;
    if(eMain_Task != Task_BondTestmode) //绑定全显显示所有字段
    {
        #if AgeSelectFlag
            lcd9 = 0xff;
        #else
            lcd9 = 0x00;
        #endif

        #if Distence_En==0		 //无汇聚灯无测距则屏蔽斜杠那一条
            lcd2  = 0xf8;
            lcd7 &=0x07;
        #endif

        #if Func_Ambient
            lcd_ntc_en();
        #elif !Func_Ble
            lcd_ble_clr();
        #endif
    }
}

/**************************************************************************
函数名称:	Disp_Gge_Select()
函数功能:	选择不同的年龄段
输入参数:	num年龄选择,mode是模式
输出参数:	LCD
返回值  :	无
占用空间:	TBD
备    注:	无
**************************************************************************/
void Disp_Gge_Select(uint8 num , uint8 mode)
{
    if(mode == Foreheadmode || mode == Blackbodymode)
    {
        lcd_age_en(); //年龄分段外框
        if(num == 1)    //显示0-3月的图标
        {
            lcd_age0_en();
            lcd_age3_clr();
            lcd_age36_clr();
        }
        else if(num == 2)   //显示3-36月的图标
        {
            lcd_age3_en();
            lcd_age0_clr();
            lcd_age36_clr();
            
        }else if(num == 3)  //显示36+月的图标
        {
            lcd_age36_en();
            lcd_age0_clr();
            lcd_age3_clr();
        }
    }
    else
    {
        Clr_Gge_Select();
    }

}

/**************************************************************************
函数名称:	Clr_Gge_Select()
函数功能:	清除年龄选择
输入参数:	无
输出参数:	LCD
返回值  :	无
占用空间:	TBD
备    注:	无
**************************************************************************/
void Clr_Gge_Select(void)
{
    lcd_age_clr();      //清除年龄外框
    lcd_age0_clr();     //清除0-3月年龄图标
    lcd_age3_clr();     //清除3-36月年龄图标
    lcd_age36_clr();    //清除36+月年龄图标
}


/**************************************************************************
函数名称:	Disp_Unit()
函数功能:	根据单位设置显示对应单位
输入参数:	无
输出参数:	LCD
返回值  :	无
占用空间:	TBD
备    注:	无
**************************************************************************/
void Disp_Unit(void)
{
    if( uSetFlag.bits.Unit )
    {
        lcd_unit_f_en();		//显示华氏度
        lcd_unit_c_clr();       //摄氏度消隐
    }
    else
    {
        lcd_unit_c_en();		//显示摄氏度
        lcd_unit_f_clr();       //华氏度消隐
    }
    
}

/**************************************************************************
函数名称:	Disp_SmileFace()
函数功能:	仅显示笑脸
输入参数:	无
输出参数:	LCD
返回值  :	无
占用空间:	TBD
备    注:	无
**************************************************************************/
/*void Disp_SmileFace(void)
{
//	lcd_badface_clr();	//清哭脸
//	lcd_smileface_en();	//显笑脸
}*/

/**************************************************************************
函数名称:	void Disp_BadFace(void)
函数功能:	仅显示哭脸
输入参数:	无
输出参数:	LCD16
返回值  :	无
占用空间:	TBD
备    注:	生产检验模式、黑体模式使用
**************************************************************************/
/*void Disp_BadFace(void)
{
//	lcd_smileface_clr();	//清笑脸
//	lcd_badface_en();	//显哭脸
}*/

/**************************************************************************
函数名称:	void Disp_ModeSign(void)
函数功能:	根据不同模式显示不同标志
输入参数:	无
输出参数:	LCD16
返回值  :	无
占用空间:	TBD
备    注:	生产检验模式、黑体模式使用
**************************************************************************/
void Disp_ModeSign(void)
{
    #if Func_Ambient
    lcd_ntc_clr();
    #endif
    lcd_forehead_clr();	//清除额温标志
    lcd_obj_clr();		//清除物温标志
    switch ( eTestmode_num )
    {
        #if Func_Ambient
        case Airmode:
            lcd_ntc_en();
            Clr_Gge_Select();
            break;
        #endif
        case Foreheadmode:
            lcd_forehead_en();
            break;

        case Objectmode:
        case Insptectmode:
        case Blackbodymode:
            lcd_obj_en();
            break;
    }
}

/**************************************************************************
函数名称:	void Clr_ModeSign(void)
函数功能:	清除额温、耳温、物温标志
输入参数:	无
输出参数:	LCD16
返回值  :	无
占用空间:	TBD
备    注:	生产检验模式、黑体模式使用
**************************************************************************/
/*void Clr_ModeSign(void)
{
    lcd_forehead_clr();	//清除额温标志
    lcd_obj_clr();		//清除物温标志
}*/

/**************************************************************************
函数名称:	Disp_LowBat()
函数功能:	仅显示低电压符号
输入参数:	无
输出参数:	LCD
返回值  :	无
占用空间:	TBD
备    注:	无
**************************************************************************/
/*void Disp_LowBat(void)
{
    lcd_bat_en();	//显示低电压符号；
}*/

/**************************************************************************
函数名称:	Disp_OFF()
函数功能:	显示Off
输入参数:	无
输出参数:	LCD
返回值  :	无
占用空间:	TBD
备    注:	无
**************************************************************************/
void Disp_OFF(void)
{
    Clr_Disp();
    lcd3 = 0x05;
    lcd4 = 0x0F;
    lcd5 = 0x07;
    lcd6 = 0x01;
    lcd7 = 0x07;
    lcd8 = 0x01;
}

/**************************************************************************
函数名称:	Disp_On()
函数功能:	显示On
输入参数:	无
输出参数:	LCD
返回值  :	无
占用空间:	TBD
备    注:	无
**************************************************************************/
void Disp_On(void)
{
    Clr_Disp();
    lcd3 = 0x05;
    lcd4 = 0x0F;
    lcd5 = 0x06;
    lcd6 = 0x04;
}

/**************************************************************************
函数名称:	Disp_Lo()
函数功能:	显示Lo
输入参数:	无
输出参数:	LCD
返回值  :	无
占用空间:	TBD
备    注:	无
**************************************************************************/
void Disp_Lo(void)
{
    lcd3 = 0x00;
    lcd4 = 0x00;
    lcd5 = 0x05;
    lcd6 = 0x08;
    lcd7 = 0x06;
    lcd8 = 0x0C;
}

/**************************************************************************
函数名称:	Disp_Hi()
函数功能:	显示Hi
输入参数:	无
输出参数:	LCD
返回值  :	无
占用空间:	TBD
备    注:	无
**************************************************************************/
void Disp_Hi(void)
{
    lcd3 = 0x00;
    lcd4 = 0x00;
    lcd5 = 0x07;
    lcd6 = 0x06;
    lcd7 = 0x04;
    lcd8 = 0x00;
}

/**************************************************************************
函数名称:	Disp_Ready()
函数功能:	显示_ _ . _
输入参数:	无
输出参数:	LCD
返回值  :	无
占用空间:	TBD
备    注:	无
**************************************************************************/
void Disp_Ready(void)
{
    lcd3 = 0x00;
    lcd4 = 0x08;
    lcd5 = 0x08;
    lcd6 = 0x08;
    lcd7 = 0x00;
    lcd8 = 0x08;
    lcd2 = 0x00;	//模式标志全部清除
//	lcd_smileface_clr();	//清哭笑脸（从测试态退出）
//	lcd_badface_clr();
    lcd_mem_clr();   //清M标志（从记忆态退出）
    
}
/**************************************************************************
函数名称:	Disp_VoiceFlag()
函数功能:	显示声音的标志
输入参数:	无
输出参数:	LCD
返回值  :	无
占用空间:	TBD
备    注:	无
**************************************************************************/
void Disp_VoiceFlag(void)
{
    if( uSetFlag.bits.Voiceflag )		//	如果声音打开了
    {
        lcd_voice_en();			//显示喇叭
    }
    else
    {
        lcd_voice_clr();					//显示喇叭
    }
}

/**************************************************************************
函数名称:	Disp_Null()
函数功能:	记忆模式显示- - -
输入参数:	无
输出参数:	LCD
返回值  :	无
占用空间:	TBD
备    注:	无
**************************************************************************/
void Disp_Null(void)
{
    Clr_Disp888();
    lcd3 = 0x02;
    lcd4 = 0x00;
    lcd5 = 0x02;
    lcd6 = 0x00;
    lcd7 = 0x02;
    lcd8 = 0x00;
    lcd9 = 0x00;
    lcd10 = 0x00;
    lcd11 = 0x00;
    lcd12 = 0x00;
    lcd13 = 0x00;
    lcd14 = 0x00;
    lcd15 = 0x00;
    lcd16 = 0x00;
    lcd_mem_en();  //显示M标志
    Disp_Unit();
}

void Disp_Testing(void)
{
    Clr_Disp888();
    lcd3 = 0x00;
    lcd4 = 0x08;
    lcd5 = 0x08;
    lcd6 = 0x08;
    lcd7 = 0x00;
    lcd8 = 0x08;
}

/**************************************************************************
函数名称:	Disp_ErN()
函数功能:	显示错误代码ErN，n可以为0-9的值
输入参数:	无
输出参数:	LCD
返回值  :	无
占用空间:	TBD
备    注:	无
**************************************************************************/
void Disp_ErN(uint8 num)
{
    lcd3 = 0x07;
    lcd4 = 0x09;
    lcd5 = 0x06;
    lcd6 = 0x00;
    lcd7 = DispTable[ num ] >> 8;
    lcd8 = DispTable[ num ];
}

/**************************************************************************
函数名称:	void Disp_ErrMsg(uint8 ErrNum)
函数功能:	显示错误菜单
输入参数:	uErrFlag.g_ErrFlag
输出参数:	LCD
返回值  :	无
占用空间:	28 words
备    注:	错误存在优先级（Er2>Lo/Hi>Er3/Er4），优先级可以在本程序定义，也可以有根据错误发生的先后决定
**************************************************************************/
void Disp_ErrMsg(void)
{
    switch (uErrFlag.g_ErrFlag)
    {
        case 1:
            Disp_ErN(1);
            break;
        case 2:
            Disp_ErN(2);
            break;
        case 4:
            Disp_ErN(3);
            break;
        case 8:
            Disp_ErN(4);
            break;
        case 0x10:
            Disp_ErN(1);		//ER5直接显示ER1
            break;
        case 0x20:
            Disp_ErN(6);
            break;
        case 0x40:
            Disp_Lo();
            break;
        case 0x80:
            Disp_Hi();
            break;
        default:
            break;
    }
}

/**************************************************************************
函数名称:	Disp_NtcEr2()
函数功能:	显示环温错误代码Er2
输入参数:	无
输出参数:	LCD
返回值  :	无
占用空间:	TBD
备    注:	无
**************************************************************************/
/*void Disp_NtcEr2(void)
{
    lcd9 = 0x07;
    lcd10 = 0x09;
    lcd11 = 0x06;
    lcd12 = 0x00;
    lcd13 = 0x06;
    lcd14 = 0x0B;
    lcd15 = 0x00;
    lcd16 = 0x00;
    lcd8 &= 0x80;
    lcd9 = 0x00;
    lcd16 &= 0x80;
}*/

/**************************************************************************
函数名称:	Disp_CAL()
函数功能:	黑体模式显示CAL
输入参数:	无
输出参数:	LCD
返回值  :	无
占用空间:	TBD
备    注:	无
**************************************************************************/
void Disp_CAL(void)
{
    Clr_Disp();
    lcd3 = 0x05;
    lcd4 = 0x09;
    lcd5 = 0x07;
    lcd6 = 0x07;
    lcd7 = 0x05;
    lcd8 = 0x08;
}

/**************************************************************************
函数名称:	Disp_Ab()
函数功能:	调试模式显示Ab
输入参数:	无
输出参数:	LCD
返回值  :	无
占用空间:	TBD
备    注:	无
**************************************************************************/
void Disp_Ab(void)
{
    Clr_Disp();
    lcd3 = 0x00;
    lcd4 = 0x00;
    lcd5 = 0x07;
    lcd6 = 0x07;
    lcd7 = 0x07;
    lcd8 = 0x0C;
}

/**************************************************************************
函数名称:	Disp_PAS()
函数功能:	调试模式显示PAS
输入参数:	无
输出参数:	LCD
返回值  :	无
占用空间:	TBD
备    注:	无
**************************************************************************/
void Disp_PAS(void)
{
    Clr_Disp();
    lcd3 = 0x07;
    lcd4 = 0x03;
    lcd5 = 0x07;
    lcd6 = 0x07;
    lcd7 = 0x03;
    lcd8 = 0x0D;
}

/**************************************************************************
函数名称:	Disp_Err()
函数功能:	调试模式显示Err
输入参数:	无
输出参数:	LCD
返回值  :	无
占用空间:	TBD
备    注:	无
**************************************************************************/
void Disp_Err(void)
{
    lcd3 = 0x07;
    lcd4 = 0x09;
    lcd5 = 0x06;
    lcd6 = 0x00;
    lcd7 = 0x06;
    lcd8 = 0x00;
}

/**************************************************************************
函数名称:	Disp_Debug1()
函数功能:	绑定检测模式显示测试画面1
输入参数:	无
输出参数:	LCD
返回值  :	无
占用空间:	TBD
备    注:	无
**************************************************************************/
void Disp_Debug1(void)
{
    lcd9 = 0x06;
    lcd1 = 0x03;
    lcd2 = 0x07;
    lcd3 = 0x06;
    lcd4 = 0x05;
    lcd5 = 0x06;
    lcd6 = 0x05;
    lcd7 = 0x0E;
    lcd8 = 0x05;
    lcd0 = 0x05;
}

/**************************************************************************
函数名称:	Disp_Debug2()
函数功能:	绑定检测模式显示测试画面2
输入参数:	无
输出参数:	LCD
返回值  :	无
占用空间:	TBD
备    注:	无
**************************************************************************/
void Disp_Debug2(void)
{
    
    lcd0 = 0x0A;
    lcd1 = 0x0C;
    lcd2 = 0x08;
    lcd3 = 0x09;
    lcd4 = 0x0A;
    lcd5 = 0x09;
    lcd6 = 0x0A;
    lcd7 = 0x01;
    lcd8 = 0x0A;

    lcd9 = 0x09;

}

/**************************************************************************
函数名称:	void Disp_DebugPASn(uint8 num)
函数功能:	绑定检测模式显示PASn(n为:0-9) 
输入参数:	无
输出参数:	LCD
返回值  :	无
占用空间:	TBD
备    注:	
            1、屏幕区别 无时间显示的屏幕显示 PSn(n为:0-9)  21/10/17 王壮
**************************************************************************/
void Disp_DebugPASn(uint8 num)
{
#if Screen_Time
    lcd9 = 0x07;
    lcd10 = 0x03;
    lcd11 = 0x07;
    lcd12 = 0x07;
    lcd13 = 0x03;
    lcd14 = 0x0D;
    lcd15 = DispTable[ num ] >> 8;
    lcd16 = DispTable[ num ];
#else
    lcd3 = 0x07;
    lcd4 = 0x03;
    lcd5 = 0x03;
    lcd6 = 0x0D;
    lcd7 = DispTable[ num ] >> 8;
    lcd8 = DispTable[ num ];
#endif
}

/**************************************************************************
函数名称:	Disp_12H()
函数功能:	设置态显示12H
输入参数:	无
输出参数:	LCD
返回值  :	无
占用空间:	TBD
备    注:	无
**************************************************************************/
void Disp_12H(void)
{
    Clr_Disp();
    lcd9 = 0x00;
    lcd10 = 0x06;
    lcd11 = 0x06;
    lcd12 = 0x0B;
    lcd13 = 0x07;
    lcd14 = 0x06;
}

/**************************************************************************
函数名称:	Disp_24H()
函数功能:	设置态显示24H
输入参数:	无
输出参数:	LCD
返回值  :	无
占用空间:	TBD
备    注:	无
**************************************************************************/
void Disp_24H(void)
{
    Clr_Disp();
    lcd9 = 0x06;
    lcd10 = 0x0B;
    lcd11 = 0x03;
    lcd12 = 0x06;
    lcd13 = 0x07;
    lcd14 = 0x06;
}

/**************************************************************************
函数名称:	Disp_Ch()
函数功能:	设置态显示CH
输入参数:	无
输出参数:	LCD
返回值  :	无
占用空间:	TBD
备    注:	无
**************************************************************************/
void Disp_Ch(void)
{
    Clr_Disp();
    lcd5 = 0x05;
    lcd6 = 0x09;
    lcd7 = 0x07;
    lcd8 = 0x04;
}

/**************************************************************************
函数名称:	Disp_En()
函数功能:	设置态显示EN
输入参数:	无
输出参数:	LCD
返回值  :	无
占用空间:	TBD
备    注:	无
**************************************************************************/
void Disp_En(void)
{
      Clr_Disp();
    lcd5 = 0x07;
    lcd6 = 0x09;
    lcd7 = 0x06;
    lcd8 = 0x04;
}

/**************************************************************************
函数名称:	Disp_Table1()
函数功能:	显示Table1
输入参数:	无
输出参数:	LCD
返回值  :	无
占用空间:	TBD
备    注:	无
**************************************************************************/
void Disp_Table1(void)
{
    Clr_Disp();
    lcd3 = 0x07;
    lcd4 = 0x08;
    lcd5 = 0x00;
    lcd6 = 0x06;
}

/**************************************************************************
函数名称:	Disp_Table2()
函数功能:	显示Table2
输入参数:	无
输出参数:	LCD
返回值  :	无
占用空间:	TBD
备    注:	无
**************************************************************************/
void Disp_Table2(void)
{
    Clr_Disp();
    lcd3 = 0x07;
    lcd4 = 0x08;
    lcd5 = 0x06;
    lcd6 = 0x0B;
}

/**************************************************************************
函数名称:	Disp_Dis_err
函数功能:	距离检测失败报错
输入参数:	
输出参数:	LCD
返回值  :	无
占用空间:	TBD
备    注:	无
**************************************************************************/
void Disp_Dis_err(void)
{
    /*uint16 R_LCD3=num;
    //取个位
    R_LCD3 = num % 10;*/

    #if Nation ==0		//显示 1-5
        //对于程序编码888一定会显示的
        lcd3 = DispTable[ 1 ] >> 8;
        lcd4 = DispTable[ 1 ];
        lcd5 = SG>>8;
        lcd6 = 0x00;
        lcd7 = DispTable[ 5 ] >> 8;
        lcd8 = DispTable[ 5 ];
        /*lcd7 = DispTable[ R_LCD3 ] >> 8;
        lcd8 = DispTable[ R_LCD3 ];*/
    #else				//显示FAR
        lcd3 = 0x07;
        lcd4 = 0x01;
        lcd5 = 0x07;
        lcd6 = 0x07;
        lcd7 = 0x0f;
        lcd8 = 0x03;	
    #endif		

    if( eTestmode_num == Insptectmode )		//产测模式下，需要清除小数字
         lcd15 = lcd16 = 0;
}
/**************************************************************************
函数名称:	Disp_Text_num()
函数功能:	在4位的小数字显示区域显示一个数值，作为测试用
输入参数:	要显示的四位数
输出参数:	
返回值  :	无
占用空间:	TBD
备    注:	无
**************************************************************************/
void Disp_Text_num(uint16  num)
{
    uint8 R_LCD1,R_LCD2,R_LCD3,R_LCD4;
    R_LCD1 = num/1000%10;
    R_LCD2 = num/100%10;
    R_LCD3 = num/10%10;
    R_LCD4 = num/1%10;

#if Screen_Time
    lcd9 = DispTable[ R_LCD1 ] >> 8;
    lcd10 = DispTable[ R_LCD1 ];
    lcd11 = DispTable[ R_LCD2 ] >> 8;
    lcd12 = DispTable[ R_LCD2 ];
    lcd13 = DispTable[ R_LCD3 ] >> 8;
    lcd14 = DispTable[ R_LCD3 ];
    lcd15 = DispTable[ R_LCD4 ] >> 8;
    lcd16 = DispTable[ R_LCD4 ];	
#else
    //最高位置1
    if( R_LCD1 )
        if(1 == R_LCD1)
            lcd2 = 0x01; //用第三个符号代替千位1
        else if(2 == R_LCD1)
            lcd2 = 0x02; //用第二个符号代替千位2
    else
        lcd2 = 0x00;
    //R_LCD1如果非0，不管R_LCD2是否为0都要显示，如果R_LCD1为0，那么R_LCD2非0才会显示
    if( R_LCD2 !=0 || R_LCD1!=0)
    {
        lcd3 = DispTable[ R_LCD2 ] >> 8;
        lcd4 = DispTable[ R_LCD2 ];
    }
    else
    {
        lcd3 = 0x00;
        lcd4 = 0x00;
    }
    lcd5 = DispTable[ R_LCD3 ] >> 8;
    lcd6 = DispTable[ R_LCD3 ];
    lcd7 = DispTable[ R_LCD4 ] >> 8;
    lcd8 = DispTable[ R_LCD4 ];
#endif
}

/**************************************************************************
函数名称:	LCD_Location_Hints_Show()
函数功能:	显示额温枪靠近额头的动画
输入参数:	无
输出参数:	无
返回值  :	无
占用空间:	TBD
备    注:	无
**************************************************************************/
void LCD_Location_Hints_Show(void)
{
    uint8 L_Speed=30; 	//移动单位速度=L_Speed*10ms
    lcd2 &= 0x08;

    if( L_Mode<L_Speed )
        lcd2 |= 0x01;
    else if( L_Mode<L_Speed*2 )
        lcd2 |= 0x02;
    else if( L_Mode<L_Speed*3 )
        lcd2 |= 0x04;

    L_Mode++;
    L_Mode %= (L_Speed*3);

}

/**************************************************************************
函数名称:	LCD_Location_Hints_Disshow()
函数功能:	隐藏额温枪靠近额头的动画
输入参数:	无
输出参数:	无
返回值  :	无
占用空间:	TBD
备    注:	无
**************************************************************************/
void LCD_Location_Hints_Disshow(void)
{
    lcd2 &= 0x08;
    L_Mode = 0;
}

/**************************************************************************
函数名称:	LCD_Location_Pause()
函数功能:	显示额温枪已经靠近额头的提示
输入参数:	无
输出参数:	无
返回值  :	无
占用空间:	TBD
备    注:	无
**************************************************************************/
/*void LCD_Location_Pause(void)
{
    lcd2 &= 0x08;
    lcd2 |= 0x01;
}*/


/**************************************************************************
函数名称：	void LVD_Display(void)
函数功能：	低电时显示
输入参数：	void
输出参数：	void
返回值  ：	无
**************************************************************************/
void LVD_Display(void)
{
    if(uStaFlag.bits.midBat != 1 && uStaFlag.bits.LowBat != 1)
    {//正常电压
        lcd_fullbat_en();
        lcd_bat_en();
    }
    else if(uStaFlag.bits.LowBat != 1 && uStaFlag.bits.midBat == 1)
    {
        lcd_bat_xor();
        lcd_fullbat_clr();
    }
}