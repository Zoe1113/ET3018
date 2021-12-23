/**************************************************************************
文件名称：	App_CaliMode.c
说    明：	核心算法（应用层）
作    者:	Liaoy
版    本：	V1.0
芯	  片:	SN8P29XX
修订记录：
**************************************************************************/
#include "Include.h"

/* 本核心程序几大注意事项，修改时请留意 */
/*************************************
1、思考：要封装到什么程序？完全不知道如何计算？
2、数组大小不可随意修改；
3、F_First_Enter_EarTp和F_First_Enter_ForeheadTp注意清0位置；
与汇编不一样的地方有两点，其他均一致：
4、滤波问题，目前未写滤波函数；
5、S_Forehead_Temp_Determine被简化过，原本是新比老大0.1，则新，0.1以内求平均，改成只取大的；
*************************************/

//只在本文件内使用的宏定义
#define FilterNum 0x06		//ADC滤波个数

int16 Forehead_array[Forehead_Num]; //额温Tp数据表格
bit F_First_Enter_ForeheadTp = 0;	//首次进入额温采集标志位



/**************************************************************************
函数名称：	uint8 Adc_Filter( int16 *ptr, uint8 length )
函数功能：	获取额温tp count
输入参数：	ptr（数组）、length（数组有效长度）
输出参数：	ptr（滤波后数组）
返回值  ：	length（滤波后数组有效长度）
占用空间：	TBD
备    注：	保密
廖彦版本：
1、核心：递推平均滤波；
2、前4笔平均值和后4笔平均值(后3笔+新1笔)的差异<N，则认为稳定，否则判为不稳定；
当不稳定的次数连续发生4次，则认为数据发生质变，取新数据后面的数据，丢弃前面所有数据；
当不稳定的次数连续发生小于4次，则认为数据为异常值，丢弃这中间的3笔数据；
注：等效于第1笔((a+b+c+d)/4)和第5笔((b+c+d+e)/4)的判定，依次类推；
3、陶成林版本是在廖彦版本上修改的，引入了需同时满足“(新值+前最大值)/2>前最大值”，才会重排队列→仅针对额温；
4、金顺鑫版本删除质变的判定，只当做普通滤波使用，可以允许丢弃2笔异常值(<3次)；
注：金顺鑫这么做的原因是因为如果扫描过程中，第1s的数据如果恰巧抖动厉害数据很少，可能会发生第一秒无数据的情况（尤其是异常发生在最后面4笔）
但意义不是很大，因为没有丢弃也算是参与运算了；
关于滤波程序的应用：
宏康程序：耳温（拐点无滤波）、额温（最大值）、黑体（平均值）、生产（平均值）是调用了滤波函数，物温没有滤波且是平均值；
松翰程序（增加滤波算法前）：无；
松翰程序：耳温（拐点无滤波）、额温（最大值）、物温（最大值）、黑体（平均值）、生产（平均值）是调用了滤波函数；
5、本程序发现过的bug，当lenth<=4时for循环继续导致除ptr外的ram全部被变掉，如果lenth<8笔，但4-7笔数据是不稳定的（未触发重排队列），应该丢弃末尾数据
**************************************************************************/
uint8 Adc_Filter( int16 *ptr, uint8 length )
{
	uint8 i=0, j, l_UnstableCount;
	int16 l_AdcSum, l_AdcSumTemp;
	int16 AdcTemp;



	l_UnstableCount = 0;
	l_AdcSum = ptr[0];						//取数组首笔数据
#if ZCF_debug	
	for( i=0;i<length;i++ )
	{
		Send_debug(0x30+ptr[i]/1000%10);
		Send_debug(0x30+ptr[i]/100%10);
		Send_debug(0x30+ptr[i]/10%10);
		Send_debug(0x30+ptr[i]/1%10);
		Send_debug(',');								
	}	
	Send_debug('\r');Send_debug('\n');
#endif
	i=0;
	while( i<(length-4) )        //判断当前指针是否指向末尾，如不是，继续执行
	{
		l_AdcSumTemp = ptr[i+4];			//取此笔数据的后4笔数据
		AdcTemp = labs(l_AdcSumTemp-l_AdcSum);            //差取绝对值

		if( AdcTemp > 64 )                  //如果误差大于64
		{           
			l_UnstableCount++;    	        //不稳定系数<64
		}
		else
		{
			//  0     1     2     3    4    5    6     7      8      9
			//  10    10   10    10  10   100    100    11    11    11
			//  10    10   10    10  10   11     11    11     11    11 
			if( ( l_UnstableCount<3 )&&( l_UnstableCount>0 ) )          //不稳定个数在两个极其以内，剔除   
			{
				length -= l_UnstableCount;           					//总长度减去剔除的个数

				for(j=i+4-l_UnstableCount;j<length;j++)					//计算到异常的字节数，讲后面的数据前部往前移动
				{
					ptr[j]=ptr[j+l_UnstableCount];
				}	
				i-=l_UnstableCount;                                     //重新定位下一笔计算值
			}
			l_UnstableCount	=0;	                                        //清楚不稳定系数
		}
		i++;                       										//指针自加

	}

#if ZCF_debug	
	for( i=0;i<length;i++ )
	{
		Send_debug(0x30+ptr[i]/1000%10);
		Send_debug(0x30+ptr[i]/100%10);
		Send_debug(0x30+ptr[i]/10%10);
		Send_debug(0x30+ptr[i]/1%10);
		Send_debug(',');								
	}	
	Send_debug('\r');Send_debug('\n');
#endif

	return length;
}
/**************************************************************************
函数名称：	void Get_Forehead_Tp( int16 L_buf )
函数功能：	获取额温tp count
输入参数：	g_AdcData
输出参数：	Forehead_array[]
返回值  ：	无
占用空间：	TBD
备    注：	保密
**************************************************************************/
void Get_Forehead_Tp( int16 L_buf )
{
	static uint8 i;
	uint8 j;

	//首次进来滤波剔除前FilterNum个Adc count
	if( !F_First_Enter_ForeheadTp )
	{
		if( g_AdcCount > FilterNum )
		{
			F_First_Enter_ForeheadTp = 1;
			//清除所有静态变量
			g_AdcCount = 0;
			i = 0;
		}
	}
	else
	{
		//当前adc入栈数组保存
		if( i != Forehead_Num )
		{
			Forehead_array[i] = L_buf;
			i++;
		}
		else
		{
			//当前值永远存放在数组的最后1个
			for( j=0; j< (Forehead_Num-1); j++ )
			{
				Forehead_array[j] = Forehead_array[j+1];
			}
			Forehead_array[Forehead_Num-1] = L_buf;
		}
	}
}

/**************************************************************************
函数名称：	int16 Get_Forehead_Tp_Max_Avg(uint8 length)
函数功能：	获取额温tp最大值平均值
输入参数：	Forehead_array[]、Num（平均值个数，最大不可超过数组个数ArrayNum_Max）
输出参数：	L_buf（最大值平均值）
返回值  ：	L_buf（最大值平均值）
占用空间：	TBD
备    注：	保密
**************************************************************************/
int16 Get_Forehead_Tp_Max_Avg(uint8 length)
{
	uint8 i;
	uint8 j = 0;
	int16 L_buf = 0x8000;	//赋最小初值
	int32 L_Sum = 0;

	//找数组中的最大值
	for( i=0; i<length; i++ )
	{
		if( Forehead_array[i] > L_buf )
		{
			L_buf = Forehead_array[i];
		}
	}

	//最大值-20count（0.2℃对应的count）作为基准值
	L_buf = L_buf - 20;

	//找出最大值0.2℃范围内所有Adc并求平均值
	for( i=0; i<length; i++ )
	{
		if( Forehead_array[i] > L_buf )
		{
			L_Sum += Forehead_array[i];
			j++;
		}
	}

	L_buf = L_Sum/j;
	return L_buf;
}
