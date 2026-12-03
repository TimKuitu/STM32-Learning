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
#include "i2c.h"
#include "usart.h"
#include "gpio.h"

/* Private includes ----------------------------------------------------------*/
/* USER CODE BEGIN Includes */
#include "mpu6500.h"
#include "attitude.h"

#include <stdio.h>
#include <stdarg.h>

/* USER CODE END Includes */

/* Private typedef -----------------------------------------------------------*/
/* USER CODE BEGIN PTD */

/* USER CODE END PTD */

/* Private define ------------------------------------------------------------*/
/* USER CODE BEGIN PD */

/* USER CODE END PD */

/* Private macro -------------------------------------------------------------*/
/* USER CODE BEGIN PM */

/* USER CODE END PM */

/* Private variables ---------------------------------------------------------*/

/* USER CODE BEGIN PV */
MPU6500_Data_t mpu_data;
uint8_t mpu_who_am_i = 0;
static uint8_t mpu_ready = 0;

Attitude_t attitude;

/* USER CODE END PV */

/* Private function prototypes -----------------------------------------------*/
void SystemClock_Config(void);
/* USER CODE BEGIN PFP */

/* USER CODE END PFP */

/* Private user code ---------------------------------------------------------*/
/* USER CODE BEGIN 0 */
void UART_Printf(const char* format, ...) {
    char buffer[128];

    va_list args;
    va_start(args, format);

    int len = vsnprintf(
            buffer,
            sizeof(buffer),
            format,
            args);

    va_end(args);

    if (len > 0) {
        if (len >= sizeof(buffer))
            len = sizeof(buffer) - 1;

        HAL_UART_Transmit(
                &huart1,
                (uint8_t*)buffer,
                len,
                100);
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
    MX_I2C1_Init();
    MX_USART1_UART_Init();
    /* USER CODE BEGIN 2 */
    HAL_Delay(500);

    UART_Printf("\r\n");
    UART_Printf("================================\r\n");
    UART_Printf("    STM32 MPU6500 TEST\r\n");
    UART_Printf("================================\r\n");

    UART_Printf("MPU6500 Initializing...\r\n");

    /* 检测传感器 */
    HAL_StatusTypeDef status;

    status = MPU6500_Check(&hi2c1, &mpu_who_am_i);

    if (status == HAL_OK) {
        UART_Printf("I2C Device Found!\r\n");

        UART_Printf(
                "WHO_AM_I = 0x%02X\r\n",
                mpu_who_am_i);

        /* 初始化传感器 */
        status = MPU6500_Init(&hi2c1);

        if (status == HAL_OK) {
            mpu_ready = 1;
            UART_Printf("MPU6500 Ready!\r\n");

            UART_Printf("\r\n");
            UART_Printf("Gyro Calibration Start!\r\n");

            UART_Printf("Please Keep Sensor Still!\r\n");

            /* 等待传感器和模块稳定 */
            HAL_Delay(1000);

            status = MPU6500_CalibrateGyro(
                    &hi2c1,
                    &mpu_data,
                    500);

            if (status == HAL_OK) {
                UART_Printf("Calibration Success!\r\n");

                UART_Printf(
                        "Gyro Bias RAW: X=%.2f Y=%.2f Z=%.2f\r\n",
                        mpu_data.Gyro_Bias_X,
                        mpu_data.Gyro_Bias_Y,
                        mpu_data.Gyro_Bias_Z);

                UART_Printf(
                        "Gyro Bias DPS: X=%.3f Y=%.3f Z=%.3f\r\n",
                        mpu_data.Gyro_Bias_X / 131.0f,
                        mpu_data.Gyro_Bias_Y / 131.0f,
                        mpu_data.Gyro_Bias_Z / 131.0f);
            } else {
                UART_Printf("Calibration Failed!\r\n");
            }
        } else {
            UART_Printf("MPU6500 Init Failed!\r\n");
        }
    } else {
        UART_Printf("MPU6500 Not Found!\r\n");

        UART_Printf("HAL Status = %d\r\n", (int)status);
    }

    /* USER CODE END 2 */

    /* Infinite loop */
    /* USER CODE BEGIN WHILE */
    while (1) {
        /* 初始化未成功时，不读取未配置的传感器。复位后重新检测。 */
        if (!mpu_ready) {
            HAL_Delay(1000);
            continue;
        }

        HAL_StatusTypeDef status;

        /* 第一步：读取六轴数据 */
        status = MPU6500_ReadRaw(
                &hi2c1,
                &mpu_data);

        if (status == HAL_OK) {
            /* 第二步：转换物理量并补偿陀螺仪零偏 */
            MPU6500_ConvertData(&mpu_data);

            /* 第三步：计算加速度计姿态角 */
            if (Attitude_CalcAccelAngles(
                        mpu_data.Accel_X_g,
                        mpu_data.Accel_Y_g,
                        mpu_data.Accel_Z_g,
                        &attitude)) {
                /* 第四步：串口输出 */
                UART_Printf(
                        "ACC: X=%.3f Y=%.3f Z=%.3f g\r\n",
                        mpu_data.Accel_X_g,
                        mpu_data.Accel_Y_g,
                        mpu_data.Accel_Z_g);

                UART_Printf(
                        "PITCH_ACC: %.2f deg\r\n",
                        attitude.Pitch_Acc);

                UART_Printf(
                        "ROLL_ACC: %.2f deg\r\n",
                        attitude.Roll_Acc);

                UART_Printf(
                        "ACC_MAG: %.3f g\r\n\r\n",
                        attitude.Accel_Magnitude);
            } else {
                UART_Printf("Invalid Accel Data!\r\n");
            }
        } else {
            UART_Printf(
                    "MPU6500 Read Error: %d\r\n",
                    (int)status);
        }

        HAL_Delay(100);
        /* USER CODE END WHILE */

        /* USER CODE BEGIN 3 */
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
    RCC_OscInitStruct.OscillatorType = RCC_OSCILLATORTYPE_HSE;
    RCC_OscInitStruct.HSEState = RCC_HSE_ON;
    RCC_OscInitStruct.PLL.PLLState = RCC_PLL_ON;
    RCC_OscInitStruct.PLL.PLLSource = RCC_PLLSOURCE_HSE;
    RCC_OscInitStruct.PLL.PLLM = 4;
    RCC_OscInitStruct.PLL.PLLN = 168;
    RCC_OscInitStruct.PLL.PLLP = RCC_PLLP_DIV2;
    RCC_OscInitStruct.PLL.PLLQ = 4;
    if (HAL_RCC_OscConfig(&RCC_OscInitStruct) != HAL_OK) {
        Error_Handler();
    }

    /** Initializes the CPU, AHB and APB buses clocks
  */
    RCC_ClkInitStruct.ClockType = RCC_CLOCKTYPE_HCLK | RCC_CLOCKTYPE_SYSCLK | RCC_CLOCKTYPE_PCLK1 | RCC_CLOCKTYPE_PCLK2;
    RCC_ClkInitStruct.SYSCLKSource = RCC_SYSCLKSOURCE_PLLCLK;
    RCC_ClkInitStruct.AHBCLKDivider = RCC_SYSCLK_DIV1;
    RCC_ClkInitStruct.APB1CLKDivider = RCC_HCLK_DIV4;
    RCC_ClkInitStruct.APB2CLKDivider = RCC_HCLK_DIV2;

    if (HAL_RCC_ClockConfig(&RCC_ClkInitStruct, FLASH_LATENCY_5) != HAL_OK) {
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
    /* User can add his own implementation to report the HAL error return state */
    __disable_irq();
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
