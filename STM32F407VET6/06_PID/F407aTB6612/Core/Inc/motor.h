#ifndef MOTOR_H
#define MOTOR_H

#include <stdint.h>

void Motor_Init(void);
/* Signed duty in permille. Forward and Backward select +/-300. */
void Motor_SetSpeed(int16_t speed);
void Motor_Forward(void);
void Motor_Backward(void);
void Motor_Stop(void);

#endif
