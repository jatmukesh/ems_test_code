#include "LED_Status.h"
#include "PDL.h"
#include "macros.h"

extern _PDL		PRINTER_PDL ;

//#define		BATTERY_POWER_100		3950
//#define		BATTERY_POWER_70		3740
//#define		BATTERY_POWER_30		3620
//#define		BATTERY_POWER_00		3440

//PRINTER_PDL.SYS._LED_BT_Link_OFF();
//PRINTER_PDL.SYS._LED_Stauts_OFF();
//PRINTER_PDL.SYS._LED_Power_OFF();			
	
unsigned int g_ChargeLedcount=0;
unsigned int g_SavVol=0;

extern unsigned int g_BatDisCount;

extern unsigned int g_BeepFlag ;

unsigned short g_beep_count;
unsigned short g_beep_time;
extern unsigned short power_on_ALL_LED_Flag;

extern void  Delay1ms(unsigned short mdelay);

void SetChargeLedStatus(unsigned short mPowVol)
{
	g_ChargeLedcount++;
	if(g_SavVol > (mPowVol +80) )
	{
		g_SavVol = mPowVol;
	}
	else if(mPowVol > (g_SavVol +80) )
	{
		g_SavVol = mPowVol;
	}
	if(g_SavVol < BATTERY_POWER_30)
	{
		if(g_BeepFlag > 10000)
		{
			if(g_beep_time != 0)
			{
				g_beep_count++;
				if(g_beep_count < 100)
				{
					PRINTER_PDL.SYS._BEEP_EN();		
				}
				else if(g_beep_count < 1000)
				{
					PRINTER_PDL.SYS._BEEP_DIS();		
				}
				else
				{
					g_beep_count = 0;
					if(g_beep_time != 0)
					{
						g_beep_time--;
					}
				}
			}
		}
		else
		{
			g_BeepFlag++;
		}
	}
	else
	{
		g_beep_count = 0;
		g_beep_time = 10;
	}
	
	
	if(g_SavVol > BATTERY_POWER_00)
	{
		if(g_BatDisCount > 5000)
		{
			g_BatDisCount = 0xF0000000;
			PRINTER_PDL.SYS._Charge_LED1_OFF();
			PRINTER_PDL.SYS._Charge_LED2_OFF();
			PRINTER_PDL.SYS._Charge_LED3_OFF();		
			return;			
		}
		
	}
	
	if(g_SavVol > BATTERY_POWER_100)
	{//100%

		PRINTER_PDL.SYS._Charge_LED1_ON();
		PRINTER_PDL.SYS._Charge_LED2_ON();
		PRINTER_PDL.SYS._Charge_LED3_ON();
	}
	else if(g_SavVol > BATTERY_POWER_70)
	{//60%

		PRINTER_PDL.SYS._Charge_LED1_ON();
		PRINTER_PDL.SYS._Charge_LED2_ON();
		PRINTER_PDL.SYS._Charge_LED3_OFF();
	}		
	else if(g_SavVol > BATTERY_POWER_30)
	{//30%

		PRINTER_PDL.SYS._Charge_LED1_ON();
		PRINTER_PDL.SYS._Charge_LED2_OFF();
		PRINTER_PDL.SYS._Charge_LED3_OFF();
	}		
	else if(g_SavVol > BATTERY_POWER_00)
	{//闪烁

		if(g_ChargeLedcount > 300)
		{
			g_ChargeLedcount = 0;
			if(PRINTER_PDL.SYS._GET_Charge_LED1())
			{
				PRINTER_PDL.SYS._Charge_LED1_ON();
				PRINTER_PDL.SYS._Charge_LED2_OFF();
				PRINTER_PDL.SYS._Charge_LED3_OFF();
			}
			else
			{
				PRINTER_PDL.SYS._Charge_LED1_OFF();
				PRINTER_PDL.SYS._Charge_LED2_OFF();
				PRINTER_PDL.SYS._Charge_LED3_OFF();
			}
		}
	}		
	else
	{//自动关机
		PRINTER_PDL.SYS._Charge_LED1_OFF();
		PRINTER_PDL.SYS._Charge_LED2_OFF();
		PRINTER_PDL.SYS._Charge_LED3_OFF();
	}		
	
	
}

void LED_SetChargeStatus(unsigned char mleddat)
{

	if(mleddat&1)
	{
		PRINTER_PDL.SYS._Charge_LED3_ON();
	}
	else
	{
		PRINTER_PDL.SYS._Charge_LED3_OFF();
	}		
	if(mleddat&2)
	{
		PRINTER_PDL.SYS._Charge_LED2_ON();
	}
	else
	{
		PRINTER_PDL.SYS._Charge_LED2_OFF();
	}				
	if(mleddat&4)
	{
		PRINTER_PDL.SYS._Charge_LED1_ON();
	}
	else
	{
		PRINTER_PDL.SYS._Charge_LED1_OFF();
	}	
}


void LED_PowerON_Status(void)  //Modification for EMS vendor Test Code (Kajal: 08/12/2025)
{
		PRINTER_PDL.SYS._LED_Power_ON();
		PRINTER_PDL.SYS._Charge_LED1_ON();
		PRINTER_PDL.SYS._Charge_LED2_ON();
		PRINTER_PDL.SYS._Charge_LED3_ON();
		PRINTER_PDL.SYS._LED_BT_Link_ON();
		PRINTER_PDL.SYS._LED_Stauts_ON();
	  PRINTER_PDL.SYS._BEEP_EN();
	  Delay1ms(DELAY_IN_MS);
		PRINTER_PDL.SYS._BEEP_DIS();
	//	PRINTER_PDL.SYS._LED_Power_OFF();
		PRINTER_PDL.SYS._Charge_LED1_OFF();
		PRINTER_PDL.SYS._Charge_LED2_OFF();
		PRINTER_PDL.SYS._Charge_LED3_OFF();
		PRINTER_PDL.SYS._LED_BT_Link_OFF();
		PRINTER_PDL.SYS._LED_Stauts_OFF();
	
}
	