
#include "mpu6500.h"
#include <math.h>

#define MPU6500_ID 0x70

/*
 * 写入 MPU6500 单个寄存器
 */
static HAL_StatusTypeDef MPU6500_WriteReg(
        I2C_HandleTypeDef* hi2c,
        uint8_t reg,
        uint8_t data) {
    return HAL_I2C_Mem_Write(
            hi2c,
            MPU6500_ADDR,
            reg,
            I2C_MEMADD_SIZE_8BIT,
            &data,
            1,
            100);
}

/*
 * 检测 MPU6500
 */
HAL_StatusTypeDef MPU6500_Check(
        I2C_HandleTypeDef* hi2c,
        uint8_t* who_am_i) {
    HAL_StatusTypeDef status;

    if (hi2c == NULL || who_am_i == NULL) {
        return HAL_ERROR;
    }

    /* 检查 I2C 设备是否应答 */
    status = HAL_I2C_IsDeviceReady(
            hi2c,
            MPU6500_ADDR,
            3,
            100);

    if (status != HAL_OK) {
        return status;
    }

    /* 读取 WHO_AM_I */
    status = HAL_I2C_Mem_Read(
            hi2c,
            MPU6500_ADDR,
            MPU6500_REG_WHO_AM_I,
            I2C_MEMADD_SIZE_8BIT,
            who_am_i,
            1,
            100);

    return status;
}

/*
 * 初始化 MPU6500
 */
HAL_StatusTypeDef MPU6500_Init(
        I2C_HandleTypeDef* hi2c) {
    HAL_StatusTypeDef status;
    uint8_t who_am_i;

    /* 第一步：检查传感器 */
    status = MPU6500_Check(hi2c, &who_am_i);

    if (status != HAL_OK) {
        return status;
    }

    /* MPU6500 的 WHO_AM_I 应为 0x70 */
    if (who_am_i != MPU6500_ID) {
        return HAL_ERROR;
    }

    /* 第二步：退出睡眠模式 */
    status = MPU6500_WriteReg(
            hi2c,
            MPU6500_REG_PWR_MGMT_1,
            0x00);

    if (status != HAL_OK)
        return status;

    HAL_Delay(100);

    /* 第三步：配置数字低通滤波器 */
    status = MPU6500_WriteReg(
            hi2c,
            MPU6500_REG_CONFIG,
            0x03);

    if (status != HAL_OK)
        return status;

    /*
     * 第四步：采样率配置
     * 输出速率 = 1000 / (1 + 9) = 100Hz
     * 这里的 1000Hz 是启用 DLPF 时的陀螺仪输出速率
     */
    status = MPU6500_WriteReg(
            hi2c,
            MPU6500_REG_SMPLRT_DIV,
            9);

    if (status != HAL_OK)
        return status;

    /* 第五步：陀螺仪量程 ±250°/s */
    status = MPU6500_WriteReg(
            hi2c,
            MPU6500_REG_GYRO_CONFIG,
            0x00);

    if (status != HAL_OK)
        return status;

    /* 第六步：加速度计量程 ±2g */
    status = MPU6500_WriteReg(
            hi2c,
            MPU6500_REG_ACCEL_CONFIG,
            0x00);

    if (status != HAL_OK)
        return status;

    HAL_Delay(50);

    return HAL_OK;
}

/*
 * MPU6500 六轴原始数据读取
 * 起始地址：0x3B
 * 连续读取：14 字节
 */
HAL_StatusTypeDef MPU6500_ReadRaw(
        I2C_HandleTypeDef* hi2c,
        MPU6500_Data_t* data) {
    uint8_t buffer[14];

    if (hi2c == NULL || data == NULL) {
        return HAL_ERROR;
    }

    HAL_StatusTypeDef status = HAL_I2C_Mem_Read(
            hi2c,
            MPU6500_ADDR,
            MPU6500_REG_ACCEL_XOUT_H,
            I2C_MEMADD_SIZE_8BIT,
            buffer,
            14,
            100);

    if (status != HAL_OK) {
        return status;
    }

    /* 加速度计：高字节在前 */
    data->Accel_X = (int16_t)(((uint16_t)buffer[0] << 8) | buffer[1]);

    data->Accel_Y = (int16_t)(((uint16_t)buffer[2] << 8) | buffer[3]);

    data->Accel_Z = (int16_t)(((uint16_t)buffer[4] << 8) | buffer[5]);

    /* 温度 */
    data->Temperature = (int16_t)(((uint16_t)buffer[6] << 8) | buffer[7]);

    /* 陀螺仪 */
    data->Gyro_X = (int16_t)(((uint16_t)buffer[8] << 8) | buffer[9]);

    data->Gyro_Y = (int16_t)(((uint16_t)buffer[10] << 8) | buffer[11]);

    data->Gyro_Z = (int16_t)(((uint16_t)buffer[12] << 8) | buffer[13]);

    return HAL_OK;
}

/*
 * 将原始数据转换为物理量
 *
 * 当前量程：
 * 加速度计：±2g
 * 陀螺仪：±250°/s
 */
void MPU6500_ConvertData(MPU6500_Data_t* data) {
    if (data == NULL) {
        return;
    }

    /* 加速度：LSB 转换为 g */
    data->Accel_X_g = ((float)data->Accel_X - data->Accel_Bias_X) / 16384.0f;
    data->Accel_Y_g = ((float)data->Accel_Y - data->Accel_Bias_Y) / 16384.0f;
    data->Accel_Z_g = ((float)data->Accel_Z - data->Accel_Bias_Z) / 16384.0f;

    /* 角速度：LSB 转换为 °/s */
    /* 陀螺仪零偏补偿 + 物理量转换 */

    data->Gyro_X_dps = ((float)data->Gyro_X - data->Gyro_Bias_X) / 131.0f;

    data->Gyro_Y_dps = ((float)data->Gyro_Y - data->Gyro_Bias_Y) / 131.0f;

    data->Gyro_Z_dps = ((float)data->Gyro_Z - data->Gyro_Bias_Z) / 131.0f;

    /* 温度转换为摄氏度 */
    data->Temperature_C = data->Temperature / 333.87f + 21.0f;
}

/*
 * MPU6500 陀螺仪零偏校准
 *
 * hi2c   : I2C 句柄
 * data   : MPU6500 数据结构体
 * samples: 校准采样次数
 *
 * 注意：校准过程中传感器必须保持静止
 */
HAL_StatusTypeDef MPU6500_CalibrateGyro(
        I2C_HandleTypeDef* hi2c,
        MPU6500_Data_t* data,
        uint16_t samples) {
    int64_t sum_x = 0;
    int64_t sum_y = 0;
    int64_t sum_z = 0;

    if (data == NULL || samples == 0) {
        return HAL_ERROR;
    }

    /* 连续采集陀螺仪数据 */
    for (uint16_t i = 0; i < samples; i++) {
        HAL_StatusTypeDef status;

        status = MPU6500_ReadRaw(hi2c, data);

        if (status != HAL_OK) {
            return status;
        }

        sum_x += data->Gyro_X;
        sum_y += data->Gyro_Y;
        sum_z += data->Gyro_Z;

        /* 约 100Hz 采样 */
        HAL_Delay(10);
    }

    /* 计算三个轴的平均零偏 */
    data->Gyro_Bias_X =
            (float)sum_x / (float)samples;

    data->Gyro_Bias_Y =
            (float)sum_y / (float)samples;

    data->Gyro_Bias_Z =
            (float)sum_z / (float)samples;

    return HAL_OK;
}

/* Caller must ensure a level surface, Z up. Coarse checks cannot prove level.
 * Commit all offsets only after successful acquisition and validation. */
HAL_StatusTypeDef MPU6500_CalibrateAccelLevel(I2C_HandleTypeDef* hi2c,
        MPU6500_Data_t* data, uint16_t samples) {
    float mean[3] = {0}, m2[3] = {0};
    if (hi2c == NULL || data == NULL || samples < 100U) return HAL_ERROR;
    for (uint16_t i = 0; i < samples; ++i) {
        HAL_StatusTypeDef status = MPU6500_ReadRaw(hi2c, data);
        if (status != HAL_OK) return status;
        float value[3] = {data->Accel_X / 16384.0f,
                         data->Accel_Y / 16384.0f, data->Accel_Z / 16384.0f};
        if (fabsf((data->Gyro_X - data->Gyro_Bias_X) / 131.0f) > 3.0f ||
            fabsf((data->Gyro_Y - data->Gyro_Bias_Y) / 131.0f) > 3.0f ||
            fabsf((data->Gyro_Z - data->Gyro_Bias_Z) / 131.0f) > 3.0f) return HAL_ERROR;
        for (unsigned a = 0; a < 3; ++a) {
            float delta = value[a] - mean[a];
            mean[a] += delta / (float)(i + 1U);
            m2[a] += delta * (value[a] - mean[a]);
        }
        HAL_Delay(10);
    }
    /* Standard deviation <= 0.02g, gross pose error <= 0.15g. */
    for (unsigned a = 0; a < 3; ++a) {
        if (m2[a] / (float)(samples - 1U) > 0.0004f) return HAL_ERROR;
    }
    if (fabsf(mean[0]) > 0.15f || fabsf(mean[1]) > 0.15f ||
        fabsf(mean[2] - 1.0f) > 0.15f) return HAL_ERROR;
    data->Accel_Bias_X = mean[0] * 16384.0f;
    data->Accel_Bias_Y = mean[1] * 16384.0f;
    data->Accel_Bias_Z = (mean[2] - 1.0f) * 16384.0f;
    return HAL_OK;
}
