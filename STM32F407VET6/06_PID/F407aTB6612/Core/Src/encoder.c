#include "main.h"
#include "encoder.h"

volatile uint32_t encoder_raw_count;
volatile uint8_t encoder_gpio_pa0;
volatile uint8_t encoder_gpio_pa1;
volatile uint8_t encoder_start_status; /* 1 when HAL_TIM_Encoder_Start succeeds. */
volatile uint8_t encoder_timer_running;
volatile uint32_t encoder_pa0_edges;
volatile uint32_t encoder_pa1_edges;

static TIM_HandleTypeDef htim2;
static uint16_t previous_count;

static void MX_TIM2_Init(void)
{
    GPIO_InitTypeDef gpio = {0};
    TIM_Encoder_InitTypeDef config = {0};

    __HAL_RCC_GPIOA_CLK_ENABLE();
    __HAL_RCC_TIM2_CLK_ENABLE();
    /* PA0 is shared with the onboard KEY. Do not press KEY while using the encoder. */
    gpio.Pin = GPIO_PIN_0 | GPIO_PIN_1;
    gpio.Mode = GPIO_MODE_AF_PP;
    gpio.Pull = GPIO_NOPULL;
    gpio.Speed = GPIO_SPEED_FREQ_LOW;
    gpio.Alternate = GPIO_AF1_TIM2;
    HAL_GPIO_Init(GPIOA, &gpio);

    htim2.Instance = TIM2;
    htim2.Init.Prescaler = 0U;
    htim2.Init.CounterMode = TIM_COUNTERMODE_UP;
    htim2.Init.Period = UINT16_MAX;

    config.EncoderMode = TIM_ENCODERMODE_TI12;
    config.IC1Polarity = TIM_ICPOLARITY_RISING;
    config.IC1Selection = TIM_ICSELECTION_DIRECTTI;
    config.IC1Prescaler = TIM_ICPSC_DIV1;
    config.IC1Filter = 2U;
    config.IC2Polarity = TIM_ICPOLARITY_RISING;
    config.IC2Selection = TIM_ICSELECTION_DIRECTTI;
    config.IC2Prescaler = TIM_ICPSC_DIV1;
    config.IC2Filter = 2U;

    if (HAL_TIM_Encoder_Init(&htim2, &config) != HAL_OK) {
        Error_Handler();
    }
}

void Encoder_Init(void)
{
    MX_TIM2_Init();

    encoder_start_status = (HAL_TIM_Encoder_Start(&htim2, TIM_CHANNEL_ALL) == HAL_OK);
    encoder_timer_running = (TIM2->CR1 & TIM_CR1_CEN) != 0U;
    if (encoder_start_status == 0U || encoder_timer_running == 0U) {
        Error_Handler();
    }

    previous_count = (uint16_t)__HAL_TIM_GET_COUNTER(&htim2);

    /* Observe PA0/PA1 with EXTI while preserving their TIM2 alternate function. */
    const uint32_t pins = GPIO_PIN_0 | GPIO_PIN_1;
    __HAL_RCC_SYSCFG_CLK_ENABLE();
    CLEAR_BIT(SYSCFG->EXTICR[0], SYSCFG_EXTICR1_EXTI0 | SYSCFG_EXTICR1_EXTI1);
    SET_BIT(EXTI->RTSR, pins);
    SET_BIT(EXTI->FTSR, pins);
    __HAL_GPIO_EXTI_CLEAR_IT(pins);
    SET_BIT(EXTI->IMR, pins);
    HAL_NVIC_SetPriority(EXTI0_IRQn, 5U, 0U);
    HAL_NVIC_SetPriority(EXTI1_IRQn, 5U, 0U);
    HAL_NVIC_EnableIRQ(EXTI0_IRQn);
    HAL_NVIC_EnableIRQ(EXTI1_IRQn);
}

void HAL_GPIO_EXTI_Callback(uint16_t pin)
{
    if (pin == GPIO_PIN_0) {
        ++encoder_pa0_edges;
    } else if (pin == GPIO_PIN_1) {
        ++encoder_pa1_edges;
    }
}

int16_t Encoder_ReadDelta(void)
{
    uint32_t raw_count = __HAL_TIM_GET_COUNTER(&htim2);
    encoder_raw_count = raw_count;
    encoder_gpio_pa0 = (uint8_t)HAL_GPIO_ReadPin(GPIOA, GPIO_PIN_0);
    encoder_gpio_pa1 = (uint8_t)HAL_GPIO_ReadPin(GPIOA, GPIO_PIN_1);

    uint16_t count = (uint16_t)raw_count;
    /* With ARR = 65535, unsigned subtraction wraps at the same point as TIM2. */
    uint16_t delta = (uint16_t)(count - previous_count);
    previous_count = count;
    return (int16_t)(delta <= INT16_MAX ? (int32_t)delta : (int32_t)delta - 65536);
}
