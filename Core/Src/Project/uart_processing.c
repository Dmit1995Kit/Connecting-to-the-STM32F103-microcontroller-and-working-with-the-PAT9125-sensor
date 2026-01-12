/*
 * uart_processing.c
 *
 *  Created on: Mar 6, 2025
 *      Author: Ivan
 */

#include "./Project/shared.h"
#include "./Project/uart_processing.h"
#include "./Project/i2cProc_PAT.h"
#include "main.h"
#include <stdlib.h>//abs
#include <string.h>//memset
#include <stdio.h>

//прерывания от АБ
volatile uint8_t uartRxABDone = 0;//сработало прерывание на прием от АБ
uint16_t uartRxSize_Done=0;
volatile uint8_t uartTxIRDone_AB = 0; //сработало прерывание на отправку в АБ

uint8_t* tmpBuf_test =0;

char enResetUART=1;//разрешить переинициализацию UART - данная переменная используется в обраб.ошибок uart2

short status_UART=0;//1=startRecieving 2=RxHalf 3=RxCplt //отладка
short status_UART_AB=0;//1-send 2=startRecieving 3=finishRecieving 4=TxCplt

//буфер приема от АБ
#define SIZEBUF_uart_rx_buf_AB 20 // 20
uint8_t uart_rx_buf_AB[SIZEBUF_uart_rx_buf_AB]={0,};

void uart_transmitAB(const uint8_t *pData, uint16_t Size);
char tr_busy=0;


void uart_Handler(void)
{

	if(uartRxABDone){
		uartRxABDone = 0;
		char isTransmit=0;

		if(uart_rx_buf_AB[0]=='G'){
			int tmpSize;
			uint8_t* tmpBuf=mtf02_getGPS_buffer(&tmpSize);
			tmpBuf_test = tmpBuf;
			isTransmit=1;
			uart_transmitAB(tmpBuf, tmpSize);
		}

		if(uart_rx_buf_AB[0]=='Y'){
			int tmpSize;
			uint8_t* tmpBuf=mtf02_getPat9125_buffer(&tmpSize);
			tmpBuf_test = tmpBuf;
			isTransmit=1;
			uart_transmitAB(tmpBuf, tmpSize);
		}

		if(uart_rx_buf_AB[0]=='R')
		{
			int tmpSize;
			uint8_t* tmpBuf=mtf02_getPat912_count_test_buffer(&tmpSize);
			tmpBuf_test = tmpBuf;
			isTransmit=1;
			uart_transmitAB(tmpBuf, tmpSize);
		}

		if(isTransmit==0){
			uart_startRecieving_AB();
		}
	}

	if(uartTxIRDone_AB){
		uartTxIRDone_AB = 0;
		uart_startRecieving_AB();
	}
}

void uart_transmitAB(const uint8_t *pData, uint16_t Size)
{
	if(pData && Size){

		if(tr_busy){
			tr_busy=5;//отладка
		}
		tr_busy=1;
		HAL_GPIO_WritePin(DP_DE_GPIO_Port, DP_DE_Pin, GPIO_PIN_SET);
		HAL_UART_Transmit_DMA(&huart3, pData, Size);

	}
}

void uart_startRecieving_AB(void)
{
	status_UART_AB=2;
	//memset(uart_rx_buf_AB,0,sizeof(uart_rx_buf_AB));
	__HAL_UART_CLEAR_OREFLAG(&huart3);//используется для сброса флага ошибки переполнения приёмного буфера UART, который обозначается как ORE (Overrun Error). Нужно сбросить флаг для продолжения приема данных.
	__HAL_UART_CLEAR_IDLEFLAG(&huart3);//используется для сброса флага IDLE (бездействия) в структуре управления UART (huart1). Этот флаг IDLE часто используется для определения окончания передачи данных. Когда флаг IDLE устанавливается, это может означать, что передача данных завершена.
	HAL_UARTEx_ReceiveToIdle_DMA(&huart3, (uint8_t*)uart_rx_buf_AB, SIZEBUF_uart_rx_buf_AB);
	//HAL_UART_Receive_DMA(&huart3, (uint8_t*)uart_rx_buf_AB, 4);
}

void HAL_UART_TxCpltCallback(UART_HandleTypeDef *huart) //Callback от UART TX (прерывание на отправку в АБ)
{
	if(huart == &huart3){//AB
		HAL_GPIO_WritePin(DP_DE_GPIO_Port, DP_DE_Pin, GPIO_PIN_RESET);
		//	volatile long dist обнулить после отправки
		status_UART=4;//1-send 2=startRecieving 3=finishRecieving 4=TxCplt
		uartTxIRDone_AB=1;
		tr_busy=0;
	}
}

//Callback на получение данных от АБ
void HAL_UARTEx_RxEventCallback(UART_HandleTypeDef *huart, uint16_t Size)
{
	if(huart == &huart3)//AB
	{
		HAL_UART_DMAStop(huart);
		uartRxABDone=1;
		uartRxSize_Done=Size;
		status_UART_AB=3;//1-send 2=startRecieving 3=finishRecieving 4=TxCplt
	}
}
void HAL_UART_ErrorCallback(UART_HandleTypeDef *huart)
{
	if (huart->Instance == USART3) { //AB
		//	uint32_t codeErr=HAL_UART_GetError(&huart3);//HAL_UART_ERROR_DMA
		/* Сброс ошибок и восстановление работы */
		HAL_UART_DeInit(huart);
		HAL_UART_Init(huart);
		uartRxABDone = 0;
		uartTxIRDone_AB = 0;
		tr_busy=0;
		memset(uart_rx_buf_AB,0,SIZEBUF_uart_rx_buf_AB);//внес очистку буфера 10.06.24
		HAL_GPIO_WritePin(DP_DE_GPIO_Port, DP_DE_Pin, GPIO_PIN_RESET);
		uart_startRecieving_AB();
		//		txBusy=0;
	}
}

