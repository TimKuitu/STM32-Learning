/* USER CODE BEGIN Header */
/**
  ******************************************************************************
  * @file           : main.c
  * @brief          : Main program body
  ******************************************************************************
  * @attention
  *
  * Copyright (c) 2026 STMicroelectronics.
  * All rights reserved.
  *
  * This software is licensed under terms that can be found in the LICENSE file
  * in the root directory of this software component.
  * If no LICENSE file comes with this software, it is provided AS-IS.
  *
  ******************************************************************************
  */
/* USER CODE END Header */
/* Includes ------------------------------------------------------------------*/
#include "main.h"
#include "gpio.h"
#include "tim.h"
#include "usart.h"

/* Private includes ----------------------------------------------------------*/
/* USER CODE BEGIN Includes */
#include "encoder.h"
#include "encoder_test.h"
#include "motor.h"
#include "motor_control.h"
#include <stdbool.h>
#include <stdlib.h>
#include <string.h>

/* USER CODE END Includes */

/* Private typedef -----------------------------------------------------------*/
/* USER CODE BEGIN PTD */

/* USER CODE END PTD */

/* Private define ------------------------------------------------------------*/
/* USER CODE BEGIN PD */

#define COMMAND_RX_CAPACITY 64U
#define COMMAND_LINE_SIZE 32U

/* USER CODE END PD */

/* Private macro -------------------------------------------------------------*/
/* USER CODE BEGIN PM */

/* USER CODE END PM */

/* Private variables ---------------------------------------------------------*/

/* USER CODE BEGIN PV */

/* USER CODE END PV */

/* Private function prototypes -----------------------------------------------*/
void SystemClock_Config(void);
/* USER CODE BEGIN PFP */

/* USER CODE END PFP */

/* Private user code ---------------------------------------------------------*/
/* USER CODE BEGIN 0 */

/* 中断只收字节，主循环解析完整命令并控制电机。 */
static uint8_t command_rx_byte;
static volatile uint8_t command_rx[COMMAND_RX_CAPACITY];
static volatile unsigned int command_rx_head;
static volatile unsigned int command_rx_tail;
static volatile bool command_rx_fault;

void HAL_UART_RxCpltCallback(UART_HandleTypeDef* huart) {
    if (huart != &huart1 || huart->ErrorCode != HAL_UART_ERROR_NONE) {
        return;
    }
    const unsigned int next = (command_rx_head + 1U) % COMMAND_RX_CAPACITY;
    if (next == command_rx_tail) {
        command_rx_fault = true;
    } else {
        command_rx[command_rx_head] = command_rx_byte;
        command_rx_head = next;
    }
    if (HAL_UART_Receive_IT(huart, &command_rx_byte, 1U) != HAL_OK) {
        command_rx_fault = true;
    }
}

void HAL_UART_ErrorCallback(UART_HandleTypeDef* huart) {
    if (huart == &huart1) {
        command_rx_fault = true;
    }
}

static void HandleCommand(const char* line) {
    if (strcmp(line, "stop") == 0) {
        MotorControl_Stop();
    } else if (strcmp(line, "test") == 0) {
        MotorControl_StartTest();
    } else if (strncmp(line, "rpm ", 4U) == 0) {
        const char* number = line + 4U;
        char* end;
        const float rpm = strtof(number, &end);
        if (end != number && *end == '\0') {
            MotorControl_SetTarget(rpm);
        }
    }
}

static void PollCommands(void) {
    static char line[COMMAND_LINE_SIZE];
    static unsigned int length;
    static bool discard_line;

    if (command_rx_fault) {
        /* 串口错误或丢字节时，取消驱动并丢弃缓冲区。 */
        __disable_irq();
        command_rx_tail = command_rx_head;
        command_rx_fault = false;
        if (huart1.RxState == HAL_UART_STATE_READY) {
            __HAL_UART_CLEAR_OREFLAG(&huart1);
            if (HAL_UART_Receive_IT(&huart1, &command_rx_byte, 1U) != HAL_OK) {
                command_rx_fault = true;
            }
        }
        __enable_irq();
        length = 0U;
        discard_line = true;
        MotorControl_Abort();
        return;
    }

    /* 每次轮询限量读取，持续串口输入也不会占满控制循环。 */
    for (unsigned int i = 0U; i < COMMAND_RX_CAPACITY &&
                              command_rx_tail != command_rx_head && !command_rx_fault;
         ++i) {
        const uint8_t byte = command_rx[command_rx_tail];
        command_rx_tail = (command_rx_tail + 1U) % COMMAND_RX_CAPACITY;
        if (byte == '\r' || byte == '\n') {
            if (!discard_line && length > 0U && !command_rx_fault) {
                line[length] = '\0';
                HandleCommand(line);
            }
            length = 0U;
            discard_line = false;
        } else if (!discard_line) {
            if (length >= sizeof line - 1U || byte < ' ' || byte > '~') {
                discard_line = true;
            } else {
                line[length++] = (char)byte;
            }
        }
    }
}

/* USER CODE END 0 */

/**
  * @brief  The application entry point.
  * @retval int
  */
int main(void) {
    /* USER CODE BEGIN 1 */

    /* USER CODE END 1 */

    /* MCU Configuration--------------------------------------------------------*/

    /* Reset of all peripherals, Initializes the Flash interface and the Systick. */
    HAL_Init();

    /* USER CODE BEGIN Init */

    /* USER CODE END Init */

    /* Configure the system clock */
    SystemClock_Config();

    /* USER CODE BEGIN SysInit */

    /* USER CODE END SysInit */

    /* Initialize all configured peripherals */
    MX_GPIO_Init();
    MX_TIM2_Init();
    MX_TIM3_Init();
    MX_USART1_UART_Init();
    /* USER CODE BEGIN 2 */
    if (Encoder_Init() != HAL_OK) {
        Error_Handler();
    }
    Motor_Init();
    MotorControl_Init();
    EncoderTest_Init();
    if (HAL_UART_Receive_IT(&huart1, &command_rx_byte, 1U) != HAL_OK) {
        Error_Handler();
    }

    /* USER CODE END 2 */

    /* Infinite loop */
    /* USER CODE BEGIN WHILE */
    while (1) {
        /* USER CODE END WHILE */

        /* USER CODE BEGIN 3 */
        PollCommands();
        EncoderTest_Poll(MotorControl_Poll());
    }
    /* USER CODE END 3 */
}

/**
  * @brief System Clock Configuration
  * @retval None
  */
void SystemClock_Config(void) {
    RCC_OscInitTypeDef RCC_OscInitStruct = {0};
    RCC_ClkInitTypeDef RCC_ClkInitStruct = {0};

    /** Configure the main internal regulator output voltage
  */
    __HAL_RCC_PWR_CLK_ENABLE();
    __HAL_PWR_VOLTAGESCALING_CONFIG(PWR_REGULATOR_VOLTAGE_SCALE1);

    /** Initializes the RCC Oscillators according to the specified parameters
  * in the RCC_OscInitTypeDef structure.
  */
    RCC_OscInitStruct.OscillatorType = RCC_OSCILLATORTYPE_HSI;
    RCC_OscInitStruct.HSIState = RCC_HSI_ON;
    RCC_OscInitStruct.HSICalibrationValue = RCC_HSICALIBRATION_DEFAULT;
    RCC_OscInitStruct.PLL.PLLState = RCC_PLL_NONE;
    if (HAL_RCC_OscConfig(&RCC_OscInitStruct) != HAL_OK) {
        Error_Handler();
    }

    /** Initializes the CPU, AHB and APB buses clocks
  */
    RCC_ClkInitStruct.ClockType = RCC_CLOCKTYPE_HCLK | RCC_CLOCKTYPE_SYSCLK | RCC_CLOCKTYPE_PCLK1 | RCC_CLOCKTYPE_PCLK2;
    RCC_ClkInitStruct.SYSCLKSource = RCC_SYSCLKSOURCE_HSI;
    RCC_ClkInitStruct.AHBCLKDivider = RCC_SYSCLK_DIV1;
    RCC_ClkInitStruct.APB1CLKDivider = RCC_HCLK_DIV1;
    RCC_ClkInitStruct.APB2CLKDivider = RCC_HCLK_DIV1;

    if (HAL_RCC_ClockConfig(&RCC_ClkInitStruct, FLASH_LATENCY_0) != HAL_OK) {
        Error_Handler();
    }
}

/* USER CODE BEGIN 4 */

/* USER CODE END 4 */

/**
  * @brief  This function is executed in case of error occurrence.
  * @retval None
  */
void Error_Handler(void) {
    /* USER CODE BEGIN Error_Handler_Debug */
    __disable_irq();
    if (__HAL_RCC_GPIOB_IS_CLK_ENABLED()) {
        HAL_GPIO_WritePin(MOTOR_STBY_GPIO_Port, MOTOR_STBY_Pin, GPIO_PIN_RESET);
    }
    while (1) {
    }
    /* USER CODE END Error_Handler_Debug */
}
#ifdef USE_FULL_ASSERT
/**
  * @brief  Reports the name of the source file and the source line number
  *         where the assert_param error has occurred.
  * @param  file: pointer to the source file name
  * @param  line: assert_param error line source number
  * @retval None
  */
void assert_failed(uint8_t* file, uint32_t line) {
    /* USER CODE BEGIN 6 */
    /* User can add his own implementation to report the file name and line number,
     ex: printf("Wrong parameters value: file %s on line %d\r\n", file, line) */
    /* USER CODE END 6 */
}
#endif /* USE_FULL_ASSERT */
