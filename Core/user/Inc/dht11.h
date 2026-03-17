/* USER CODE BEGIN Header */
/**
  ******************************************************************************
  * @file    dht11.h
  * @brief   DHT11 驱动接口声明。
  ******************************************************************************
  */
/* USER CODE END Header */
#ifndef __DHT11_H
#define __DHT11_H

#include "stm32f1xx_hal.h"
#include <stdbool.h>
#include <stdint.h>

// DHT11 数据结构（整数部分与小数部分）
typedef struct{
  uint8_t humidity_int;     // 湿度整数部分
  uint8_t humidity_dec;     // 湿度小数部分
  uint8_t temperature_int;  // 温度整数部分
  uint8_t temperature_dec;  // 温度小数部分
} DHT11_Data;

// 初始化 DHT11（配置引脚与计时器）
void DHT11_Init(void);
// 读取一次 DHT11 数据（阻塞式）
bool DHT11_Read(DHT11_Data *out);

#endif /* __DHT11_H */
