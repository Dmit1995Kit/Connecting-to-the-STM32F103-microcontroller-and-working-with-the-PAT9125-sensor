	/*
 * i2cProc_PAT.h
 *
 *  Created on: Mar 6, 2025
 *      Author: Ivan
 */

#ifndef INC_PROJECT_I2CPROC_PAT_H_
#define INC_PROJECT_I2CPROC_PAT_H_


void i2c_Handler_PAT(void);//эту функцию нужно вызывать постоянно
void i2c_startRecieving_PAT(void);
void I2C_Scan(void);

void ProcessMotionData(void);
uint8_t PAT9125_ReadReg(uint8_t reg);
void PAT9125_WriteReg(uint8_t reg, uint8_t value);
void PAT9125_ReadMotion(int16_t *delta_x, int16_t *delta_y);
void PAT9125_Init();
float convert_to_cm(int32_t delta, float cpi);// Функция перевода отсчётов в мм
float round_to_decimal(float value, int decimals);
void UpdateTotalDistance(int32_t delta_x, int32_t delta_y);// Функция обновления пройденного пути с учетом направления
void CalculateSpeed(float delta_x_cm, float delta_y_cm, uint32_t ms);//функция расчета линейной скорости по Х и У
uint8_t* mtf02_getGPS_buffer(int* ret_buff_size);
uint8_t* mtf02_getPat9125_buffer(int* ret_buff_size);
uint8_t* mtf02_getPat912_count_test_buffer(int* ret_buff_size);
float calculateBetaRadians(float flow_vel_x, float flow_vel_y);
void PAT9125_SetCPI(uint16_t cpi_value);
#endif /* INC_PROJECT_I2CPROC_PAT_H_ */
