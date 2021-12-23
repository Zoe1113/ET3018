#ifndef __DRV_DISTANCE_H
#define __DRV_DISTANCE_H



/****************************************************************
 *文件名称：Drv_Distance_h
 *文件功能：基于距离传感器的驱动函数
 *项目作者：Zcf
 *项目日期：2020-0709
 *项目说明：底层的IIC函数还是参照现有的，直接在驱动函数上做配置
****************************************************************/

void LTR553_Init(void);
uint16 LTR553_Disval_back(void);
uint16 LTR553_Disval_Cail(void);
void LTR553_DisInit(void);


#endif