/* USER CODE BEGIN Header */
/**
  ******************************************************************************
  * @file    bh1750.c
  * @brief   BH1750 光照传感器驱动实现（异步非阻塞）。
  ******************************************************************************
  */
/* USER CODE END Header */
#include "bh1750.h"
#include "i2c.h"

// 设备 I2C 地址（ADDR 接地）
#define BH1750_I2C_ADDR         (0x23U)
// HAL 使用 8bit 地址
#define BH1750_I2C_ADDR_8BIT    (BH1750_I2C_ADDR << 1)

// 传感器命令
#define BH1750_CMD_POWER_ON     (0x01U)
#define BH1750_CMD_RESET        (0x07U)
// 连续高分辨率模式
#define BH1750_CMD_CONT_HRES    (0x10U)

// 典型转换时间（ms）
#define BH1750_MEAS_TIME_MS     (180U)
// 驱动状态机枚举
typedef enum{
  BH1750_STATE_IDLE = 0U,       // 空闲
  BH1750_STATE_INIT_POWER,      // 上电命令
  BH1750_STATE_INIT_RESET,      // 复位命令
  BH1750_STATE_INIT_MODE,       // 模式设置命令
  BH1750_STATE_READY,           // 初始化完成
  BH1750_STATE_WAIT_MEAS,       // 等待测量完成
  BH1750_STATE_READ             // 正在读取
} BH1750_State;

// 驱动上下文（单实例，固定使用 I2C1）
static I2C_HandleTypeDef *g_bh1750_i2c = &hi2c1;
// 当前状态
static volatile BH1750_State g_bh1750_state = BH1750_STATE_IDLE;
// 任务触发测量标志
static volatile uint8_t g_bh1750_need_meas = 0U;
// 接收缓冲区（2 字节）
static volatile uint8_t g_bh1750_rx[2] = {0U, 0U};
// 最新光照值（lux）
static volatile uint16_t g_bh1750_lux = 0U;
// 新值就绪标志
static volatile uint8_t g_bh1750_lux_ready = 0U;
// 原始值就绪标志
static volatile uint8_t g_bh1750_raw_ready = 0U;
// 测量起始时间戳
static uint32_t g_bh1750_meas_tick = 0U;

// 异步发送命令（DMA 非阻塞）
static bool BH1750_TxCmdAsync(uint8_t cmd){
  // 流程：检查 I2C 空闲 -> 发送命令 -> 返回结果
  // I2C 忙则直接返回
  if ((HAL_I2C_GetState(g_bh1750_i2c) & HAL_I2C_STATE_BUSY) != 0U){
    return false;
  }
  if (HAL_I2C_Master_Transmit_DMA(g_bh1750_i2c, BH1750_I2C_ADDR_8BIT, &cmd, 1U) != HAL_OK){
    return false;
  }
  return true;
}

// 异步读取数据（DMA 非阻塞）
static bool BH1750_RxAsync(uint8_t *buf, uint16_t len){
  // 流程：检查 I2C 空闲 -> 启动 DMA 接收 -> 返回结果
  // I2C 忙则直接返回
  if ((HAL_I2C_GetState(g_bh1750_i2c) & HAL_I2C_STATE_BUSY) != 0U){
    return false;
  }
  if (HAL_I2C_Master_Receive_DMA(g_bh1750_i2c, BH1750_I2C_ADDR_8BIT, buf, len) != HAL_OK){
    return false;
  }
  return true;
}

void BH1750_AsyncInit(void){
  // 流程：进入初始化状态 -> 发送上电命令
  // 开始初始化流程
  g_bh1750_state = BH1750_STATE_INIT_POWER;
  (void)BH1750_TxCmdAsync(BH1750_CMD_POWER_ON);
}

void BH1750_AsyncRequestMeasure(void){
  // 流程：置位测量请求标志
  // 请求一次测量（由任务触发）
  g_bh1750_need_meas = 1U;
}

void BH1750_AsyncProcess(void){
  // 流程：处理初始化 -> 等待测量完成 -> 触发读取
  // 初始化流程若发送失败则重试（非阻塞）
  if (g_bh1750_state == BH1750_STATE_INIT_POWER){
    (void)BH1750_TxCmdAsync(BH1750_CMD_POWER_ON);
    return;
  }
  if (g_bh1750_state == BH1750_STATE_INIT_RESET){
    (void)BH1750_TxCmdAsync(BH1750_CMD_RESET);
    return;
  }
  if (g_bh1750_state == BH1750_STATE_INIT_MODE){
    (void)BH1750_TxCmdAsync(BH1750_CMD_CONT_HRES);
    return;
  }

  // 等待测量完成后启动读取
  if (g_bh1750_state == BH1750_STATE_WAIT_MEAS){
    if ((HAL_GetTick() - g_bh1750_meas_tick) >= BH1750_MEAS_TIME_MS){
      if (BH1750_RxAsync((uint8_t *)g_bh1750_rx, 2U)){
        g_bh1750_state = BH1750_STATE_READ;
      }
    }
    return;
  }

  // 若有原始数据则在任务上下文中计算 lux
  if (g_bh1750_raw_ready != 0U){
    uint16_t raw = 0U;       // 原始数据
    uint32_t lux_calc = 0U;  // 计算后的 lux
    g_bh1750_raw_ready = 0U;
    raw = (uint16_t)((g_bh1750_rx[0] << 8) | g_bh1750_rx[1]);
    // 默认换算系数：1 lx = raw / 1.2
    lux_calc = (raw * 10U) / 12U;
    if (lux_calc > 0xFFFFU){
      lux_calc = 0xFFFFU;
    }
    g_bh1750_lux = (uint16_t)lux_calc;
    g_bh1750_lux_ready = 1U;
  }

  // 触发新的测量命令
  if (g_bh1750_state == BH1750_STATE_READY && g_bh1750_need_meas != 0U){
    g_bh1750_need_meas = 0U;
    if (BH1750_TxCmdAsync(BH1750_CMD_CONT_HRES)){
      g_bh1750_meas_tick = HAL_GetTick();
      g_bh1750_state = BH1750_STATE_WAIT_MEAS;
    }
  }
}

bool BH1750_TryGetLux(uint16_t *lux){
  // 流程：检查指针与新值标志 -> 返回并清除标志
  if (lux == NULL){
    return false;
  }
  if (g_bh1750_lux_ready == 0U){
    return false;
  }
  g_bh1750_lux_ready = 0U;
  *lux = g_bh1750_lux;
  return true;
}

// I2C 发送完成回调（处理初始化流程）
void HAL_I2C_MasterTxCpltCallback(I2C_HandleTypeDef *hi2c){
  // 流程：根据当前初始化状态推进到下一步
  if (hi2c == NULL || hi2c != g_bh1750_i2c){
    return;
  }

  if (g_bh1750_state == BH1750_STATE_INIT_POWER){
    g_bh1750_state = BH1750_STATE_INIT_RESET;
    (void)BH1750_TxCmdAsync(BH1750_CMD_RESET);
    return;
  }
  if (g_bh1750_state == BH1750_STATE_INIT_RESET){
    g_bh1750_state = BH1750_STATE_INIT_MODE;
    (void)BH1750_TxCmdAsync(BH1750_CMD_CONT_HRES);
    return;
  }
  if (g_bh1750_state == BH1750_STATE_INIT_MODE){
    g_bh1750_state = BH1750_STATE_READY;
    return;
  }
}

// I2C 接收完成回调（更新光照值）
void HAL_I2C_MasterRxCpltCallback(I2C_HandleTypeDef *hi2c){
  // 流程：仅做句柄判断与标志更新（不做运算）
  if (hi2c == NULL || hi2c != g_bh1750_i2c){
    return;
  }
  // 标记原始数据已准备好
  g_bh1750_raw_ready = 1U;
  g_bh1750_state = BH1750_STATE_READY;
}

// I2C 错误回调（释放状态以便下次重试）
void HAL_I2C_ErrorCallback(I2C_HandleTypeDef *hi2c){
  // 流程：出现错误后回到 READY 以便下次测量
  if (hi2c == NULL || hi2c != g_bh1750_i2c){
    return;
  }
  g_bh1750_state = BH1750_STATE_READY;
}
