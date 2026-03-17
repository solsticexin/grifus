/* USER CODE BEGIN Header */
/**
  ******************************************************************************
  * @file    st7735.h
  * @brief   ST7735 显示屏驱动接口（128x160，黑底白字）。
  ******************************************************************************
  */
/* USER CODE END Header */
#ifndef __ST7735_H
#define __ST7735_H

#include <stdint.h>

// 颜色定义（RGB565）
#define ST7735_COLOR_BLACK   (0x0000U) // 黑色
#define ST7735_COLOR_WHITE   (0xFFFFU) // 白色

// 初始化 ST7735 显示屏
void ST7735_Init(void);
// 全屏填充颜色
void ST7735_FillScreen(uint16_t color);
// 显示传感器数据（温度/湿度/土壤/光照）
void ST7735_ShowSensorData(uint8_t t_int,
                           uint8_t t_dec,
                           uint8_t h_int,
                           uint8_t h_dec,
                           uint8_t soil_pct,
                           uint16_t lux);

#endif /* __ST7735_H */
