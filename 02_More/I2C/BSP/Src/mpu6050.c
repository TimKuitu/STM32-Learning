/**
 * @file    mpu6050.c
 * @brief   MPU6050 六轴传感器 HAL I2C 驱动实现
 */
#include "mpu6050.h"

typedef struct
{
    uint8_t reg;
    uint8_t val;
} MPU6050_RegInit_t;

static HAL_StatusTypeDef MPU6050_WriteReg(MPU6050_Handle_t* dev, uint8_t reg, uint8_t val) {
    return HAL_I2C_Mem_Write(dev->hi2c,
                             dev->dev_addr,
                             reg,
                             I2C_MEMADD_SIZE_8BIT,
                             &val,
                             1U,
                             MPU6050_I2C_TIMEOUT_MS);
}

static inline int16_t MPU6050_Be16(const uint8_t* buf) {
    return (int16_t)(((uint16_t)buf[0] << 8) | (uint16_t)buf[1]);
}

HAL_StatusTypeDef MPU6050_ReadWhoAmI(MPU6050_Handle_t* dev, uint8_t* who_am_i) {
    if ((dev == NULL) || (dev->hi2c == NULL) || (who_am_i == NULL)) {
        return HAL_ERROR;
    }

    if (dev->dev_addr == 0U) {
        if (HAL_I2C_IsDeviceReady(dev->hi2c, MPU6050_ADDR_AD0_LOW, 2U, 50U) == HAL_OK) {
            dev->dev_addr = MPU6050_ADDR_AD0_LOW;
        } else if (HAL_I2C_IsDeviceReady(dev->hi2c, MPU6050_ADDR_AD0_HIGH, 2U, 50U) == HAL_OK) {
            dev->dev_addr = MPU6050_ADDR_AD0_HIGH;
        } else {
            return HAL_ERROR;
        }
    }

    uint8_t id = 0U;
    HAL_StatusTypeDef status = HAL_I2C_Mem_Read(dev->hi2c,
                                                dev->dev_addr,
                                                MPU6050_REG_WHO_AM_I,
                                                I2C_MEMADD_SIZE_8BIT,
                                                &id,
                                                1U,
                                                MPU6050_I2C_TIMEOUT_MS);
    if (status == HAL_OK) {
        dev->who_am_i = id;
        *who_am_i = id;
    }

    return status;
}

HAL_StatusTypeDef MPU6050_Init(MPU6050_Handle_t* dev, I2C_HandleTypeDef* hi2c) {
    if ((dev == NULL) || (hi2c == NULL)) {
        return HAL_ERROR;
    }

    dev->hi2c = hi2c;
    dev->dev_addr = 0U;
    dev->who_am_i = 0U;
    dev->initialized = 0U;

    uint8_t who = 0U;
    HAL_StatusTypeDef status = MPU6050_ReadWhoAmI(dev, &who);
    if (status != HAL_OK) {
        return status;
    }

    /* 过滤总线悬空导致的无效读数，兼容原厂 0x68 及常见兼容型号 */
    if ((who == 0x00U) || (who == 0xFFU)) {
        return HAL_ERROR;
    }

    status = MPU6050_WriteReg(dev, MPU6050_REG_PWR_MGMT_1, 0x80U);
    if (status != HAL_OK) {
        return status;
    }
    HAL_Delay(100U);

    status = MPU6050_WriteReg(dev, MPU6050_REG_PWR_MGMT_1, 0x01U);
    if (status != HAL_OK) {
        return status;
    }
    HAL_Delay(10U);

    static const MPU6050_RegInit_t init_seq[] = {
            {MPU6050_REG_PWR_MGMT_2, 0x00U},  /* 使能全部 6 轴输出 */
            {MPU6050_REG_SMPLRT_DIV, 0x09U},  /* 采样率 1kHz / (1 + 9) = 100Hz */
            {MPU6050_REG_CONFIG, 0x03U},      /* DLPF 带宽 ~44Hz/42Hz */
            {MPU6050_REG_GYRO_CONFIG, 0x00U}, /* 陀螺仪量程 ±250 dps */
            {MPU6050_REG_ACCEL_CONFIG, 0x00U} /* 加速度计量程 ±2g */
    };

    for (size_t i = 0U; i < (sizeof(init_seq) / sizeof(init_seq[0])); ++i) {
        status = MPU6050_WriteReg(dev, init_seq[i].reg, init_seq[i].val);
        if (status != HAL_OK) {
            return status;
        }
    }

    dev->initialized = 1U;
    return HAL_OK;
}

HAL_StatusTypeDef MPU6050_ReadRaw(MPU6050_Handle_t* dev, MPU6050_RawData_t* data) {
    if ((dev == NULL) || (dev->hi2c == NULL) || (dev->initialized == 0U) || (data == NULL)) {
        return HAL_ERROR;
    }

    uint8_t buf[14] = {0};
    HAL_StatusTypeDef status = HAL_I2C_Mem_Read(dev->hi2c,
                                                dev->dev_addr,
                                                MPU6050_REG_ACCEL_XOUT_H,
                                                I2C_MEMADD_SIZE_8BIT,
                                                buf,
                                                sizeof(buf),
                                                MPU6050_I2C_TIMEOUT_MS);
    if (status != HAL_OK) {
        return status;
    }

    data->ax = MPU6050_Be16(&buf[0]);
    data->ay = MPU6050_Be16(&buf[2]);
    data->az = MPU6050_Be16(&buf[4]);
    data->temp_raw = MPU6050_Be16(&buf[6]);
    data->gx = MPU6050_Be16(&buf[8]);
    data->gy = MPU6050_Be16(&buf[10]);
    data->gz = MPU6050_Be16(&buf[12]);

    return HAL_OK;
}

int16_t MPU6050_TempToDeciC(int16_t temp_raw) {
    /* 温度公式: T(°C) = temp_raw / 340 + 36.53，返回值单位 0.1°C */
    return (int16_t)(((int32_t)temp_raw * 10) / 340 + 365);
}
