
#ifndef __MPU6500_H
#define __MPU6500_H

#include "main.h"
#include <stdint.h>

/* MPU6500 I2C 地址 */
#define MPU6500_ADDR (0x68 << 1)

/* MPU6500 寄存器 */
#define MPU6500_REG_SMPLRT_DIV 0x19
#define MPU6500_REG_CONFIG 0x1A
#define MPU6500_REG_GYRO_CONFIG 0x1B
#define MPU6500_REG_ACCEL_CONFIG 0x1C
#define MPU6500_REG_ACCEL_XOUT_H 0x3B
#define MPU6500_REG_GYRO_XOUT_H 0x43
#define MPU6500_REG_PWR_MGMT_1 0x6B
#define MPU6500_REG_WHO_AM_I 0x75

/* 函数声明 */
HAL_StatusTypeDef MPU6500_Check(I2C_HandleTypeDef* hi2c, uint8_t* who_am_i);

HAL_StatusTypeDef MPU6500_Init(I2C_HandleTypeDef* hi2c);

/* 数据结构 */

typedef struct
{
    int16_t Accel_X;
    int16_t Accel_Y;
    int16_t Accel_Z;

    int16_t Temperature;

    int16_t Gyro_X;
    int16_t Gyro_Y;
    int16_t Gyro_Z;

    float Accel_X_g;
    float Accel_Y_g;
    float Accel_Z_g;

    float Gyro_X_dps;
    float Gyro_Y_dps;
    float Gyro_Z_dps;

    float Temperature_C;

    /* Accelerometer offsets in raw LSB; zero before calibration. */
    float Accel_Bias_X;
    float Accel_Bias_Y;
    float Accel_Bias_Z;

    float Gyro_Bias_X;
    float Gyro_Bias_Y;
    float Gyro_Bias_Z;

} MPU6500_Data_t;

HAL_StatusTypeDef MPU6500_ReadRaw(I2C_HandleTypeDef* hi2c, MPU6500_Data_t* data);

void MPU6500_ConvertData(MPU6500_Data_t* data);

HAL_StatusTypeDef MPU6500_CalibrateGyro(I2C_HandleTypeDef* hi2c, MPU6500_Data_t* data, uint16_t samples);

/* Known level pose ONLY: X=0g, Y=0g, Z=+1g. Offsets, not scale calibration. */
HAL_StatusTypeDef MPU6500_CalibrateAccelLevel(I2C_HandleTypeDef* hi2c, MPU6500_Data_t* data, uint16_t samples);

#endif
