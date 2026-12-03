
#ifndef __ATTITUDE_H
#define __ATTITUDE_H

#include <stdint.h>

/* 姿态数据 */
typedef struct
{
    /* 加速度计计算的角度 */
    float Pitch_Acc;
    float Roll_Acc;

    /* 陀螺仪积分得到的角度 */
    float Pitch_Gyro;
    float Roll_Gyro;

    /* 加速度合成值 */
    float Accel_Magnitude;
    float Pitch, Roll, Yaw;

} Attitude_t;

/* 加速度计角度计算 */
uint8_t Attitude_CalcAccelAngles(
        float ax,
        float ay,
        float az,
        Attitude_t* attitude);

/* 初始化陀螺仪积分角度 */
void Attitude_InitGyroAngles(
        Attitude_t* attitude,
        float pitch,
        float roll);

/* 陀螺仪积分更新 */
uint8_t Attitude_UpdateGyro(
        float gyro_x,
        float gyro_y,
        float dt,
        Attitude_t* attitude);

uint8_t Attitude_UpdateComplementary(float gx,float gy,float gz,float dt,uint8_t valid,Attitude_t *a);
#endif
