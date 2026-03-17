/* USER CODE BEGIN Header */
/**
  ******************************************************************************
  * File Name          : freertos.c
  * Description        : Code for freertos applications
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
#include "FreeRTOS.h"
#include "task.h"
#include "main.h"
#include "cmsis_os.h"

/* Private includes ----------------------------------------------------------*/
/* USER CODE BEGIN Includes */
#include "i2c.h" // I2C 句柄声明
#include "usart.h" // UART 句柄声明
#include "uart_async.h" // UART 异步发送
#include <stdio.h> // snprintf
#include <string.h> // 字符串处理
#include <stdlib.h> // 简单数字转换
#include "dht11.h" // DHT11 驱动
#include "bh1750.h" // BH1750 驱动
#include "soil_adc.h" // 土壤湿度 ADC 驱动
#include "st7735.h" // ST7735 显示驱动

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
/* USER CODE BEGIN Variables */
// 传感器数据全局缓存（供显示任务读取）
static volatile uint8_t g_temp_int = 0U;   // 温度整数部分
static volatile uint8_t g_temp_dec = 0U;   // 温度小数部分
static volatile uint8_t g_hum_int = 0U;    // 湿度整数部分
static volatile uint8_t g_hum_dec = 0U;    // 湿度小数部分
static volatile uint8_t g_soil_pct = 0U;   // 土壤湿度百分比
static volatile uint16_t g_lux = 0U;       // 光照强度（lux）

// 执行器状态缓存（0=关，1=开）
static volatile uint8_t g_water_state = 0U;  // 水泵状态
static volatile uint8_t g_light_state = 0U;  // 灯光状态
static volatile uint8_t g_fan_state = 0U;    // 风扇状态
static volatile uint8_t g_buzzer_state = 0U; // 蜂鸣器状态

// UART 接收环形缓冲区
#define UART_RX_BUF_SIZE (256U) // 接收缓冲区大小
static volatile uint8_t g_uart_rx_buf[UART_RX_BUF_SIZE]; // 环形缓冲区
static volatile uint16_t g_uart_rx_head = 0U; // 写入指针
static volatile uint16_t g_uart_rx_tail = 0U; // 读取指针
static uint8_t g_uart_rx_byte = 0U; // 单字节接收缓存

// 控制指令结构体
typedef enum{
  ACT_TARGET_WATER = 0U, // 水泵
  ACT_TARGET_LIGHT,      // 灯光
  ACT_TARGET_FAN,        // 风扇
  ACT_TARGET_BUZZER      // 蜂鸣器
} ActuatorTarget;        // 执行器目标类型

typedef enum{
  ACT_ACTION_ON = 0U,    // 打开
  ACT_ACTION_OFF,        // 关闭
  ACT_ACTION_PULSE       // 脉冲
} ActuatorAction;        // 执行动作类型

typedef struct{
  ActuatorTarget target; // 目标
  ActuatorAction action; // 动作
  uint32_t time_s;       // 脉冲时间（秒）
  uint8_t valid;         // 有效标志
} ActuatorCommand;       // 执行器命令结构体

static volatile ActuatorCommand g_cmd = {0U, 0U, 0U, 0U}; // 最新命令缓存

/* USER CODE END Variables */
/* Definitions for dht11_task */
osThreadId_t dht11_taskHandle;
const osThreadAttr_t dht11_task_attributes = {
  .name = "dht11_task",
  .stack_size = 128 * 4,
  .priority = (osPriority_t) osPriorityNormal,
};
/* Definitions for bh1750_task */
osThreadId_t bh1750_taskHandle;
const osThreadAttr_t bh1750_task_attributes = {
  .name = "bh1750_task",
  .stack_size = 128 * 4,
  .priority = (osPriority_t) osPriorityLow,
};
/* Definitions for soil_task */
osThreadId_t soil_taskHandle;
const osThreadAttr_t soil_task_attributes = {
  .name = "soil_task",
  .stack_size = 128 * 4,
  .priority = (osPriority_t) osPriorityLow,
};
/* Definitions for st7735_task */
osThreadId_t st7735_taskHandle;
const osThreadAttr_t st7735_task_attributes = {
  .name = "st7735_task",
  .stack_size = 128 * 4,
  .priority = (osPriority_t) osPriorityLow,
};
/* Definitions for rx_message_task */
osThreadId_t rx_message_taskHandle;
const osThreadAttr_t rx_message_task_attributes = {
  .name = "rx_message_task",
  .stack_size = 128 * 4,
  .priority = (osPriority_t) osPriorityLow,
};
/* Definitions for tx_message_task */
osThreadId_t tx_message_taskHandle;
const osThreadAttr_t tx_message_task_attributes = {
  .name = "tx_message_task",
  .stack_size = 128 * 4,
  .priority = (osPriority_t) osPriorityLow,
};
/* Definitions for actuator_task */
osThreadId_t actuator_taskHandle;
const osThreadAttr_t actuator_task_attributes = {
  .name = "actuator_task",
  .stack_size = 128 * 4,
  .priority = (osPriority_t) osPriorityLow,
};

/* Private function prototypes -----------------------------------------------*/
/* USER CODE BEGIN FunctionPrototypes */
// 解析紧凑 JSON 命令帧
static void ParseCmdJson(const char *json);
// 从环形缓冲区取一个字节
static int UartRx_PopByte(uint8_t *out);
// 将执行器状态写入 GPIO
static void Actuator_ApplyState(ActuatorTarget target, uint8_t state);

/* USER CODE END FunctionPrototypes */

void start_dht11_task(void *argument);
void start_bh1750_task(void *argument);
void start_soil_task(void *argument);
void start_st7735_task(void *argument);
void start_rx_message_task(void *argument);
void start_tx_message_task(void *argument);
void start_actuator_task(void *argument);

void MX_FREERTOS_Init(void); /* (MISRA C 2004 rule 8.1) */

/**
  * @brief  FreeRTOS initialization
  * @param  None
  * @retval None
  */
void MX_FREERTOS_Init(void) {
  /* USER CODE BEGIN Init */

  /* USER CODE END Init */

  /* USER CODE BEGIN RTOS_MUTEX */
  /* add mutexes, ... */
  /* USER CODE END RTOS_MUTEX */

  /* USER CODE BEGIN RTOS_SEMAPHORES */
  /* add semaphores, ... */
  /* USER CODE END RTOS_SEMAPHORES */

  /* USER CODE BEGIN RTOS_TIMERS */
  /* start timers, add new ones, ... */
  /* USER CODE END RTOS_TIMERS */

  /* USER CODE BEGIN RTOS_QUEUES */
  /* add queues, ... */
  /* USER CODE END RTOS_QUEUES */

  /* Create the thread(s) */
  /* creation of dht11_task */
  dht11_taskHandle = osThreadNew(start_dht11_task, NULL, &dht11_task_attributes);

  /* creation of bh1750_task */
  bh1750_taskHandle = osThreadNew(start_bh1750_task, NULL, &bh1750_task_attributes);

  /* creation of soil_task */
  soil_taskHandle = osThreadNew(start_soil_task, NULL, &soil_task_attributes);

  /* creation of st7735_task */
  st7735_taskHandle = osThreadNew(start_st7735_task, NULL, &st7735_task_attributes);

  /* creation of rx_message_task */
  rx_message_taskHandle = osThreadNew(start_rx_message_task, NULL, &rx_message_task_attributes);

  /* creation of tx_message_task */
  tx_message_taskHandle = osThreadNew(start_tx_message_task, NULL, &tx_message_task_attributes);

  /* creation of actuator_task */
  actuator_taskHandle = osThreadNew(start_actuator_task, NULL, &actuator_task_attributes);

  /* USER CODE BEGIN RTOS_THREADS */
  /* add threads, ... */
  /* USER CODE END RTOS_THREADS */

  /* USER CODE BEGIN RTOS_EVENTS */
  /* add events, ... */
  /* USER CODE END RTOS_EVENTS */

}

/* USER CODE BEGIN Header_start_dht11_task */
/**
  * @brief  Function implementing the dht11_task thread.
  * @param  argument: Not used
  * @retval None
  */
/* USER CODE END Header_start_dht11_task */
void start_dht11_task(void *argument)
{
  /* USER CODE BEGIN start_dht11_task */
  // 流程：初始化传感器 -> 周期读取 -> 异步串口打印
  DHT11_Data dht11_data = {0}; // DHT11 数据缓存
  char uart_buf[96]; // 串口输出缓冲区
  DHT11_Init();
  /* Infinite loop */
  for(;;)
  {
    (void)DHT11_Read(&dht11_data);
    // 更新全局缓存（供显示任务使用）
    g_temp_int = dht11_data.temperature_int;
    g_temp_dec = dht11_data.temperature_dec;
    g_hum_int = dht11_data.humidity_int;
    g_hum_dec = dht11_data.humidity_dec;
    // 串口输出 DHT11 数据（异步非阻塞）
    (void)snprintf(uart_buf, sizeof(uart_buf),
                   "DHT11 H=%u.%u T=%u.%u\r\n",
                   dht11_data.humidity_int,
                   dht11_data.humidity_dec,
                   dht11_data.temperature_int,
                   dht11_data.temperature_dec);
    (void)UartAsync_TrySend(&huart1, uart_buf);
    osDelay(2000);
  }
  /* USER CODE END start_dht11_task */
}

/* USER CODE BEGIN Header_start_bh1750_task */
/**
* @brief Function implementing the bh1750_task thread.
* @param argument: Not used
* @retval None
*/
/* USER CODE END Header_start_bh1750_task */
void start_bh1750_task(void *argument)
{
  /* USER CODE BEGIN start_bh1750_task */
  // 流程：初始化 -> 1 秒请求一次测量 -> 轮询结果 -> 串口打印
  uint16_t lux = 0; // 光照强度（lux）
  char uart_buf[64]; // 串口输出缓冲区
  // 初始化 BH1750（异步非阻塞，使用 I2C1 DMA）
  BH1750_AsyncInit();
  /* Infinite loop */
  for(;;)
  {
    // 每 1 秒采集一次光照
    BH1750_AsyncRequestMeasure();
    BH1750_AsyncProcess();
    if (BH1750_TryGetLux(&lux))
    {
      // 更新全局缓存（供显示任务使用）
      g_lux = lux;
      // 串口输出 BH1750 数据（异步非阻塞）
      (void)snprintf(uart_buf, sizeof(uart_buf), "BH1750 Lux=%u\r\n", lux);
      (void)UartAsync_TrySend(&huart1, uart_buf);
    }
    osDelay(1000);
  }
  /* USER CODE END start_bh1750_task */
}

/* USER CODE BEGIN Header_start_soil_task */
/**
* @brief Function implementing the soil_task thread.
* @param argument: Not used
* @retval None
*/
/* USER CODE END Header_start_soil_task */
void start_soil_task(void *argument)
{
  /* USER CODE BEGIN start_soil_task */
  // 流程：启动 ADC+TIM3 -> 周期读取 -> 串口打印
  uint16_t soil_raw = 0;   // 原始 ADC 值
  uint8_t soil_pct = 0;    // 湿度百分比（整数）
  char uart_buf[64];       // 串口输出缓冲区
  // 初始化并启动土壤湿度 ADC 采样
  SoilAdc_Init();
  SoilAdc_Start();
  /* Infinite loop */
  for(;;)
  {
    // 每 1 秒读取一次采样结果
    soil_raw = SoilAdc_GetRaw();
    soil_pct = SoilAdc_GetPercent();
    // 更新全局缓存（供显示任务使用）
    g_soil_pct = soil_pct;
    // 串口输出土壤湿度数据（异步非阻塞）
    (void)snprintf(uart_buf, sizeof(uart_buf),
                   "SOIL RAW=%u PCT=%u%%\r\n",
                   soil_raw, soil_pct);
    (void)UartAsync_TrySend(&huart1, uart_buf);
    osDelay(1000);
  }
  /* USER CODE END start_soil_task */
}

/* USER CODE BEGIN Header_start_st7735_task */
/**
* @brief Function implementing the st7735_task thread.
* @param argument: Not used
* @retval None
*/
/* USER CODE END Header_start_st7735_task */
void start_st7735_task(void *argument)
{
  /* USER CODE BEGIN start_st7735_task */
  // 流程：初始化显示 -> 周期刷新数据 -> 输出心跳
  char uart_buf[64]; // 串口输出缓冲区
  // 初始化显示屏
  ST7735_Init();
  /* Infinite loop */
  for(;;)
  {
    // 刷新显示数据（黑底白字）
    ST7735_ShowSensorData((uint8_t)g_temp_int,
                          (uint8_t)g_temp_dec,
                          (uint8_t)g_hum_int,
                          (uint8_t)g_hum_dec,
                          (uint8_t)g_soil_pct,
                          (uint16_t)g_lux);
    // 串口输出任务心跳（异步非阻塞）
    (void)snprintf(uart_buf, sizeof(uart_buf), "ST7735 task alive\r\n");
    (void)UartAsync_TrySend(&huart1, uart_buf);
    osDelay(1000);
  }
  /* USER CODE END start_st7735_task */
}

/* USER CODE BEGIN Header_start_rx_message_task */
/**
* @brief Function implementing the rx_message_task thread.
* @param argument: Not used
* @retval None
*/
/* USER CODE END Header_start_rx_message_task */
void start_rx_message_task(void *argument)
{
  /* USER CODE BEGIN start_rx_message_task */
  // 流程：启动 UART 接收 -> 拼帧 -> 解析 JSON
  uint8_t ch = 0U;              // 接收字节
  char frame_buf[256];          // 帧缓冲区
  uint16_t frame_len = 0U;      // 当前帧长度
  static uint8_t uart_started = 0U; // 接收启动标志
  // 启动 UART 非阻塞接收（中断方式）
  if (uart_started == 0U){
    (void)HAL_UART_Receive_IT(&huart1, &g_uart_rx_byte, 1U);
    uart_started = 1U;
  }
  /* Infinite loop */
  for(;;)
  {
    // 不阻塞读取环形缓冲区
    while (UartRx_PopByte(&ch) == 1){
      if (ch == '\r'){
        continue;
      }
      if (frame_len < (uint16_t)(sizeof(frame_buf) - 1U)){
        frame_buf[frame_len++] = (char)ch;
      }
      // 收到结束符或右花括号即认为一帧结束
      if (ch == '\n' || ch == '}'){
        frame_buf[frame_len] = '\0';
        ParseCmdJson(frame_buf);
        frame_len = 0U;
      }
    }
    osDelay(5);
  }
  /* USER CODE END start_rx_message_task */
}

/* USER CODE BEGIN Header_start_tx_message_task */
/**
* @brief Function implementing the tx_message_task thread.
* @param argument: Not used
* @retval None
*/
/* USER CODE END Header_start_tx_message_task */
void start_tx_message_task(void *argument)
{
  /* USER CODE BEGIN start_tx_message_task */
  // 流程：周期拼接数据帧 -> 异步串口发送
  char uart_buf[256]; // 串口发送缓冲区
  /* Infinite loop */
  for(;;)
  {
    (void)snprintf(uart_buf, sizeof(uart_buf),
                   "{\"type\":\"data\",\"temp\":%u,\"humi\":%u,"
                   "\"soil\":%u,\"lux\":%u,\"water\":%u,"
                   "\"light\":%u,\"fan\":%u,\"buzzer\":%u}\r\n",
                   (uint8_t)g_temp_int,
                   (uint8_t)g_hum_int,
                   (uint8_t)g_soil_pct,
                   (uint16_t)g_lux,
                   (uint8_t)g_water_state,
                   (uint8_t)g_light_state,
                   (uint8_t)g_fan_state,
                   (uint8_t)g_buzzer_state);
    (void)UartAsync_TrySend(&huart1, uart_buf);
    osDelay(1000);
  }
  /* USER CODE END start_tx_message_task */
}

/* USER CODE BEGIN Header_start_actuator_task */
/**
* @brief Function implementing the actuator_task thread.
* @param argument: Not used
* @retval None
*/
/* USER CODE END Header_start_actuator_task */
void start_actuator_task(void *argument)
{
  /* USER CODE BEGIN start_actuator_task */
  // 流程：轮询命令 -> 执行动作 -> 更新状态
  ActuatorCommand local_cmd; // 本地命令副本
  /* Infinite loop */
  for(;;)
  {
    if (g_cmd.valid != 0U){
      local_cmd = g_cmd;
      g_cmd.valid = 0U;
      if (local_cmd.action == ACT_ACTION_ON){
        Actuator_ApplyState(local_cmd.target, 1U);
      }else if (local_cmd.action == ACT_ACTION_OFF){
        Actuator_ApplyState(local_cmd.target, 0U);
      }else if (local_cmd.action == ACT_ACTION_PULSE){
        Actuator_ApplyState(local_cmd.target, 1U);
        if (local_cmd.time_s > 0U){
          osDelay((uint32_t)local_cmd.time_s * 1000U);
        }
        Actuator_ApplyState(local_cmd.target, 0U);
      }
    }
    osDelay(10);
  }
  /* USER CODE END start_actuator_task */
}

/* Private application code --------------------------------------------------*/
/* USER CODE BEGIN Application */
// UART 接收完成回调（仅入队，不做解析）
void HAL_UART_RxCpltCallback(UART_HandleTypeDef *huart){
  // 流程：判断 UART -> 写入环形缓冲 -> 重新启动接收
  uint16_t next = 0U;
  if (huart == NULL || huart->Instance != USART1){
    return;
  }
  next = (uint16_t)((g_uart_rx_head + 1U) % UART_RX_BUF_SIZE);
  if (next != g_uart_rx_tail){
    g_uart_rx_buf[g_uart_rx_head] = g_uart_rx_byte;
    g_uart_rx_head = next;
  }
  (void)HAL_UART_Receive_IT(&huart1, &g_uart_rx_byte, 1U);
}

// 从环形缓冲区取一个字节（无数据返回 0）
static int UartRx_PopByte(uint8_t *out){
  // 流程：判断是否为空 -> 取出并移动尾指针
  if (out == NULL){
    return 0;
  }
  if (g_uart_rx_head == g_uart_rx_tail){
    return 0;
  }
  *out = g_uart_rx_buf[g_uart_rx_tail];
  g_uart_rx_tail = (uint16_t)((g_uart_rx_tail + 1U) % UART_RX_BUF_SIZE);
  return 1;
}

// 根据目标更新 GPIO 与状态
static void Actuator_ApplyState(ActuatorTarget target, uint8_t state){
  // 流程：写 GPIO -> 更新状态缓存
  GPIO_PinState pin_state = (state != 0U) ? GPIO_PIN_SET : GPIO_PIN_RESET;
  if (target == ACT_TARGET_WATER){
    HAL_GPIO_WritePin(WOATER_PIN_GPIO_Port, WOATER_PIN_Pin, pin_state);
    g_water_state = state;
  }else if (target == ACT_TARGET_LIGHT){
    HAL_GPIO_WritePin(LIGHT_PIN_GPIO_Port, LIGHT_PIN_Pin, pin_state);
    g_light_state = state;
  }else if (target == ACT_TARGET_FAN){
    HAL_GPIO_WritePin(FAN_PIN_GPIO_Port, FAN_PIN_Pin, pin_state);
    g_fan_state = state;
  }else if (target == ACT_TARGET_BUZZER){
    HAL_GPIO_WritePin(BUZZER_PIN_GPIO_Port, BUZZER_PIN_Pin, pin_state);
    g_buzzer_state = state;
  }
}

// 解析紧凑 JSON 指令帧
static void ParseCmdJson(const char *json){
  // 流程：校验类型 -> 提取 target/action/time -> 写入命令缓存
  const char *p = NULL;
  char target[8] = {0}; // 目标字符串
  char action[8] = {0}; // 动作字符串
  uint32_t time_s = 0U; // 时间
  uint8_t i = 0U;

  if (json == NULL){
    return;
  }
  if (strstr(json, "\"type\":\"cmd\"") == NULL){
    return;
  }

  // 解析 target
  p = strstr(json, "\"target\":\"");
  if (p != NULL){
    p += 10;
    for (i = 0U; i < (uint8_t)(sizeof(target) - 1U); i++){
      if (p[i] == '\"' || p[i] == '\0'){
        break;
      }
      target[i] = p[i];
    }
    target[i] = '\0';
  }

  // 解析 action
  p = strstr(json, "\"action\":\"");
  if (p != NULL){
    p += 10;
    for (i = 0U; i < (uint8_t)(sizeof(action) - 1U); i++){
      if (p[i] == '\"' || p[i] == '\0'){
        break;
      }
      action[i] = p[i];
    }
    action[i] = '\0';
  }

  // 解析 time
  p = strstr(json, "\"time\":");
  if (p != NULL){
    p += 7;
    time_s = (uint32_t)strtoul(p, NULL, 10);
  }

  // 组装命令
  if (strcmp(target, "water") == 0){
    g_cmd.target = ACT_TARGET_WATER;
  }else if (strcmp(target, "light") == 0){
    g_cmd.target = ACT_TARGET_LIGHT;
  }else if (strcmp(target, "fan") == 0){
    g_cmd.target = ACT_TARGET_FAN;
  }else if (strcmp(target, "buzzer") == 0){
    g_cmd.target = ACT_TARGET_BUZZER;
  }else{
    return;
  }

  if (strcmp(action, "on") == 0){
    g_cmd.action = ACT_ACTION_ON;
  }else if (strcmp(action, "off") == 0){
    g_cmd.action = ACT_ACTION_OFF;
  }else if (strcmp(action, "pulse") == 0){
    g_cmd.action = ACT_ACTION_PULSE;
  }else{
    return;
  }

  g_cmd.time_s = time_s;
  g_cmd.valid = 1U;
}

/* USER CODE END Application */

