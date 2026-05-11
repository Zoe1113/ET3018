#include "Include.h"

/*****************************************************************
*Module Name: LTR553_Init
*Module Date: 2020-719
*Module Auth: ZCF
*Description: LTR553距离传感器初始化函数
*Module Input：无
*Module Output：无
*Others:
*evision History:
*****************************************************************/
void LTR553_Init(void)
{
    //LTR553_DisInit();
    I2C_Enable();                           //IIC引脚使能
    I2C_masterInit();
    Delay1ms(50);                        //延时，等待稳定

    //使能PS测量
    I2C_DIS_W(0x81,0x12);                
    Delay1ms(50);  

/**
 * 占空比100%，32us，0ma   ————》  0x78
 * 占空比100%，32us，50ma  ————》  0x79
 * 占空比100%，32us，100ma ————》  0x7A
 * 占空比50%， 32us，100ma ————》  0x5A
 * 占空比100%，32us，190ma ————》  0x7E
 * 占空比50%，32us，190ma ————》    0x5E
*/
    I2C_DIS_W(0x82,0x5E);
    Delay1ms(50);  

    //脉冲计数为16  0x0F

    I2C_DIS_W(0x83,0x04);
    Delay1ms(50);  
    //50ms工作一次
    I2C_DIS_W(0x84,0x03);   
    Delay1ms(50);    
 
/**
 * 50ms ————》 0x03
*/
    // I2C_DIS_W(0x84,0x03);   
    // Delay50us(1000);    
}
void LTR553_DisInit(void)
{
    I2C_Enable();                           //IIC引脚使能
    I2C_masterInit();
    Delay1ms(50);                          //延时，等待稳定

    //ps待机模式
    I2C_DIS_W(0x81,0x10);                
    Delay1ms(50);  

    I2C_DIS_W(0x82,0x7A);
    Delay1ms(50);  

    I2C_DIS_W(0x83,0x00);
    Delay1ms(50);  

    I2C_DIS_W(0x84,0x04);   
    Delay1ms(50);    
}
/*****************************************************************
*Module Name: LTR553_Disval_back
*Module Date: 2020-719
*Module Auth: ZCF
*Description: LTR553的距离数值返回函数
*Module Input锛? 鏃?
*Module Output锛氭棤
*Others:
*evision History:
*****************************************************************/
uint16 LTR553_Disval_back(void)
{
    uint16 distance;
    I2C_masterInit();
    distance = I2C_DIS_R(0x92)+I2C_DIS_R(0x93)*256;
    return distance;
}

uint16 LTR553_Disval_Cail(void)
{
    uint16 SumData=0;
	uint16 MaxDat=0;             //最大值
	uint16 MinData=0xffff;        //最小值
    uint16 DisData = 0;           //读取的数据暂存
    uint8 i;                      //计数

    for(i=0;i<6;i++)
    {
        DisData = LTR553_Disval_back();
        SumData += DisData;
        if( DisData>MaxDat )
            MaxDat = DisData;
        else if( DisData<MinData )
        {
            MinData = DisData;
        }
        
        Delay10ms(11);           //延时110ms，理论来说这个模块读取间隔保持为100ms即可
    }
    SumData = (SumData - MaxDat-MinData);
    return (uint16)( SumData/4 );
}
