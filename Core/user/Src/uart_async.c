/* USER CODE BEGIN Header */
/**
  ******************************************************************************
  * @file    uart_async.c
  * @brief   UART 异步非阻塞发送实现（DMA，单缓冲）。
  ******************************************************************************
  */
/* USER CODE END Header */
#include "uart_async.h"
#include "usart.h"
#include <string.h>

// 发送缓冲区大小
#define UART_ASYNC_TX_BUF_SIZE  (128U)

// USART1 发送缓冲区
static uint8_t g_uart1_tx_buf[UART_ASYNC_TX_BUF_SIZE];

bool UartAsync_TrySend(UART_HandleTypeDef *huart, const char *str){
  // 流程：参数检查 -> 状态检查 -> 拷贝缓冲 -> DMA 发送
  size_t len = 0U; // 字符串长度

  // 基本参数检查
  if (huart == NULL || str == NULL){
    return false;
  }

  // 当前实现只支持 USART1
  if (huart->Instance != USART1){
    return false;
  }

  // 若正在发送则直接返回（非阻塞）
  if ((HAL_UART_GetState(huart) & HAL_UART_STATE_BUSY_TX) != 0U){
    return false;
  }

  // 拷贝到静态缓冲区，避免 DMA 访问无效内存
  len = strnlen(str, UART_ASYNC_TX_BUF_SIZE - 1U);
  (void)memcpy(g_uart1_tx_buf, str, len);

  // 异步 DMA 发送
  if (HAL_UART_Transmit_DMA(huart, g_uart1_tx_buf, (uint16_t)len) != HAL_OK){
    return false;
  }

  return true;
}
