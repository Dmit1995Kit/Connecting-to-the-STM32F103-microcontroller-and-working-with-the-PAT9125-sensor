/*
 * proj_main.c
 *
 *  Created on: Mar 6, 2025
 *      Author: Ivan
 */
#include "./Project/shared.h"
#include "./Project/proj_main.h"
#include "./Project/i2cProc_PAT.h"
#include "./Project/uart_processing.h"

extern volatile uint8_t motion_flag; //сработтало прерывание на ножку motion

void proj_main()
{
	//volatile const char *ch = ";V-F-BIN;ver: "VER_PROG(VER_a,VER_b,VER_c)";CHIP_ID="STM_CHAR_ID(S_H_I_P_ID)";MODULE_ID="STM_CHAR_ID(M_O_D_U_L_E_ID)";";(void)ch;//0x8008b00
	volatile const char *ch = ";V-F-BIN;ver: "VER_PROG(VER_a,VER_b,VER_c);(void)ch;//0x8008b00

	HAL_Delay(1);//чтобы HAL_GetTick() не выдавал ноль

	PAT9125_Init();
	uart_startRecieving_AB();

		while (1){

			 uart_Handler();
			 ProcessMotionData();
		}//while (1)
}

