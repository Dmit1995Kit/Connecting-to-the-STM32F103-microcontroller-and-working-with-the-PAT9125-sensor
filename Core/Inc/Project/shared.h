/*
 * shared.h
 *
 *  Created on: 29 окт. 2020 г.
 *      Author: SVS
 *      файл вставляемый в остальные модули для общих функций, дефайнов и т.д.
 */

#ifndef INC_PROJECT_SHARED_H_
#define INC_PROJECT_SHARED_H_

#include "../_type_STM.h"

#define PP_HTONS_FROM_ESP32(x) ((uint16_t)((((x) & (uint16_t)0x00ffU) << 8) | (((x) & (uint16_t)0xff00U) >> 8)))//меняем местами байты, взято из ESP32

//версия программы VER_a.VER_b.VER_c
#define VER_a	1 //
#define VER_b	0 //
#define VER_c	0 //
//#define VER_PROG "1.0.11"//версия программы
#define TOCHAR__(VAL__) #VAL__ //http://we.easyelectronics.ru/blog/Soft/701.html     ##
#define VER_PROG(V_A, V_B, V_C) TOCHAR__(V_A)"."TOCHAR__(V_B)"."TOCHAR__(V_C)
#define STM_CHAR_ID(V_ID) TOCHAR__(V_ID)

//#define VER_PROG #VER_a"."#VER_b"."#VER_c   //версия программы
//E N D версия программы VER_a.VER_b.VER_c

#ifdef S_T_M_32F0XX
#include "stm32f0xx_hal.h"
#endif
#ifdef S_T_M_32L0XX
#include "stm32l0xx_hal.h"
#endif
#ifdef S_T_M_32F4XX
#include "stm32f4xx_hal.h"
#endif
#ifdef S_T_M_32L4XX
#include "stm32l4xx_hal.h"
#endif
#ifdef S_T_M_32F04X
#include "stm32f0xx_hal.h"
#endif
#ifdef S_T_M_32F1XX
#include "stm32f1xx_hal.h"
#endif

#include "externedVariables.h"

//https://stackoverflow.com/questions/3437404/min-and-max-in-c
#define MAX(a,b)             \
({                           \
    __typeof__ (a) _a = (a); \
    __typeof__ (b) _b = (b); \
    _a > _b ? _a : _b;       \
})

#define MIN(a,b)             \
({                           \
    __typeof__ (a) _a = (a); \
    __typeof__ (b) _b = (b); \
    _a < _b ? _a : _b;       \
})

//#define DP_NONE	0
//#define DP_DPI	1//1=dpi
//#define DP_DP32	2//2=DP32
//#define DP_ENC	3//3=Encoder
//
//typedef struct {
//	uint8_t isGPS; //0 отсутствует 1 есть
//	uint8_t isRTK_GPS;// 1-одиночный режим,без использования дифф.коррекции 4-режим дифференциальной коррекции 5-режим дифференциальной коррекции с плавающим решением
//	uint8_t type_DP; //-1 отсутствует 1=dpi 2=DP32 3=Encoder
//	uint8_t typeDP_fromAB;//-1 отсутствует 1=dpi 2=DP32 3=Encoder, если установлено что dpi, а он не отвечает, то в type_DP будет -1 но будет продолжать попытки установить с ним связь
//} Parameters;
//
//void setDefaultParams();
//
//
//
//extern Parameters gParams;


#endif /* INC_PROJECT_SHARED_H_ */
