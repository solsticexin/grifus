/* USER CODE BEGIN Header */
/**
  ******************************************************************************
  * @file    bh1750.h
  * @brief   BH1750 光照传感器驱动接口（地址接地：0x23）。
  ******************************************************************************
  */
/* USER CODE END Header */
#ifndef __BH1750_H
#define __BH1750_H

#include "stm32f1xx_hal.h"
#include <stdbool.h>
#include <stdint.h>

// 使用流程：AsyncInit -> 任务周期调用 AsyncRequestMeasure + AsyncProcess -> TryGetLux 获取结果
// 初始化 BH1750（异步非阻塞，内部状态机，使用 I2C1 DMA）
void BH1750_AsyncInit(void);
// 请求一次测量（异步非阻塞，由任务触发）
void BH1750_AsyncRequestMeasure(void);
// 处理状态机（在任务循环中调用，非阻塞）
void BH1750_AsyncProcess(void);
// 获取最新光照值（若有新值则返回 true）
bool BH1750_TryGetLux(uint16_t *lux);

#endif /* __BH1750_H */
