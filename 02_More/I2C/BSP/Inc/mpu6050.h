/**
 * @file    mpu6050.h
 * @brief   MPU6050 六轴传感器 HAL I2C 驱动头文件
 */
#ifndef __MPU6050_H__
#define __MPU6050_H__

#ifdef __cplusplus
extern "C" {
#endif

#include "main.h"

/* HAL I2C 7位地址需左移 1 位 */
#define MPU6050_ADDR_AD0_LOW     ((uint16_t)(0x68U << 1))
#define MPU6050_ADDR_AD0_HIGH    ((uint16_t)(0x69U << 1))
#define MPU6050_WHO_AM_I_EXPECTED ((uint8_t)0x68U)

/* MPU6050 常用寄存器地址 */
#define MPU6050_REG_SMPLRT_DIV   ((uint8_t)0x19U)
#define MPU6050_REG_CONFIG       ((uint8_t)0x1AU)
#define MPU6050_REG_GYRO_CONFIG  ((uint8_t)0x1BU)
#define MPU6050_REG_ACCEL_CONFIG ((uint8_t)0x1CU)
#define MPU6050_REG_ACCEL_XOUT_H ((uint8_t)0x3BU)
#define MPU6050_REG_PWR_MGMT_1   ((uint8_t)0x6BU)
#define MPU6050_REG_PWR_MGMT_2   ((uint8_t)0x6CU)
#define MPU6050_REG_WHO_AM_I     ((uint8_t)0x75U)

#define MPU6050_I2C_TIMEOUT_MS   (100U)

typedef struct {
    I2C_HandleTypeDef *hi2c;
    uint16_t dev_addr;
    uint8_t who_am_i;
    uint8_t initialized;
} MPU6050_Handle_t;

typedef struct {
    int16_t ax;
    int16_t ay;
    int16_t az;
    int16_t temp_raw;
    int16_t gx;
    int16_t gy;
    int16_t gz;
} MPU6050_RawData_t;

HAL_StatusTypeDef MPU6050_ReadWhoAmI(MPU6050_Handle_t *dev, uint8_t *who_am_i);
HAL_StatusTypeDef MPU6050_Init(MPU6050_Handle_t *dev, I2C_HandleTypeDef *hi2c);
HAL_StatusTypeDef MPU6050_ReadRaw(MPU6050_Handle_t *dev, MPU6050_RawData_t *data);
int16_t MPU6050_TempToDeciC(int16_t temp_raw);

#ifdef __cplusplus
}
#endif

#endif /* __MPU6050_H__ */
