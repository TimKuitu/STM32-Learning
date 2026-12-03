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
#include "gpio.h"

/* Private includes ----------------------------------------------------------*/
/* USER CODE BEGIN Includes */
#include <stdio.h>
#include "mpu6050.h"
#include "oled.h"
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
static OLED_Handle_t g_oled;
static MPU6050_Handle_t g_mpu;
volatile uint8_t g_mpu_who_am_i = 0U;
volatile MPU6050_RawData_t g_mpu_data = {0};
/* USER CODE END PV */

/* Private function prototypes -----------------------------------------------*/
void SystemClock_Config(void);
/* USER CODE BEGIN PFP */

/* USER CODE END PFP */

/* Private user code ---------------------------------------------------------*/
/* USER CODE BEGIN 0 */
static void FormatAccelLine(char* buf, size_t size, const char* label, int16_t raw) {
    int32_t centi_g = ((int32_t)raw * 100 + ((raw >= 0) ? 8192 : -8192)) / 16384;
    char sign = (centi_g < 0) ? '-' : '+';
    int32_t abs_cg = (centi_g < 0) ? -centi_g : centi_g;
    char val_buf[16];

    (void)snprintf(val_buf, sizeof(val_buf), "%c%ld.%02ld", sign, (long)(abs_cg / 100), (long)(abs_cg % 100));
    (void)snprintf(buf, size, "%s: %+6d %6sg", label, (int)raw, val_buf);
}

static void FormatGyroLine(char* buf, size_t size, const char* label, int16_t raw) {
    int32_t deci_dps = ((int32_t)raw * 10 + ((raw >= 0) ? 65 : -65)) / 131;
    char sign = (deci_dps < 0) ? '-' : '+';
    int32_t abs_dd = (deci_dps < 0) ? -deci_dps : deci_dps;
    char val_buf[16];

    (void)snprintf(val_buf, sizeof(val_buf), "%c%ld.%ld", sign, (long)(abs_dd / 10), (long)(abs_dd % 10));
    (void)snprintf(buf, size, "%s: %+6d %6sd/s", label, (int)raw, val_buf);
}

static void OLED_ShowBootScreen(const MPU6050_Handle_t* mpu, HAL_StatusTypeDef status) {
    char line[32];

    OLED_ClearBuffer(&g_oled);
    OLED_DrawString6x8(&g_oled, 0U, 0U, "MPU6050 + OLED");
    OLED_DrawString6x8(&g_oled, 1U, 0U, "F407VET6 I2C1/I2C2");
    OLED_DrawHLine(&g_oled, 0U, 19U, OLED_WIDTH);

    if (mpu->dev_addr != 0U) {
        (void)snprintf(line, sizeof(line), "WHO_AM_I : 0x%02X", (unsigned int)mpu->who_am_i);
        OLED_DrawString6x8(&g_oled, 3U, 0U, line);
        (void)snprintf(line, sizeof(line), "I2C1 Addr: 0x%02X", (unsigned int)(mpu->dev_addr >> 1));
        OLED_DrawString6x8(&g_oled, 4U, 0U, line);
    } else {
        OLED_DrawString6x8(&g_oled, 3U, 0U, "WHO_AM_I : NACK");
        OLED_DrawString6x8(&g_oled, 4U, 0U, "I2C1 Addr: NONE");
    }

    if ((status == HAL_OK) && (mpu->who_am_i == MPU6050_WHO_AM_I_EXPECTED)) {
        OLED_DrawString6x8(&g_oled, 6U, 0U, "Status   : OK");
    } else if (status == HAL_OK) {
        OLED_DrawString6x8(&g_oled, 6U, 0U, "Status   : OK(CMP)");
    } else {
        OLED_DrawString6x8(&g_oled, 6U, 0U, "Status   : INIT ERR");
    }

    (void)OLED_Refresh(&g_oled);
}

static void OLED_ShowSensorScreen(const MPU6050_Handle_t* mpu,
                                  const MPU6050_RawData_t* data,
                                  HAL_StatusTypeDef read_status) {
    char line[32];

    OLED_ClearBuffer(&g_oled);

    /* Page 0~1: 双色屏顶部黄色区域，固定保留 WHO_AM_I 与温度/量程信息 */
    if ((mpu->initialized != 0U) && (read_status == HAL_OK)) {
        (void)snprintf(line, sizeof(line), "MPU6050 WHO:0x%02X OK", (unsigned int)mpu->who_am_i);
    } else if (mpu->initialized == 0U) {
        (void)snprintf(line, sizeof(line), "MPU6050 WHO:0x%02X NO", (unsigned int)mpu->who_am_i);
    } else {
        (void)snprintf(line, sizeof(line), "MPU6050 WHO:0x%02X ER", (unsigned int)mpu->who_am_i);
    }
    OLED_DrawString6x8(&g_oled, 0U, 0U, line);

    if ((mpu->initialized != 0U) && (read_status == HAL_OK) && (data != NULL)) {
        int32_t deci_c = (int32_t)MPU6050_TempToDeciC(data->temp_raw);
        char sign = (deci_c < 0) ? '-' : '+';
        int32_t abs_dc = (deci_c < 0) ? -deci_c : deci_c;

        (void)snprintf(line,
                       sizeof(line),
                       "T:%c%ld.%ldC  2g/250dps",
                       sign,
                       (long)(abs_dc / 10),
                       (long)(abs_dc % 10));
        OLED_DrawString6x8(&g_oled, 1U, 0U, line);

        /* Page 2~7: 六轴实时数值，每行固定 1 轴，直接覆写无闪烁 */
        FormatAccelLine(line, sizeof(line), "ax", data->ax);
        OLED_DrawString6x8(&g_oled, 2U, 0U, line);
        FormatAccelLine(line, sizeof(line), "ay", data->ay);
        OLED_DrawString6x8(&g_oled, 3U, 0U, line);
        FormatAccelLine(line, sizeof(line), "az", data->az);
        OLED_DrawString6x8(&g_oled, 4U, 0U, line);

        FormatGyroLine(line, sizeof(line), "gx", data->gx);
        OLED_DrawString6x8(&g_oled, 5U, 0U, line);
        FormatGyroLine(line, sizeof(line), "gy", data->gy);
        OLED_DrawString6x8(&g_oled, 6U, 0U, line);
        FormatGyroLine(line, sizeof(line), "gz", data->gz);
        OLED_DrawString6x8(&g_oled, 7U, 0U, line);
    } else {
        OLED_DrawString6x8(&g_oled, 1U, 0U, "Check I2C1 PB6/PB7");
        OLED_DrawString6x8(&g_oled,
                           3U,
                           0U,
                           (mpu->initialized == 0U) ? "MPU6050 Not Ready" : "MPU6050 Read Error");
        OLED_DrawString6x8(&g_oled, 5U, 0U, "Retrying I2C1...");
    }

    (void)OLED_Refresh(&g_oled);
}

static HAL_StatusTypeDef I2C1_RecoverAndReinitMPU(void) {
    (void)HAL_I2C_DeInit(&hi2c1);
    MX_I2C1_Init();
    HAL_Delay(10U);

    HAL_StatusTypeDef status = MPU6050_Init(&g_mpu, &hi2c1);
    g_mpu_who_am_i = g_mpu.who_am_i;
    return status;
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
    MX_I2C2_Init();
    /* USER CODE BEGIN 2 */
    HAL_Delay(100U);
    (void)OLED_Init(&g_oled, &hi2c2);

    HAL_StatusTypeDef mpu_init_status = MPU6050_Init(&g_mpu, &hi2c1);
    g_mpu_who_am_i = g_mpu.who_am_i;

    OLED_ShowBootScreen(&g_mpu, mpu_init_status);
    HAL_Delay(1500U);

    uint8_t i2c_err_cnt = 0U;
    /* USER CODE END 2 */

    /* Infinite loop */
    /* USER CODE BEGIN WHILE */
    while (1) {
        /* USER CODE END WHILE */

        /* USER CODE BEGIN 3 */
        if (g_mpu.initialized == 0U) {
            OLED_ShowSensorScreen(&g_mpu, NULL, HAL_ERROR);
            HAL_Delay(500U);
            (void)I2C1_RecoverAndReinitMPU();
        } else {
            MPU6050_RawData_t raw = {0};
            HAL_StatusTypeDef status = MPU6050_ReadRaw(&g_mpu, &raw);
            if (status == HAL_OK) {
                i2c_err_cnt = 0U;
                g_mpu_data.ax = raw.ax;
                g_mpu_data.ay = raw.ay;
                g_mpu_data.az = raw.az;
                g_mpu_data.temp_raw = raw.temp_raw;
                g_mpu_data.gx = raw.gx;
                g_mpu_data.gy = raw.gy;
                g_mpu_data.gz = raw.gz;
                OLED_ShowSensorScreen(&g_mpu, &raw, HAL_OK);
            } else {
                i2c_err_cnt++;
                OLED_ShowSensorScreen(&g_mpu, &raw, HAL_ERROR);
                if (i2c_err_cnt >= 5U) {
                    (void)I2C1_RecoverAndReinitMPU();
                    i2c_err_cnt = 0U;
                }
            }
            HAL_Delay(20U);
        }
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
