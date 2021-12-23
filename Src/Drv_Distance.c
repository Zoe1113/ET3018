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
    I2C_Enable();                           //IIC引脚使能
    I2C_masterInit();
    Delay50us(1000);                        //延时，等待稳定
/*
    //PS使能和增益控制寄存器0x81
    // Gain = 16，    Command = 0x03 
    // For Gain = 32, Command = 0x0B
    // For Gain = 64, Command = 0x0F   
*/
    I2C_DIS_W(0x81,0x03);                
    Delay50us(1000);
/*
    // Set LED Pulse Freq 30kHz (duty cycle 100%, peak curr 100mA)
    Register_Addr = 0x82 // PS_LED register
    Command = 0x1F // Pulse Freq = 30kHz, (duty cyc 100%, peak curr 100mA)
    // For Pulse Freq = 40kHz, (100%, 100mA), Command = 0x3F
    // For Pulse Freq = 50kHz, (100%, 100mA), Command = 0x5F
    // For Pulse Freq = 60kHz, (100%, 100mA), Command = 0x7F
    // For Pulse Freq = 70kHz, (100%, 100mA), Command = 0x9F
    // For Pulse Freq = 80kHz, (100%, 100mA), Command = 0xBF
    // For Pulse Freq = 90kHz, (100%, 100mA), Command = 0xDF
    // For Pulse Freq = 100kHz, (100%, 100mA), Command = 0xFF  

    // Set LED Duty Cycle 25% (pulse freq 60kHz, peak curr 100mA)
    Register_Addr = 0x82 // PS_LED register
    Command = 0x67 // Duty Cycle = 25%, (pulse freq 60kHz, peak curr 100mA)
    // For Duty Cycle = 50%, (60kHz, 100mA), Command = 0x6F
    // For Duty Cycle = 75%, (60kHz, 100mA), Command = 0x77
    // For Duty Cycle = 100%, (60kHz, 100mA), Command = 0x7F

    // Set LED Peak Current 5mA (pulse freq 60kHz, duty cycle 100%)
    Register_Addr = 0x82 // PS_LED register
    Command = 0x78 // Peak Current = 5mA, (pulse freq 60kHz, duty cyc 100%)
    // For Peak Current = 10mA, (60kHz, 100%), Command = 0x79
    // For Peak Current = 20mA, (60kHz, 100%), Command = 0x7A
    // For Peak Current = 50mA, (60kHz, 100%), Command = 0x7B
*/
    I2C_DIS_W(0x82,0x1f);
    Delay50us(1000);

/*
 PS_N_Pulses Register (0x83)
The PS_N_Pulses register controls the number of LED pulses to be emitted   
    num :0x1-0xf   ,1-15鑴夊啿鍙?閫?
*/
    I2C_DIS_W(0x83,0x5);
    Delay50us(1000);
/*
    // Set PS Repeat Rate 50ms
    Register_Addr = 0x84 // PS_MEAS_RATE register
    Command = 0x00 // Meas rate = 50ms

        0000 50ms
        0001 70ms
        0010 100ms (default)
        0011 200ms
        0100 500ms
        0101 1000ms
        0110/0111     2000ms
        1XXX 10ms
    WriteByte(Slave_Addr, Register_Addr, Command) 
*/  
    I2C_DIS_W(0x84,0x00);   
    Delay50us(1000);    
}
void LTR553_DisInit(void)
{
    I2C_Enable();                           //IIC引脚使能
    I2C_masterInit();
    Delay50us(1000);                        //延时，等待稳定

    I2C_DIS_W(0x81,0x00);                
    Delay50us(1000);

    I2C_DIS_W(0x82,0x7f);
    Delay50us(1000);

    I2C_DIS_W(0x83,0x1);
    Delay50us(1000);

    I2C_DIS_W(0x84,0x02);   
    Delay50us(1000);   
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
    distance = I2C_DIS_R(0x8d)+(I2C_DIS_R(0x8e)*256);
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
