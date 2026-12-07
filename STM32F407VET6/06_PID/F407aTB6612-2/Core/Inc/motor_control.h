#ifndef MOTOR_CONTROL_H
#define MOTOR_CONTROL_H

#include <stdint.h>

#ifndef MOTOR_OPEN_LOOP_TEST
#define MOTOR_OPEN_LOOP_TEST 0
#endif
#ifndef MOTOR_PID_TEST
#define MOTOR_PID_TEST 0
#endif

/* 用开环验证当前接线在两个方向的反馈符号之后才改成 1。 */
#ifndef MOTOR_PID_DIRECTION_VERIFIED
#define MOTOR_PID_DIRECTION_VERIFIED 1
#endif

#define SPEED_TARGET_RPM 50.0f

#if MOTOR_OPEN_LOOP_TEST && MOTOR_PID_TEST
#error "Open-loop and PID tests cannot be enabled together"
#endif

void MotorControl_Init(void);
int64_t MotorControl_Poll(void);
/* 只能从主循环调用。零目标立即进入待机。 */
void MotorControl_SetTarget(float rpm);
void MotorControl_Stop(void);
void MotorControl_Abort(void);
void MotorControl_StartTest(void);
float MotorControl_GetActiveTarget(void);

#endif
