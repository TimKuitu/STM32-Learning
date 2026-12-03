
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

/*
 * 初始化陀螺仪积分角度
 *
 * 使用加速度计角度作为初始值，
 * 避免陀螺仪积分角度从 0 开始造成初始差异。
 */
void Attitude_InitGyroAngles(
        Attitude_t* attitude,
        float pitch,
        float roll) {
    if (attitude == 0) {
        return;
    }

    attitude->Pitch_Gyro = pitch;
    attitude->Roll_Gyro = roll;
    attitude->Pitch=pitch; attitude->Roll=roll; attitude->Yaw=0;
}

/*
 * 陀螺仪角速度积分
 *
 * gyro_x : X轴角速度，单位 °/s
 * gyro_y : Y轴角速度，单位 °/s
 * dt     : 实际采样间隔，单位 s
 */
uint8_t Attitude_UpdateGyro(float gyro_x, float gyro_y, float dt, Attitude_t* attitude) {
    if (attitude == 0) {
        return 0;
    }

    /* 防止异常时间间隔 */
    if (dt <= 0.0f || dt > 0.2f) {
        return 0;
    }

    /*
     * Pitch 使用 Y 轴陀螺仪
     * Roll 使用 X 轴陀螺仪
     */
    attitude->Pitch_Gyro += gyro_y * dt;

    attitude->Roll_Gyro += gyro_x * dt;

    return 1;
}

/* Euler complementary filter; intended for moderate tilt, |pitch| < 80 deg. */
static float wrap(float v) { return remainderf(v,360.0f); }
uint8_t Attitude_UpdateComplementary(float gx,float gy,float gz,float dt,uint8_t valid,Attitude_t *a) {
 if(!a || !isfinite(dt)||dt<=0||dt>0.2f||!isfinite(gx)||!isfinite(gy)||!isfinite(gz)) return 0;
 float r=a->Roll/ RAD_TO_DEG,p=a->Pitch/RAD_TO_DEG;
 if(fabsf(cosf(p))<0.173648f) return 0;
 float roll=a->Roll+(gx+sinf(r)*tanf(p)*gy+cosf(r)*tanf(p)*gz)*dt;
 float pitch=a->Pitch+(cosf(r)*gy-sinf(r)*gz)*dt;
 a->Yaw=wrap(a->Yaw+(sinf(r)*gy+cosf(r)*gz)/cosf(p)*dt);
 float k=dt/(0.5f+dt);
 if(valid && a->Accel_Magnitude>0.85f && a->Accel_Magnitude<1.15f) {
 roll+=k*wrap(a->Roll_Acc-roll); pitch+=k*wrap(a->Pitch_Acc-pitch);
 }
 a->Roll=wrap(roll); a->Pitch=wrap(pitch); return 1;
}
