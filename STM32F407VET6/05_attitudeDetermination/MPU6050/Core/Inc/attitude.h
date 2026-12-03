
#ifndef __ATTITUDE_H
#define __ATTITUDE_H

#include <stdint.h>

/* 姿态角数据结构 */
typedef struct
{
    float Pitch_Acc;  // 加速度计计算的俯仰角
    float Roll_Acc;   // 加速度计计算的横滚角

    float Accel_Magnitude;  // 三轴加速度合成值，单位 g

} Attitude_t;

/* 根据三轴加速度计算 Pitch 和 Roll */
uint8_t Attitude_CalcAccelAngles(
        float ax,
        float ay,
        float az,
        Attitude_t* attitude);

#endif
