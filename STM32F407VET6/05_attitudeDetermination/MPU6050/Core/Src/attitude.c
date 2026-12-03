
#include "attitude.h"
#include <math.h>

/* 弧度转角度 */
#define RAD_TO_DEG 57.2957795f

/*
 * 加速度计倾角计算
 *
 * ax: X轴加速度，单位 g
 * ay: Y轴加速度，单位 g
 * az: Z轴加速度，单位 g
 *
 * attitude: 姿态角输出结构体
 *
 * 返回值：
 * 1 = 计算成功
 * 0 = 输入无效
 */
uint8_t Attitude_CalcAccelAngles(
        float ax,
        float ay,
        float az,
        Attitude_t* attitude) {
    float pitch_rad;
    float roll_rad;
    float accel_mag;

    /* 检查指针 */
    if (attitude == 0) {
        return 0;
    }

    /* 计算三轴加速度合成值 */
    accel_mag = sqrtf(
            ax * ax +
            ay * ay +
            az * az);

    /* 防止异常数据导致计算错误 */
    if (accel_mag < 0.1f) {
        return 0;
    }

    /* Roll：横滚角 */
    roll_rad = atan2f(
            ay,
            az);

    /* Pitch：俯仰角 */
    pitch_rad = atan2f(
            -ax,
            sqrtf(ay * ay + az * az));

    /* 弧度转换为角度 */
    attitude->Roll_Acc =
            roll_rad * RAD_TO_DEG;

    attitude->Pitch_Acc =
            pitch_rad * RAD_TO_DEG;

    /* 保存加速度合成值 */
    attitude->Accel_Magnitude = accel_mag;

    return 1;
}
