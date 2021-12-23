/**************************************************************************
文件名称：	App_FTOffset.c
说    明：	额温修正相关函数集合（应用层）
作    者:	Liaoy
版    本：	V1.2
芯	  片:	SN8P29XX
适用机型：	ET206、ET306、ET205、ET305
备	  注：
修订记录：
V1.0：宏康芯片人体修正；
V1.1：按照疫情情况将国内外统一为2020519的修正，其他历史记录看excel；
V1.2：根据棒米要求再次抬高低温修正20200815，ly20200815
**************************************************************************/
#include "Include.h"

#include "Include.h"

/**************************************************************************
;FT offset table 26℃~41℃
;ET06 非接触式
**************************************************************************/
uint16 __ROM FTOffsetTable[217] = {	0x03E3, 0x03B9, 0x038F, 0x0365, 0x033B, 0x0311, 0x02E7, 0x02BD, 0x0293, 0x0269, 0x023F, 0x0215, 0x01EB, 0x01C1, 0x0197, 0x017C, 0x0177, 0x0186, 0x0172, 0x0159, 0x016D, 0x0181, 0x0196, 0x01AC, 0x01C3, 0x01C3, 0x01C3, 0x01C3, 0x01C3, 0x01C3, 0x01C3,
									0x03BB, 0x0391, 0x0367, 0x033D, 0x0313, 0x02E9, 0x02BF, 0x0295, 0x026B, 0x0241, 0x0217, 0x01ED, 0x01C3, 0x0199, 0x016F, 0x0154, 0x0140, 0x0140, 0x0154, 0x0140, 0x0153, 0x0166, 0x017A, 0x018F, 0x01A5, 0x01A5, 0x01A5, 0x01A5, 0x01A5, 0x01A5, 0x01A5,
									0x03A3, 0x0379, 0x034F, 0x0325, 0x02FB, 0x02D1, 0x02A7, 0x027D, 0x0253, 0x0229, 0x01FF, 0x01D5, 0x01AB, 0x0181, 0x0157, 0x013C, 0x0122, 0x0104, 0x0109, 0x0127, 0x0139, 0x014B, 0x015E, 0x0172, 0x0187, 0x0187, 0x0187, 0x0187, 0x0187, 0x0187, 0x0187,
									0x038F, 0x0365, 0x033B, 0x0311, 0x02E7, 0x02BD, 0x0293, 0x0269, 0x023F, 0x0215, 0x01EB, 0x01C1, 0x0197, 0x016D, 0x0143, 0x0128, 0x010E, 0x00EB, 0x00C8, 0x00DC, 0x0113, 0x0124, 0x0136, 0x0149, 0x015D, 0x015D, 0x015D, 0x015D, 0x015D, 0x015D, 0x015D,
									0x037B, 0x0351, 0x0327, 0x02FD, 0x02D3, 0x02A9, 0x027F, 0x0255, 0x022B, 0x0201, 0x01D7, 0x01AD, 0x0183, 0x0159, 0x012F, 0x0114, 0x00FA, 0x00D2, 0x00AF, 0x00A5, 0x00D2, 0x00E2, 0x00F3, 0x0105, 0x0118, 0x0118, 0x0118, 0x0118, 0x0118, 0x0118, 0x0118,
									0x035D, 0x0333, 0x0309, 0x02DF, 0x02B5, 0x028B, 0x0261, 0x0237, 0x020D, 0x01E3, 0x01B9, 0x018F, 0x0165, 0x013B, 0x0111, 0x00F6, 0x00DC, 0x00B4, 0x00A0, 0x0078, 0x006E, 0x007D, 0x008D, 0x009E, 0x00B0, 0x00B0, 0x00B0, 0x00B0, 0x00B0, 0x00B0, 0x00B0,
									0x033F, 0x0315, 0x02EB, 0x02C1, 0x0297, 0x026D, 0x0243, 0x0219, 0x01EF, 0x01C5, 0x019B, 0x0171, 0x0147, 0x011D, 0x00F3, 0x00D8, 0x00BE, 0x0096, 0x0082, 0x0064, 0x0050, 0x0046, 0x003C, 0x0032, 0x0028, 0x001E, 0x0014, 0x000A, 0x0000, 0x0000, 0x0000, 
								};


/**************************************************************************
函数名称：	Forehead_Compensate()
函数功能：	额温临床修正
输入参数：	g_TpStep、R_NtcStep
输出参数：	g_TpStep(修正后)
返回值  ：	无
占用空间：	TBD
备    注：	无
;请注意:
;①、本程序可根据实际修正表格做上下限调整
;②、本程序只针对人体，故均为无符号数
;③、本程序之前已经判断过NTC范围
;④、此程序修改必须进行测试（测试用例：目标温度低于26，目标温度高于41，环温正好为40）
**************************************************************************/
void Forehead_Compensate(void)
{
	uint16 value1,value2,value3;
	uint8 R_NtcSection,R_FTSection;
	bit F_NegFlag = 0;

	//先确定R_NtcSection区块
	//R_NtcSection=(g_NtcStep/100-10)/5
	R_NtcSection = g_NtcStep / 500 - 2;

	//再确定R_FTSection区块
	//R_FTSection=((g_TpStep)/10-260)/5=(g_TpStep)/50-52
	if ( g_TpStep < 2600 )
	{
		R_FTSection = 0;
		g_TpStep += S_NtcFTValue(R_NtcSection,R_FTSection);
	}
	else if ( g_TpStep > 4100 )
	{
		R_FTSection = 30;
		g_TpStep += S_NtcFTValue(R_NtcSection,R_FTSection);
	}
	else
	{
		R_FTSection = g_TpStep / 50 - 52;

		//插值法计算当前R_NtcStep对应的R_FTSection修正值
		value1 = S_NtcFTValue(R_NtcSection,R_FTSection);

		//插值法计算当前R_NtcStep对应的R_FTSection+1修正值
		R_FTSection += 1;
		value2 = S_NtcFTValue(R_NtcSection,R_FTSection);

		//计算最终的修正值，此处可能会存在正负问题
		if ( value1 < value2 )
		{
			value1 = value2 - value1;
			F_NegFlag = 1;
		}
		else
		{
			value1 -= value2;
		}

		value3 = (uint16)R_FTSection * 50 + 2600;

		value1 = value1 * ( value3 - g_TpStep) / 50;

		value3 = value2 + value1;
		if(F_NegFlag)
		{
			value3 = value2 - value1;
		}
		g_TpStep += value3;
	}
}

/**************************************************************************
函数名称：	Forehead_Compensate()
函数功能：	额温临床修正
输入参数：	g_TpStep、R_NtcStep
输出参数：	g_TpStep(修正后)
返回值  ：	无
占用空间：	TBD
备    注：	无
;请注意:
;①、本程序可根据实际修正表格做上下限调整
;②、本程序只针对人体，故均为无符号数
;③、本程序之前已经判断过NTC范围
**************************************************************************/
uint16 S_NtcFTValue(uint8 R_NtcSection, uint8 R_FTSection)
{
	uint16 i,a,b,c,value;

	//插值法计算当前R_NtcStep对应的R_FTSection修正值
	i = (uint16)R_NtcSection * 31 + R_FTSection;
	a = FTOffsetTable[i];

	//如果R_NtcSection正好是40度，则b为0
	if ( R_NtcSection != 6 )
	{
		i = (uint16)(R_NtcSection + 1) * 31 + R_FTSection;
		b = FTOffsetTable[i];
		//此处a一定大于b;
		a = a - b;
		//计算Value
		c = (uint16)(R_NtcSection + 1) * 500 + 1000;
		value = ( c - g_NtcStep ) * a / 500 ;
		value +=  b;
	}
	else
	{
		value = a;
	}
	return value;
}
