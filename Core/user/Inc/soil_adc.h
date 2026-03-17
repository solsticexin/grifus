/* USER CODE BEGIN Header */
/**
  ******************************************************************************
  * @file    soil_adc.h
  * @brief   土壤湿度 ADC 采集驱动接口（ADC1 + TIM3 触发）。
  ******************************************************************************
  */
/* USER CODE END Header */
#ifndef __SOIL_ADC_H
#define __SOIL_ADC_H

#include <stdint.h>

// 使用流程：Init -> Start -> 周期读取 Raw/Percent
// 初始化土壤湿度 ADC 驱动（必要时做校准）
void SoilAdc_Init(void);
// 启动 ADC1 + TIM3 触发采样
void SoilAdc_Start(void);
// 读取原始 ADC 值
uint16_t SoilAdc_GetRaw(void);
// 读取湿度百分比（0-100，整数）
uint8_t SoilAdc_GetPercent(void);

#endif /* __SOIL_ADC_H */
