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
/* Enable ONLY on a verified level surface, sensor Z up. RAM-only offsets. */
#define MPU6500_ACCEL_LEVEL_CALIBRATION 0
/* Set to 1 when using a serial terminal for calibration diagnostics. */
#define UART_DIAGNOSTICS_ENABLED 0
#define VOFA_FRAME_RATE_HZ 25U

/* USER CODE END PD */

/* Private macro -------------------------------------------------------------*/
/* USER CODE BEGIN PM */

/* USER CODE END PM */

/* Private variables ---------------------------------------------------------*/

/* USER CODE BEGIN PV */
MPU6500_Data_t mpu_data;
uint8_t mpu_who_am_i = 0;
static uint8_t mpu_ready = 0;
static uint8_t uart_output_enabled = 1;
static uint8_t recalibration_requested = 0;
#if UART_DIAGNOSTICS_ENABLED
static float gyro_sum[3] = {0};
static float accel_sum[3] = {0};
static uint32_t imu_sample_count = 0;
static uint32_t gyro_test_start = 0;
#endif

Attitude_t attitude;

/* USER CODE END PV */

/* Private function prototypes -----------------------------------------------*/
void SystemClock_Config(void);
/* USER CODE BEGIN PFP */
static void UART_Printf(const char* format, ...);
#if UART_DIAGNOSTICS_ENABLEDs
#define UART_Log(...) UART_Printf(__VA_ARGS__)
#else
#define UART_Log(...) ((void)0)
#endif

/* USER CODE END PFP */

/* Private user code ---------------------------------------------------------*/
/* USER CODE BEGIN 0 */
static HAL_StatusTypeDef CalibrateSensors(void) {
    HAL_StatusTypeDef status = MPU6500_CalibrateGyro(&hi2c1, &mpu_data, 500);
#if MPU6500_ACCEL_LEVEL_CALIBRATION
    if (status == HAL_OK) {
        UART_Log("Accel calibration: LEVEL, Z UP, keep still!\r\n");
        status = MPU6500_CalibrateAccelLevel(&hi2c1, &mpu_data, 300);
        UART_Log("Accel bias RAW: X=%.2f Y=%.2f Z=%.2f\r\n",
                 mpu_data.Accel_Bias_X, mpu_data.Accel_Bias_Y, mpu_data.Accel_Bias_Z);
    }
#endif
    return status;
}

/* Poll once per loop; a held button only toggles once. */
static void UART_KeyPoll(void) {
    static GPIO_PinState last_raw = GPIO_PIN_SET;
    static GPIO_PinState stable = GPIO_PIN_SET;
    static uint32_t changed_at = 0;
    GPIO_PinState raw = HAL_GPIO_ReadPin(UART_KEY_GPIO_Port, UART_KEY_Pin);
    uint32_t now = HAL_GetTick();

    if (raw != last_raw) {
        last_raw = raw;
        changed_at = now;
    }
    if (raw != stable && (uint32_t)(now - changed_at) >= 30U) {
        stable = raw;
        if (stable == UART_KEY_ACTIVE_STATE) {
            if (uart_output_enabled) {
                uart_output_enabled = 0;
            } else {
                recalibration_requested = 1;
            }
        }
    }
}

static void UART_Printf(const char* format, ...) {
    if (!uart_output_enabled) {
        return;
    }
    char buffer[192];

    va_list args;
    va_start(args, format);

    int len = vsnprintf(
            buffer,
            sizeof(buffer),
            format,
            args);

    va_end(args);

    if (len > 0 && len < (int)sizeof(buffer)) {
        HAL_UART_Transmit(
                &huart1,
                (uint8_t*)buffer,
                len,
                100);
    }
}

/* 初始化 DWT 周期计数器 */
static void DWT_Init(void) {
    /* 使能 DWT */
    CoreDebug->DEMCR |= CoreDebug_DEMCR_TRCENA_Msk;

    /* 清零计数器 */
    DWT->CYCCNT = 0;

    /* 使能周期计数 */
    DWT->CTRL |= DWT_CTRL_CYCCNTENA_Msk;
}

/* USER CODE END 0 */

/**
  * @brief  The application entry point.
  * @retval int
  */
int main(void) {
    /* USER CODE BEGIN 1 */
    uint32_t last_cycle = 0;
    uint32_t current_cycle = 0;
    uint32_t print_cycle = 0;
    float dt = 0.0f;
    uint8_t attitude_ready = 0;

    /* USER CODE END 1 */

    /* MCU Configuration--------------------------------------------------------*/

    /* Reset of all peripherals, Initializes the Flash interface and the Systick. */
    HAL_Init();

    /* USER CODE BEGIN Init */

    /* USER CODE END Init */

    /* Configure the system clock */
    SystemClock_Config();

    /* USER CODE BEGIN SysInit */
    DWT_Init();
    /* USER CODE END SysInit */

    /* Initialize all configured peripherals */
    MX_GPIO_Init();
    MX_I2C1_Init();
    MX_USART1_UART_Init();
    /* USER CODE BEGIN 2 */
    HAL_Delay(500);

    UART_Log("\r\n");
    UART_Log("================================\r\n");
    UART_Log("    STM32 MPU6500 TEST\r\n");
    UART_Log("================================\r\n");

    UART_Log("SystemCoreClock = %lu Hz\r\n", (unsigned long)SystemCoreClock);

    UART_Log("MPU6500 Initializing...\r\n");

    /* 检测传感器 */
    HAL_StatusTypeDef status;

    status = MPU6500_Check(&hi2c1, &mpu_who_am_i);

    if (status == HAL_OK) {
        UART_Log("I2C Device Found!\r\n");

        UART_Log(
                "WHO_AM_I = 0x%02X\r\n",
                mpu_who_am_i);

        /* 初始化传感器 */
        status = MPU6500_Init(&hi2c1);

        if (status == HAL_OK) {
            UART_Log("MPU6500 Ready!\r\n");

            UART_Log("\r\n");
            UART_Log("Gyro Calibration Start!\r\n");

            UART_Log("Please Keep Sensor Still!\r\n");

            /* 等待传感器和模块稳定 */
            HAL_Delay(1000);

            status = CalibrateSensors();

            if (status == HAL_OK) {
                mpu_ready = 1;
                UART_Log("Calibration Success!\r\n");

                UART_Log(
                        "Gyro Bias RAW: X=%.2f Y=%.2f Z=%.2f\r\n",
                        mpu_data.Gyro_Bias_X,
                        mpu_data.Gyro_Bias_Y,
                        mpu_data.Gyro_Bias_Z);

                UART_Log(
                        "Gyro Bias DPS: X=%.3f Y=%.3f Z=%.3f\r\n",
                        mpu_data.Gyro_Bias_X / 131.0f,
                        mpu_data.Gyro_Bias_Y / 131.0f,
                        mpu_data.Gyro_Bias_Z / 131.0f);
            } else {
                UART_Log("Calibration Failed!\r\n");
            }
        } else {
            UART_Log("MPU6500 Init Failed!\r\n");
        }
    } else {
        UART_Log("MPU6500 Not Found!\r\n");

        UART_Log("HAL Status = %d\r\n", (int)status);
    }

#if UART_DIAGNOSTICS_ENABLED
    gyro_test_start = HAL_GetTick();
#endif
    /* USER CODE END 2 */

    /* Infinite loop */
    /* USER CODE BEGIN WHILE */
    while (1) {
        UART_KeyPoll();
        if (recalibration_requested) {
            recalibration_requested = 0;
            uart_output_enabled = 1;
            mpu_ready = 0;
            attitude_ready = 0;
            attitude = (Attitude_t){0};
            dt = 0.0f;
#if UART_DIAGNOSTICS_ENABLED
            for (unsigned a = 0; a < 3; ++a) {
                gyro_sum[a] = accel_sum[a] = 0.0f;
            }
            imu_sample_count = 0;
#endif

            UART_Log("Recalibrating: keep sensor still!\r\n");
            /* Allow the vibration from pressing the button to settle. */
            HAL_Delay(1000);
            status = MPU6500_Init(&hi2c1);
            if (status == HAL_OK) {
                status = CalibrateSensors();
            }
            last_cycle = DWT->CYCCNT;
            current_cycle = last_cycle;
            print_cycle = last_cycle;
            if (status == HAL_OK) {
                mpu_ready = 1;
                UART_Log("Calibration Success!\r\n");
                /* The next valid sample resets the initial attitude. */
            } else {
                UART_Log("Calibration Failed! Press PA0 to retry.\r\n");
                uart_output_enabled = 0;
            }
#if UART_DIAGNOSTICS_ENABLED
            gyro_test_start = HAL_GetTick();
#endif
        }
        if (!mpu_ready) {
            HAL_Delay(10);
            continue;
        }

        /* 1. 读取 MPU6500 */
        if (MPU6500_ReadRaw(&hi2c1, &mpu_data) == HAL_OK) {
            /* 2. 转换物理量，自动减去陀螺仪零偏 */
            MPU6500_ConvertData(&mpu_data);

#if UART_DIAGNOSTICS_ENABLED
            /* Diagnostic means: keep still to interpret gyro mean as bias.
             * Acceleration means are BEFORE offset compensation. */
            gyro_sum[0] += mpu_data.Gyro_X_dps;
            gyro_sum[1] += mpu_data.Gyro_Y_dps;
            gyro_sum[2] += mpu_data.Gyro_Z_dps;
            accel_sum[0] += mpu_data.Accel_X / 16384.0f;
            accel_sum[1] += mpu_data.Accel_Y / 16384.0f;
            accel_sum[2] += mpu_data.Accel_Z / 16384.0f;
            imu_sample_count++;
            if ((uint32_t)(HAL_GetTick() - gyro_test_start) >= 10000U) {
                float count = (float)imu_sample_count;
                UART_Log("GYRO_X_10S_AVG: %.6f dps\r\n", gyro_sum[0] / count);
                UART_Log("GYRO_Y_10S_AVG: %.6f dps\r\n", gyro_sum[1] / count);
                UART_Log("GYRO_Z_10S_AVG: %.6f dps\r\n", gyro_sum[2] / count);
                UART_Log("ACCEL_RAW_10S_AVG: X=%.6f Y=%.6f Z=%.6f g\r\n",
                         accel_sum[0] / count, accel_sum[1] / count, accel_sum[2] / count);
                for (unsigned a = 0; a < 3; ++a) {
                    gyro_sum[a] = accel_sum[a] = 0.0f;
                }
                imu_sample_count = 0;
                gyro_test_start = HAL_GetTick();
            }
#endif

            /* 3. 计算加速度计角度 */
            uint8_t accel_valid = Attitude_CalcAccelAngles(
                    mpu_data.Accel_X_g,
                    mpu_data.Accel_Y_g,
                    mpu_data.Accel_Z_g,
                    &attitude);

            /* Initialize from the first valid sample after calibration. */
            if (!attitude_ready) {
                if (accel_valid) {
                    Attitude_InitGyroAngles(
                            &attitude, attitude.Pitch_Acc, attitude.Roll_Acc);
                    last_cycle = DWT->CYCCNT;
                    print_cycle = last_cycle;
                    attitude_ready = 1;
                    UART_Log("Gyro Integration Ready!\r\n");
                }
                HAL_Delay(10);
                continue;
            }

            /* 4. 获取实际时间间隔 */
            current_cycle = DWT->CYCCNT;

            dt = (float)(uint32_t)(current_cycle - last_cycle) / (float)SystemCoreClock;

            last_cycle = current_cycle;

            Attitude_UpdateComplementary(mpu_data.Gyro_X_dps, mpu_data.Gyro_Y_dps, mpu_data.Gyro_Z_dps, dt, accel_valid, &attitude);
            /* 5. 陀螺仪角速度积分 */
            if (!Attitude_UpdateGyro(
                        mpu_data.Gyro_X_dps,
                        mpu_data.Gyro_Y_dps,
                        dt,
                        &attitude)) {
                UART_Log("Invalid dt: %.6f\r\n", dt);
            }

            /* Limit serial output independently of the IMU update loop. */
            if ((uint32_t)(current_cycle - print_cycle) >= (SystemCoreClock / VOFA_FRAME_RATE_HZ)) {
                print_cycle = current_cycle;

                /* Latest integration interval, in milliseconds (CH7). */
                float dt_ms = dt * 1000.0f;

                /* VOFA+ FireWater 数据输出 */

                UART_Printf(
                        "imu:%.3f,%.3f,%.3f,%.3f,%.3f,%.3f,%.3f,%.3f,%.3f,%.3f,%.3f\r\n",

                        attitude.Pitch_Acc,   // CH0
                        attitude.Pitch_Gyro,  // CH1
                        attitude.Roll_Acc,    // CH2
                        attitude.Roll_Gyro,   // CH3

                        mpu_data.Gyro_Y_dps,  // CH4
                        mpu_data.Gyro_X_dps,  // CH5

                        attitude.Accel_Magnitude,  // CH6

                        dt_ms,           // CH7
                        attitude.Pitch,  // CH8: Cube Y
                        -attitude.Roll,  // CH9: Cube X
                        attitude.Yaw     // CH10: Cube Z
                );
            }
        } else {
            UART_Log("MPU6500 Read Error!\r\n");

            /* Discard the failed interval; resume timing at the next valid sample. */
            last_cycle = DWT->CYCCNT;
        }
        HAL_Delay(10);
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
