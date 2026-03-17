/* USER CODE BEGIN Header */
/**
  ******************************************************************************
  * @file    dht11.c
  * @brief   DHT11 驱动实现（单总线、阻塞式）。
  ******************************************************************************
  */
/* USER CODE END Header */
#include "dht11.h"
#include "main.h"

// 初始化 DWT 计数器，用于微秒级延时
static void DHT11_DWT_Init(void){
  // 流程：开启 DWT 计数器 -> 清零计数
  CoreDebug->DEMCR |= CoreDebug_DEMCR_TRCENA_Msk;
  DWT->CYCCNT = 0;
  DWT->CTRL |= DWT_CTRL_CYCCNTENA_Msk;
}

// 使用 DWT 实现微秒延时
static void DHT11_DelayUs(uint32_t us){
  // 流程：记录起始计数 -> 计算目标周期 -> 忙等
  uint32_t start = DWT->CYCCNT; // 起始计数
  uint32_t cycles = (SystemCoreClock / 1000000U) * us; // 目标周期数
  while ((DWT->CYCCNT - start) < cycles){
    __NOP();
  }
}

// 线路输出模式（开漏）
static void DHT11_PinOutput(void){
  // 流程：配置 GPIO 为开漏输出
  GPIO_InitTypeDef GPIO_InitStruct = {0};
  GPIO_InitStruct.Pin = DHT11_PIN_Pin;
  GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_OD;
  GPIO_InitStruct.Pull = GPIO_NOPULL;
  GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
  HAL_GPIO_Init(DHT11_PIN_GPIO_Port, &GPIO_InitStruct);
}

// 线路输入模式（上拉）
static void DHT11_PinInput(void){
  // 流程：配置 GPIO 为上拉输入
  GPIO_InitTypeDef GPIO_InitStruct = {0};
  GPIO_InitStruct.Pin = DHT11_PIN_Pin;
  GPIO_InitStruct.Mode = GPIO_MODE_INPUT;
  GPIO_InitStruct.Pull = GPIO_PULLUP;
  HAL_GPIO_Init(DHT11_PIN_GPIO_Port, &GPIO_InitStruct);
}

void DHT11_Init(void){
  // 流程：初始化 DWT -> 设置引脚输出 -> 拉高总线
  DHT11_DWT_Init();
  DHT11_PinOutput();
  HAL_GPIO_WritePin(DHT11_PIN_GPIO_Port, DHT11_PIN_Pin, GPIO_PIN_SET);
}

// 等待引脚到达指定电平，超时返回 false
static bool DHT11_WaitForLevel(GPIO_PinState level, uint32_t timeout_us){
  // 流程：循环读取引脚电平 -> 超时返回
  uint32_t start = DWT->CYCCNT; // 起始计数
  uint32_t cycles = (SystemCoreClock / 1000000U) * timeout_us; // 超时周期
  while ((DWT->CYCCNT - start) < cycles){
    if (HAL_GPIO_ReadPin(DHT11_PIN_GPIO_Port, DHT11_PIN_Pin) == level){
      return true;
    }
  }
  return false;
}

bool DHT11_Read(DHT11_Data *out){
  // 流程：发送起始信号 -> 等待响应 -> 读取 40 位 -> 校验 -> 输出
  uint8_t data[5] = {0}; // 接收缓冲区
  uint8_t bit = 0;       // 位索引
  uint8_t idx = 0;       // 字节索引

  if (out == NULL){
    return false;
  }

  // 主机起始信号：拉低至少 18ms
  DHT11_PinOutput();
  HAL_GPIO_WritePin(DHT11_PIN_GPIO_Port, DHT11_PIN_Pin, GPIO_PIN_RESET);
  HAL_Delay(20);
  HAL_GPIO_WritePin(DHT11_PIN_GPIO_Port, DHT11_PIN_Pin, GPIO_PIN_SET);
  DHT11_DelayUs(30);

  // 切换为输入等待 DHT11 响应
  DHT11_PinInput();

  if (!DHT11_WaitForLevel(GPIO_PIN_RESET, 100)){
    return false;
  }
  if (!DHT11_WaitForLevel(GPIO_PIN_SET, 100)){
    return false;
  }
  if (!DHT11_WaitForLevel(GPIO_PIN_RESET, 100)){
    return false;
  }

  // 读取 40 位数据（5 字节）
  for (idx = 0; idx < 5; idx++){
    for (bit = 0; bit < 8; bit++){
      if (!DHT11_WaitForLevel(GPIO_PIN_SET, 70)){
        return false;
      }
      DHT11_DelayUs(40);
      data[idx] <<= 1;
      if (HAL_GPIO_ReadPin(DHT11_PIN_GPIO_Port, DHT11_PIN_Pin) == GPIO_PIN_SET){
        data[idx] |= 1U;
      }
      if (!DHT11_WaitForLevel(GPIO_PIN_RESET, 70)){
        return false;
      }
    }
  }

  // 校验和校验
  if (((uint8_t)(data[0] + data[1] + data[2] + data[3])) != data[4]){
    return false;
  }

  // 输出结果
  out->humidity_int = data[0];
  out->humidity_dec = data[1];
  out->temperature_int = data[2];
  out->temperature_dec = data[3];
  return true;
}
