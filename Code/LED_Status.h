#ifndef _LED_STATU_H
#define _LED_STATU_H
/*
3.95 以上 百分之66% -- 100% 显示3格
3.74 以上  百分之33% -- 66%  显示 2格
3.62  以上 百分之0% ---- 33%  显示 1格
3.62  以下 闪烁提示
3.44   以下 自动关机
*/
#define		BATTERY_POWER_100		3950
#define		BATTERY_POWER_70		3740
#define		BATTERY_POWER_30		3620
#define		BATTERY_POWER_00		3440//3140//3440
void SetChargeLedStatus(unsigned short mPowVol);

void LED_SetChargeStatus(unsigned char mleddat);

void LED_PowerON_Status(void);

#endif


