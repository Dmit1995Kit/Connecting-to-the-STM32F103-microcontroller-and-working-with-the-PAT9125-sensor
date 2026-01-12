/*
 * i2cProc_PAT.c
 *
 *  Created on: Mar 6, 2025
 *      Author: Ivan
 */

#include "./Project/shared.h"
#include "./Project/i2cProc_PAT.h"
#include "./Project/uart_processing.h"
#include "./Project/proj_main.h"
#include "main.h"
#include <stdlib.h>//abs
#include <string.h>//memset
#include <stdio.h>
#include <math.h>
#include <stdbool.h>
#include <stdint.h>

//Отладка
char message_test_1[] ="PAT9125 not detected!\n";
char message_test_2[] ="PAT9125 initialized!\n";
// E N D

// ЧАСТОТА РАБОТЫ I2C 100 KHz

#define PAT9125_I2C_ADDR  (0x79<<1)  // Адрес датчика (если ID_SEL = NC) (0x79<<1)  (0x73 << 1)
#define REG_PRODUCT_ID    0x00  // Регистр идентификатора продукта
#define REG_MOTION_BURST  0x02  // Регистр для чтения движения Режим BURST чтения
#define REG_DELTA_X_LO    0x03 // 8-битный формат
#define REG_DELTA_Y_LO    0x04 // 8-битный формат
#define REG_DELTA_XY_HI   0x12 // 12-битный формат
#define REG_X_CPI         0x0D // регистр CPI по X
#define REG_Y_CPI         0x0E // регистр CPI по Y
#define NOISE_THRESHOLD_CM  0.01f  // Фильтр шума (1 мм)


#define CPI 700.0f  // Разрешение датчика (Counts Per Inch) 720
#define INCH_TO_MM 25.4f // 1 дюйм = 25.4 мм
#define INCH_TO_CM 2.54f // 1 дюйм = 2.54 см

#define USE_12BIT_FORMAT  // Раскомментируй для 12-битного формата

int32_t total_x = 0; // отсчеты по х
int32_t total_y = 0; // отсчеты по y
int32_t motion_flag =0;

static uint16_t delta_x_lo =0;
static uint16_t delta_y_lo =0;
static uint16_t delta_xy_hi =0;

int16_t dx = 0, dy = 0;

float delta_x_cm = 0.0f; //Данные по x в см
float delta_y_cm = 0.0f; //Данные по y в см

float flow_vel_x_cop_ab = 0.0f;//Данные по x в мм
float flow_vel_y_cop_ab = 0.0f;//Данные по y в мм

float beta_rad = 0.0f; //Угловая скорость в радианах

// Глобальные переменные
static float total_distance_cm = 0.0f; // Общий пройденный путь
static int32_t last_delta_x = 0, last_delta_y = 0; // Храним предыдущие отсчёты

float total_path_m_cop = 0.0f;
long total_path_m_cop_long =0;

long position_x_m_cop_long = 0;
long position_y_m_cop_long = 0;

//буфер для данных GPS -- Для запуска в CartScan
#define SIZEBUF_uart_buf_gps 55
unsigned char uart_buf_gps[SIZEBUF_uart_buf_gps]={0,};
int size_uart_rx_buf_gps=0;

//буфер для данных PAT9125 -- Для запуска в CartScan
#define SIZEBUF_uart_rx_buf_pat9125 64 //128 16
unsigned char uart_rx_buf_pat9125[SIZEBUF_uart_rx_buf_pat9125]={0,};
int size_uart_rx_buf_pat9125=0;

// ответ на команду P и R -- Для запуска в CartScan
#define SIZEBUF_uart_rx_buf_count_test_pat9125 64
unsigned char uart_rx_buf_count_test_pat9125[SIZEBUF_uart_rx_buf_count_test_pat9125]={0,};
int size_uart_rx_buf_pat9125_count_test=0;
// E N D

#define I2C_RX_BUFFER_SIZE 16// 5 основной буфер для данных  Нужно 5 байт: [MOTION, Delta_X_LO, Delta_Y_LO, SQUAL, Delta_XY_HI]
uint8_t i2c_rx_buffer[I2C_RX_BUFFER_SIZE]={0,};

uint8_t PAT9125_ReadReg(uint8_t reg) {
	uint8_t data = 0;// от функции PAT9125_ReadReg
    HAL_I2C_Master_Transmit(&hi2c1, PAT9125_I2C_ADDR, &reg, 1, HAL_MAX_DELAY);
    HAL_I2C_Master_Receive(&hi2c1, PAT9125_I2C_ADDR, &data, 1, HAL_MAX_DELAY);
    return data;
}
void PAT9125_WriteReg(uint8_t reg, uint8_t value) {
    uint8_t data[2] = {reg, value};
    HAL_I2C_Master_Transmit(&hi2c1, PAT9125_I2C_ADDR, data, 2, HAL_MAX_DELAY);
}
void PAT9125_ReadMotion(int16_t *delta_x, int16_t *delta_y) {

	uint8_t reg = REG_MOTION_BURST;
	// Отправляем команду BURST READ
	if (HAL_I2C_Master_Transmit(&hi2c1, PAT9125_I2C_ADDR, &reg, 1, HAL_MAX_DELAY) != HAL_OK) {
		printf("Ошибка передачи I2C!\n");
		return;
	}
	// Читаем сразу 5 байт данных (MOTION, Delta_X_LO, Delta_Y_LO, SQUAL, Delta_XY_HI)
	if (HAL_I2C_Master_Receive(&hi2c1, PAT9125_I2C_ADDR, i2c_rx_buffer, I2C_RX_BUFFER_SIZE, HAL_MAX_DELAY) != HAL_OK) {
		printf("Ошибка приёма I2C!\n");
		return;
	}
	delta_x_lo = i2c_rx_buffer[1];  // Delta_X (младший байт)
	delta_y_lo = i2c_rx_buffer[2];  // Delta_Y (младший байт)
	delta_xy_hi = i2c_rx_buffer[4]; // Delta_XY_Hi (старшие 4 бита X и Y)

#ifdef USE_12BIT_FORMAT // Если используем 12-битный формат
	delta_xy_hi = PAT9125_ReadReg(REG_DELTA_XY_HI);
	// Формируем 12-битные значения
	*delta_x = (int16_t)(((delta_xy_hi & 0xF0) << 4) | delta_x_lo);
	*delta_y = (int16_t)(((delta_xy_hi & 0x0F) << 8) | delta_y_lo);

	// Расширяем знаковый бит для 12-битного числа (если отрицательное)
	if (*delta_x & 0x0800) *delta_x |= 0xF000;
	if (*delta_y & 0x0800) *delta_y |= 0xF000;
#else
	// 8-битный формат (если нужно)
	*delta_x = (int8_t)delta_x_lo;
	*delta_y = (int8_t)delta_y_lo;
#endif

	total_x += *delta_x;
	total_y += *delta_y;

	UpdateTotalDistance(total_x,total_y);

}
void PAT9125_Init() {
    uint8_t product_id = PAT9125_ReadReg(REG_PRODUCT_ID);
    if (product_id != 0x31) {  // Ожидаемый ID датчика
    	printf("%s", message_test_1);
    } else {
    	/*
    	 * Значение 0x7F (127) ≈ 500 CPI (базовое значение).
           Значение 0xBC (188) ≈ 1000 CPI.
           Значение 0xDE (222) ≈ 1500 CPI.
           Значение 0xFF (255) ≈ 2000 CPI (максимальное).*/

    	PAT9125_SetCPI(0xBC);// Установлено 1000 CPI
    	printf("%s", message_test_2);
    }
}
//Данный метод устанавливает заданный CPI в регистры X[0x0D] и Y[0x0E]
void PAT9125_SetCPI(uint16_t cpi_value){

	uint8_t data[2];
	// Устанавливаем X-CPI
	data[0] = REG_X_CPI;
	data[1] = cpi_value;
	HAL_I2C_Master_Transmit(&hi2c1, PAT9125_I2C_ADDR, data, 2, HAL_MAX_DELAY);

	// Устанавливаем Y-CPI
	data[0] = REG_Y_CPI;
	HAL_I2C_Master_Transmit(&hi2c1, PAT9125_I2C_ADDR, data, 2, HAL_MAX_DELAY);
}
// E N D

void ProcessMotionData(void) {
	HAL_Delay(1);//чтобы HAL_GetTick() не выдавал ноль
	uint32_t ms = HAL_GetTick();

	PAT9125_ReadMotion(&dx, &dy);

  /** Данные после выполнения метода PAT9125_ReadMotion
   *   total_x - Отсчеты по x
   *   total_y - Отсчеты по y
   *   delta_x_cm - данные по x в см
   *   delta_x_cm - данные по y в см
   *   total_distance_cm - общий пройденный путь в см
   */

	//-------------В данном куске кода работа предназначена для CartScan---------------
	float time_sec = ms/1000.0f;//перевод в секунды

	flow_vel_x_cop_ab = delta_x_cm * 10.0f;
	flow_vel_y_cop_ab = delta_y_cm * 10.0f;

	position_x_m_cop_long =  (long)roundf(flow_vel_x_cop_ab);
	position_y_m_cop_long =  (long)roundf(flow_vel_y_cop_ab);

	total_path_m_cop = total_distance_cm*10.0f;
	total_path_m_cop_long = (long)roundf(total_path_m_cop);

	beta_rad = calculateBetaRadians(delta_x_cm, delta_y_cm)*10.0f;//получение угла в радианах

	size_uart_rx_buf_pat9125 = sprintf((char*)&uart_rx_buf_pat9125[0], "%ld %ld %.6f %ld %.3f %d %d>",
			position_x_m_cop_long, position_y_m_cop_long, beta_rad, total_path_m_cop_long, time_sec, 1,0);

	size_uart_rx_buf_gps = sprintf((char*)&uart_buf_gps[0], "%.6f %.6f %02d:%02d:%02d.%03d %02d %d %.2f %.2f>",
			50.123456,37.123456,16,11,33,128,10,2,134.2,34.6);

	//здесь идет ответ на команду R и P
	size_uart_rx_buf_pat9125_count_test = sprintf((char*)&uart_rx_buf_count_test_pat9125[0], "%d %d %d %d %d %d %d>",
			476,653,450,0,200,1,1);
	//------------------- E N D ------------------------------------------------------
}

// Функция обновления пройденного пути с учетом направления
void UpdateTotalDistance(int32_t delta_x, int32_t delta_y) {

	// Переводим X и Y в см
	delta_x_cm =  convert_to_cm(delta_x, CPI);
	delta_y_cm =  convert_to_cm(delta_y, CPI);

	// Фильтруем шум (игнорируем слишком маленькие изменения)
	if (fabsf(delta_x_cm) < NOISE_THRESHOLD_CM) delta_x_cm = 0;
	if (fabsf(delta_y_cm) < NOISE_THRESHOLD_CM) delta_y_cm = 0;

	// Проверяем, изменились ли данные
	bool is_moving = (delta_x != last_delta_x || delta_y != last_delta_y);

	// Вычисляем пройденный путь (Только если датчик двигается)
	if (is_moving) {
		float delta_distance = sqrtf(delta_x_cm * delta_x_cm + delta_y_cm * delta_y_cm);
		total_distance_cm += delta_distance/720.0f;// /720.0f !!!лютый костыль...(делю на значение 720.0f потому что total_distance_cm выдает большое значение)
	}

	last_delta_x = delta_x;
	last_delta_y = delta_y;
}

// Конвертация "отсчетов" датчика в см
float convert_to_cm(int32_t delta, float cpi) {
    return (float)delta * INCH_TO_CM / cpi;
}

/*
 * - atan2-математическая функция, которая вычисляет арктангенс двух аргументов и возвращает
 * угол в радианах. Она часто используется для нахождения угла между вектором и осью X.
 */
float calculateBetaRadians(float flow_vel_x, float flow_vel_y)
{
	return atan2(flow_vel_y, flow_vel_x); // Угол в радианах
}

void EXTI0_IRQHandler(void) {
    if (__HAL_GPIO_EXTI_GET_IT(GPIO_PIN_8) != RESET) {
        motion_flag = 1;  // Сначала установить флаг движения
        __HAL_GPIO_EXTI_CLEAR_IT(GPIO_PIN_8);  // Затем сбросить флаг прерывания
    }
}

uint8_t* mtf02_getPat9125_buffer(int* ret_buff_size)
{
	if(ret_buff_size){*ret_buff_size=size_uart_rx_buf_pat9125;}
	return uart_rx_buf_pat9125;//в данный буфер мне необходимо занести значения
}

uint8_t* mtf02_getGPS_buffer(int* ret_buff_size)
{
	if(ret_buff_size){*ret_buff_size=size_uart_rx_buf_gps;}
	return uart_buf_gps;//в данный буфер мне необходимо занести значения
}

uint8_t* mtf02_getPat912_count_test_buffer(int* ret_buff_size)
{
	if(ret_buff_size){*ret_buff_size=size_uart_rx_buf_pat9125_count_test;}
	return uart_rx_buf_count_test_pat9125;//в данный буфер мне необходимо занести значения
}

//void HAL_I2C_ErrorCallback(I2C_HandleTypeDef *hi2c)//– вызывается при ошибке.
//{
//	error_dma_1 =1;
//	uint32_t error = HAL_I2C_GetError(hi2c);
//
//	if (error & HAL_I2C_ERROR_BERR) {
//		printf("I2C: Ошибка шины (Bus Error)\n");
//		error_dma_2 =1;
//	}
//	if (error & HAL_I2C_ERROR_ARLO) {
//		printf("I2C: Потеря арбитража (Arbitration Lost)\n");
//		error_dma_3 =1;
//	}
//	if (error & HAL_I2C_ERROR_AF) {
//		printf("I2C: Устройство не отвечает (Acknowledge Failure)\n");
//		error_dma_4 =1;
//	}
//	if (error & HAL_I2C_ERROR_OVR) {
//		printf("I2C: Переполнение (Overrun/Underrun)\n");
//		error_dma_5 =1;
//	}
//	if (error & HAL_I2C_ERROR_DMA) {
//		printf("I2C: Ошибка DMA\n");
//		error_dma_6 =1;
//	}
//	if (error & HAL_I2C_ERROR_TIMEOUT) {
//		printf("I2C: Таймаут\n");
//		error_dma_7 =1;
//	}
//	if (error & HAL_I2C_ERROR_SIZE) {
//		printf("I2C: Ошибка размера передачи\n");
//		error_dma_8 =1;
//	}
//	if (error & HAL_I2C_ERROR_DMA_PARAM) {
//		printf("I2C: Ошибка параметров DMA\n");
//		error_dma_9 =1;
//	}
//}

//void I2C_Scan() {//-- показал 0x78 //отладка
//    printf("Scanning I2C bus...\n");
//    for ( addr = 0x08; addr < 0x78; addr++) {
//        if (HAL_I2C_IsDeviceReady(&hi2c1, addr << 1, 1, 100) == HAL_OK) {
//            printf("Found device at 0x%02X\n", addr);
//        }
//    }
//    printf("Scan complete.\n");
//}

//void HAL_I2C_ErrorCallback(I2C_HandleTypeDef *hi2c) {
//    if (hi2c == &hi2c1) {  // Проверяем, что ошибка от I2C1
//        printf("I2C Error: 0x%02lX\n", hi2c->ErrorCode);
//
//        if (hi2c->ErrorCode & HAL_I2C_ERROR_BERR) {
//            printf("Bus Error! Перезапуск I2C...\n");
//            i2cRx_PAT_DMA_Done = 0;
//            motion_flag = 0;
//            HAL_I2C_DeInit(&hi2c1);
//            HAL_I2C_Init(&hi2c1);
//        }
//        if (hi2c->ErrorCode & HAL_I2C_ERROR_ARLO) {
//            printf("Arbitration Lost! Повторная передача...\n");
//            // Можно добавить логику повторного запроса
//        }
//        if (hi2c->ErrorCode & HAL_I2C_ERROR_AF) {
//            printf("Acknowledge Failure! Возможно, устройство не отвечает...\n");
//            i2cRx_PAT_DMA_Done = 0;
//            motion_flag = 0;
//            // Можно попробовать заново инициализировать устройство
//        }
//        if (hi2c->ErrorCode & HAL_I2C_ERROR_OVR) {
//            printf("Overrun/Underrun! Ошибка буфера данных...\n");
//            i2cRx_PAT_DMA_Done = 0;
//            motion_flag = 0;
//        }
//        if (hi2c->ErrorCode & HAL_I2C_ERROR_DMA) {
//            printf("DMA Error! Перезапуск DMA...\n");
//            i2cRx_PAT_DMA_Done = 0;
//            motion_flag = 0;
//            HAL_DMA_Abort(hi2c->hdmarx);
//            HAL_DMA_Abort(hi2c->hdmatx);
//        }
//
//        // Сбрасываем код ошибки
//        __HAL_I2C_CLEAR_FLAG(hi2c, I2C_FLAG_AF);
//        hi2c->ErrorCode = HAL_I2C_ERROR_NONE;
//    }
//}
