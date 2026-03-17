/* USER CODE BEGIN Header */
/**
  ******************************************************************************
  * @file    soil_adc.c
  * @brief   土壤湿度 ADC 采集驱动实现（ADC1 + TIM3 触发）。
  ******************************************************************************
  */
/* USER CODE END Header */
#include "soil_adc.h"
#include "adc.h"
#include "tim.h"

// 土壤湿度 ADC 原始值（DMA 写入）
static volatile uint16_t g_soil_adc_raw = 0U;

void SoilAdc_Init(void){
  // 流程：可选校准（当前不在任务中阻塞执行）
  // 不在任务中做阻塞校准，若需要可在系统初始化阶段校准
}

void SoilAdc_Start(void){
  // 流程：启动 ADC1 DMA -> 启动 TIM3 触发
  // 启动 ADC1 DMA，采样长度为 1
  (void)HAL_ADC_Start_DMA(&hadc1, (uint32_t *)&g_soil_adc_raw, 1U);
  // 启动 TIM3 触发 ADC 采样
  (void)HAL_TIM_Base_Start(&htim3);
}

uint16_t SoilAdc_GetRaw(void){
  // 流程：返回 DMA 最新值
  // 返回最新原始值
  return (uint16_t)g_soil_adc_raw;
}

uint8_t SoilAdc_GetPercent(void){
  // 流程：限幅 -> 计算百分比 -> 返回整数
  uint32_t raw = g_soil_adc_raw; // 原始值
  uint32_t percent = 0U;         // 百分比结果

  // 约束原始值范围（干燥=4096，湿=0）
  if (raw > 4096U){
    raw = 4096U;
  }

  // 百分比计算：湿度 = (4096 - raw) / 4096 * 100
  percent = (4096U - raw) * 100U / 4096U;
  if (percent > 100U){
    percent = 100U;
  }
  return (uint8_t)percent;
}
