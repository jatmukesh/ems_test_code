#ifndef RECEIVEBUFFERPRO_H
#define RECEIVEBUFFERPRO_H
#include "PrinterParType.h"

#include "flash.h"

//***********************************************This define added for vendor test code purpose***************************************
#if 1  //EMS Vendor code changes
#define TestingPurpose_TEST_TP1TP2_At_PowerON  //Modified (Kajal: 05/12/2025)
#define TestCode_Vendor_BT_OFF                 //Modified (Kajal: 06/12/2025)
#define POWER_ON_LED_Test                      //Modified (Kajal: 08/12/2025)
#endif

#if 0 //Activate this when above loop deactivate
#define Actual_Code
#endif 
//------------------------------------------------------------------------------------------------------------------------------------
unsigned short CalStbTime(void);

unsigned short BT_ReceiveDumpNBytes (unsigned char *dataBuffer,unsigned short len) ;

//void USART1_IRQHandler(void);
//void USART2_IRQHandler(void);
void EXTI0_IRQHandler(void);
//unsigned char PrinterCore(void);
unsigned short PUSB_Dump_ReceiveNBytes (unsigned char *dataBuffer,unsigned short len) ;
unsigned short SaveDataToFlash(void);
unsigned char PrinterCore_RAM(void);
unsigned char PrinterCore_Flash(void);
void PARALLEL_DUMP_ReceiveNBytes (void) ;
#endif
