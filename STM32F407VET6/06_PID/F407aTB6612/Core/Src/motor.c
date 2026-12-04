#include "main.h"
#include "motor.h"

#define MOTOR_AIN1 GPIO_PIN_0
#define MOTOR_AIN2 GPIO_PIN_12
#define MOTOR_STBY GPIO_PIN_10
#define MOTOR_PWM_HZ 20000U

static TIM_HandleTypeDef motor_pwm;
static int16_t motor_speed;

void Motor_Init(void)
{
    GPIO_InitTypeDef gpio = {0};
    TIM_OC_InitTypeDef channel = {0};
    uint32_t timer_clock = HAL_RCC_GetPCLK1Freq();

    __HAL_RCC_GPIOB_CLK_ENABLE();
    HAL_GPIO_WritePin(GPIOB, MOTOR_AIN1 | MOTOR_AIN2 | MOTOR_STBY, GPIO_PIN_RESET);
    gpio.Pin = MOTOR_AIN1 | MOTOR_AIN2 | MOTOR_STBY;
    gpio.Mode = GPIO_MODE_OUTPUT_PP;
    HAL_GPIO_Init(GPIOB, &gpio);

    if ((RCC->CFGR & RCC_CFGR_PPRE1) != RCC_CFGR_PPRE1_DIV1) {
        timer_clock *= 2U;
    }

    __HAL_RCC_TIM3_CLK_ENABLE();
    motor_pwm.Instance = TIM3;
    motor_pwm.Init.CounterMode = TIM_COUNTERMODE_UP;
    motor_pwm.Init.Period = timer_clock / MOTOR_PWM_HZ - 1U;
    if (HAL_TIM_PWM_Init(&motor_pwm) != HAL_OK) {
        Error_Handler();
    }

    channel.OCMode = TIM_OCMODE_PWM1;
    channel.OCPolarity = TIM_OCPOLARITY_HIGH;
    if (HAL_TIM_PWM_ConfigChannel(&motor_pwm, &channel, TIM_CHANNEL_1) != HAL_OK) {
        Error_Handler();
    }

    __HAL_RCC_GPIOA_CLK_ENABLE();
    gpio.Pin = GPIO_PIN_6;
    gpio.Mode = GPIO_MODE_AF_PP;
    gpio.Alternate = GPIO_AF2_TIM3;
    HAL_GPIO_Init(GPIOA, &gpio);

    if (HAL_TIM_PWM_Start(&motor_pwm, TIM_CHANNEL_1) != HAL_OK) {
        Error_Handler();
    }
    Motor_Stop();
}

void Motor_SetSpeed(int16_t speed)
{
    if (speed > 1000) {
        speed = 1000;
    } else if (speed < -1000) {
        speed = -1000;
    }
    if (speed == 0) {
        Motor_Stop();
        return;
    }

    if (motor_speed == 0 || (motor_speed > 0) != (speed > 0)) {
        HAL_GPIO_WritePin(GPIOB, MOTOR_STBY, GPIO_PIN_RESET);
        __HAL_TIM_SET_COMPARE(&motor_pwm, TIM_CHANNEL_1, 0U);
        /* Wait for the zero compare value to reach the active register. */
        __HAL_TIM_CLEAR_FLAG(&motor_pwm, TIM_FLAG_UPDATE);
        while (__HAL_TIM_GET_FLAG(&motor_pwm, TIM_FLAG_UPDATE) == RESET) {
        }

        HAL_GPIO_WritePin(GPIOB, MOTOR_AIN1 | MOTOR_AIN2, GPIO_PIN_RESET);
        HAL_GPIO_WritePin(GPIOB, speed > 0 ? MOTOR_AIN1 : MOTOR_AIN2, GPIO_PIN_SET);
        HAL_GPIO_WritePin(GPIOB, MOTOR_STBY, GPIO_PIN_SET);
    }

    uint32_t magnitude = (uint32_t)(speed > 0 ? speed : -speed);
    uint32_t period = __HAL_TIM_GET_AUTORELOAD(&motor_pwm) + 1U;
    __HAL_TIM_SET_COMPARE(&motor_pwm, TIM_CHANNEL_1, magnitude * period / 1000U);
    motor_speed = speed;
}

void Motor_Forward(void)
{
    Motor_SetSpeed(300);
}

void Motor_Backward(void)
{
    Motor_SetSpeed(-300);
}

void Motor_Stop(void)
{
    HAL_GPIO_WritePin(GPIOB, MOTOR_STBY, GPIO_PIN_RESET);
    __HAL_TIM_SET_COMPARE(&motor_pwm, TIM_CHANNEL_1, 0U);
    HAL_GPIO_WritePin(GPIOB, MOTOR_AIN1 | MOTOR_AIN2, GPIO_PIN_RESET);
    motor_speed = 0;
}
