/* USER CODE BEGIN Header */
/**
  ******************************************************************************
  * @file    uart_async.h
  * @brief   UART 异步非阻塞发送接口（DMA）。
  ******************************************************************************
  */
/* USER CODE END Header */
#ifndef __UART_ASYNC_H
#define __UART_ASYNC_H

#include "stm32f1xx_hal.h"
#include <stdbool.h>
#include <stdint.h>

// 使用流程：准备字符串 -> 调用 TrySend（忙则丢弃）
// 尝试异步发送字符串（忙则丢弃，非阻塞）
bool UartAsync_TrySend(UART_HandleTypeDef *huart, const char *str);

#endif /* __UART_ASYNC_H */
