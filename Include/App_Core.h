#ifndef _App_Core_H
#define _App_Core_H

#define Forehead_Num 32 //额温采样个数



extern bit F_First_Enter_ForeheadTp;
extern int16 Forehead_array[Forehead_Num];

void Get_Forehead_Tp( int16 L_buf );
int16 Get_Forehead_Tp_Max_Avg(uint8 length);
void Backup_Testing_Param(void);
uint8 Adc_Filter( int16 *ptr, uint8 length );
#endif
