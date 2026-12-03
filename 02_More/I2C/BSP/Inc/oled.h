/**
 * @file    oled.h
 * @brief   128x64 I2C OLED (SSD1306/SH1106) HAL 驱动头文件
 */
#ifndef __OLED_H__
#define __OLED_H__

#ifdef __cplusplus
extern "C" {
#endif

#include "main.h"

#define OLED_WIDTH          (128U)
#define OLED_HEIGHT         (64U)
#define OLED_PAGES          (8U)

/* HAL I2C 7位地址左移 1 位 */
#define OLED_ADDR_PRIMARY   ((uint16_t)(0x3CU << 1))
#define OLED_ADDR_SECONDARY ((uint16_t)(0x3DU << 1))

/* 0.96寸 SSD1306 默认为 0U；若使用 1.3寸 SH1106 屏幕出现左侧偏移请改为 2U */
#define OLED_COL_OFFSET     (0U)
#define OLED_I2C_TIMEOUT_MS (100U)

typedef struct {
    I2C_HandleTypeDef *hi2c;
    uint16_t dev_addr;
    uint8_t ready;
    uint8_t gram[OLED_PAGES][OLED_WIDTH];
} OLED_Handle_t;

HAL_StatusTypeDef OLED_Init(OLED_Handle_t *dev, I2C_HandleTypeDef *hi2c);
void OLED_ClearBuffer(OLED_Handle_t *dev);
void OLED_DrawHLine(OLED_Handle_t *dev, uint8_t x, uint8_t y, uint8_t len);
void OLED_DrawChar6x8(OLED_Handle_t *dev, uint8_t page, uint8_t x, char ch);
void OLED_DrawString6x8(OLED_Handle_t *dev, uint8_t page, uint8_t x, const char *str);
HAL_StatusTypeDef OLED_Refresh(OLED_Handle_t *dev);

#ifdef __cplusplus
}
#endif

#endif /* __OLED_H__ */
