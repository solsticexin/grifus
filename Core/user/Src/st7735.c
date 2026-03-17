/* USER CODE BEGIN Header */
/**
  ******************************************************************************
  * @file    st7735.c
  * @brief   ST7735 显示屏驱动实现（128x160，黑底白字）。
  ******************************************************************************
  */
/* USER CODE END Header */
#include "st7735.h"
#include "st7735_font.h"
#include "main.h"
#include "spi.h"
#include <stdio.h>

// 屏幕尺寸定义
#define ST7735_WIDTH   (128U) // 屏幕宽度
#define ST7735_HEIGHT  (160U) // 屏幕高度

// ST7735 指令
#define ST7735_CMD_SWRESET  (0x01U) // 软件复位
#define ST7735_CMD_SLPOUT   (0x11U) // 退出睡眠
#define ST7735_CMD_COLMOD   (0x3AU) // 像素格式
#define ST7735_CMD_MADCTL   (0x36U) // 方向控制
#define ST7735_CMD_CASET    (0x2AU) // 列地址设置
#define ST7735_CMD_RASET    (0x2BU) // 行地址设置
#define ST7735_CMD_RAMWR    (0x2CU) // 写入显存
#define ST7735_CMD_DISPON   (0x29U) // 打开显示


// 片选拉低
static void ST7735_Select(void){
  // 流程：拉低 CS 选中设备
  HAL_GPIO_WritePin(ST7735_CS_PIN_GPIO_Port, ST7735_CS_PIN_Pin, GPIO_PIN_RESET);
}

// 片选拉高
static void ST7735_Unselect(void){
  // 流程：拉高 CS 释放设备
  HAL_GPIO_WritePin(ST7735_CS_PIN_GPIO_Port, ST7735_CS_PIN_Pin, GPIO_PIN_SET);
}

// 写命令
static void ST7735_WriteCommand(uint8_t cmd){
  // 流程：DC=0 -> CS 选中 -> SPI 发送 -> CS 释放
  HAL_GPIO_WritePin(ST7735_DC_PIN_GPIO_Port, ST7735_DC_PIN_Pin, GPIO_PIN_RESET);
  ST7735_Select();
  (void)HAL_SPI_Transmit(&hspi1, &cmd, 1U, HAL_MAX_DELAY);
  ST7735_Unselect();
}

// 写数据
static void ST7735_WriteData(const uint8_t *data, uint16_t len){
  // 流程：DC=1 -> CS 选中 -> SPI 发送 -> CS 释放
  HAL_GPIO_WritePin(ST7735_DC_PIN_GPIO_Port, ST7735_DC_PIN_Pin, GPIO_PIN_SET);
  ST7735_Select();
  (void)HAL_SPI_Transmit(&hspi1, (uint8_t *)data, len, HAL_MAX_DELAY);
  ST7735_Unselect();
}

// 复位显示屏
static void ST7735_Reset(void){
  // 流程：RST 拉低 -> 延时 -> 拉高 -> 延时
  HAL_GPIO_WritePin(ST7735_RST_PIN_GPIO_Port, ST7735_RST_PIN_Pin, GPIO_PIN_RESET);
  HAL_Delay(50);
  HAL_GPIO_WritePin(ST7735_RST_PIN_GPIO_Port, ST7735_RST_PIN_Pin, GPIO_PIN_SET);
  HAL_Delay(120);
}

// 设置绘制窗口
static void ST7735_SetAddressWindow(uint16_t x0, uint16_t y0, uint16_t x1, uint16_t y1){
  // 流程：设置列地址 -> 设置行地址 -> 切到写显存
  uint8_t data[4];
  // 设置列地址
  ST7735_WriteCommand(ST7735_CMD_CASET);
  data[0] = (uint8_t)(x0 >> 8);
  data[1] = (uint8_t)(x0 & 0xFF);
  data[2] = (uint8_t)(x1 >> 8);
  data[3] = (uint8_t)(x1 & 0xFF);
  ST7735_WriteData(data, 4U);
  // 设置行地址
  ST7735_WriteCommand(ST7735_CMD_RASET);
  data[0] = (uint8_t)(y0 >> 8);
  data[1] = (uint8_t)(y0 & 0xFF);
  data[2] = (uint8_t)(y1 >> 8);
  data[3] = (uint8_t)(y1 & 0xFF);
  ST7735_WriteData(data, 4U);
  // 写入显存
  ST7735_WriteCommand(ST7735_CMD_RAMWR);
}

// 绘制单个像素
static void ST7735_DrawPixel(uint16_t x, uint16_t y, uint16_t color){
  // 流程：边界检查 -> 设置窗口 -> 写入颜色
  uint8_t data[2];
  if (x >= ST7735_WIDTH || y >= ST7735_HEIGHT){
    return;
  }
  ST7735_SetAddressWindow(x, y, x, y);
  data[0] = (uint8_t)(color >> 8);
  data[1] = (uint8_t)(color & 0xFF);
  ST7735_WriteData(data, 2U);
}

// 绘制位图（按行字节）
static void ST7735_DrawBitmap(uint16_t x, uint16_t y,
                              const uint8_t *bitmap,
                              uint16_t width_bytes,
                              uint16_t height,
                              uint16_t color){
  // 流程：逐行逐位绘制白色像素
  uint16_t row = 0U;
  uint16_t col_byte = 0U;
  for (row = 0U; row < height; row++){
    for (col_byte = 0U; col_byte < width_bytes; col_byte++){
      uint8_t b = bitmap[row * width_bytes + col_byte];
      uint8_t bit = 0U;
      for (bit = 0U; bit < 8U; bit++){
        if (b & (0x80U >> bit)){
          ST7735_DrawPixel((uint16_t)(x + col_byte * 8U + bit), (uint16_t)(y + row), color);
        }
      }
    }
  }
}

// 获取数字点阵指针
static const uint8_t (*ST7735_GetDigitBitmap(char c))[2]{
  // 流程：根据字符返回对应点阵
  switch (c){
    case '0': return ST7735_CHAR_DIGIT_0;
    case '1': return ST7735_CHAR_DIGIT_1;
    case '2': return ST7735_CHAR_DIGIT_2;
    case '3': return ST7735_CHAR_DIGIT_3;
    case '4': return ST7735_CHAR_DIGIT_4;
    case '5': return ST7735_CHAR_DIGIT_5;
    case '6': return ST7735_CHAR_DIGIT_6;
    case '7': return ST7735_CHAR_DIGIT_7;
    case '8': return ST7735_CHAR_DIGIT_8;
    case '9': return ST7735_CHAR_DIGIT_9;
    case '.': return ST7735_CHAR_DOT;
    default:  return ST7735_CHAR_DOT;
  }
}

// 绘制数字字符（按实际点阵宽度紧凑绘制）
static uint8_t ST7735_DrawDigitTight(uint16_t x, uint16_t y, char c, uint16_t color){
  // 流程：扫描点阵边界 -> 紧凑绘制 -> 返回实际宽度
  const uint8_t (*bmp)[2] = ST7735_GetDigitBitmap(c); // 点阵指针
  uint8_t min_col = 16U; // 最左像素列
  uint8_t max_col = 0U;  // 最右像素列
  uint8_t row = 0U;
  uint8_t col = 0U;

  // 扫描得到左右边界
  for (row = 0U; row < 16U; row++){
    for (col = 0U; col < 16U; col++){
      uint8_t byte_idx = (col < 8U) ? 0U : 1U;
      uint8_t bit_idx = (uint8_t)(col % 8U);
      uint8_t mask = (uint8_t)(0x80U >> bit_idx);
      if (bmp[row][byte_idx] & mask){
        if (col < min_col){
          min_col = col;
        }
        if (col > max_col){
          max_col = col;
        }
      }
    }
  }

  if (min_col > max_col){
    return 0U;
  }

  // 紧凑绘制
  for (row = 0U; row < 16U; row++){
    for (col = min_col; col <= max_col; col++){
      uint8_t byte_idx = (col < 8U) ? 0U : 1U;
      uint8_t bit_idx = (uint8_t)(col % 8U);
      uint8_t mask = (uint8_t)(0x80U >> bit_idx);
      if (bmp[row][byte_idx] & mask){
        ST7735_DrawPixel((uint16_t)(x + (uint16_t)(col - min_col)), (uint16_t)(y + row), color);
      }
    }
  }

  return (uint8_t)(max_col - min_col + 1U);
}

// 绘制汉字（16x48）
static void ST7735_DrawChinese48(uint16_t x, uint16_t y, const uint8_t bmp[16][6], uint16_t color){
  // 流程：直接绘制位图
  ST7735_DrawBitmap(x, y, (const uint8_t *)bmp, 6U, 16U, color);
}

void ST7735_Init(void){
  // 流程：硬件复位 -> 初始化指令 -> 清屏
  ST7735_Reset();
  ST7735_WriteCommand(ST7735_CMD_SWRESET);
  HAL_Delay(120);
  ST7735_WriteCommand(ST7735_CMD_SLPOUT);
  HAL_Delay(120);
  // 16-bit 颜色
  ST7735_WriteCommand(ST7735_CMD_COLMOD);
  {
    uint8_t data = 0x05U;
    ST7735_WriteData(&data, 1U);
  }
  // 方向：横向 128 像素为宽
  ST7735_WriteCommand(ST7735_CMD_MADCTL);
  {
    uint8_t data = 0x00U;
    ST7735_WriteData(&data, 1U);
  }
  ST7735_WriteCommand(ST7735_CMD_DISPON);
  HAL_Delay(50);
  ST7735_FillScreen(ST7735_COLOR_BLACK);
}

void ST7735_FillScreen(uint16_t color){
  // 流程：设置全屏窗口 -> 连续写入颜色
  uint32_t i = 0U;
  uint8_t data[2];
  ST7735_SetAddressWindow(0U, 0U, ST7735_WIDTH - 1U, ST7735_HEIGHT - 1U);
  data[0] = (uint8_t)(color >> 8);
  data[1] = (uint8_t)(color & 0xFF);
  HAL_GPIO_WritePin(ST7735_DC_PIN_GPIO_Port, ST7735_DC_PIN_Pin, GPIO_PIN_SET);
  ST7735_Select();
  for (i = 0U; i < (uint32_t)ST7735_WIDTH * ST7735_HEIGHT; i++){
    (void)HAL_SPI_Transmit(&hspi1, data, 2U, HAL_MAX_DELAY);
  }
  ST7735_Unselect();
}

// 绘制整数数值（紧凑间距）
static void ST7735_DrawNumber(uint16_t x, uint16_t y, uint32_t value, uint16_t color){
  // 流程：数值转字符串 -> 逐字符绘制 -> 按实际宽度前进
  char buf[12];
  uint8_t i = 0U;
  uint16_t x_pos = x;
  uint8_t w = 0U;

  (void)snprintf(buf, sizeof(buf), "%lu", (unsigned long)value);
  while (buf[i] != '\0'){
    w = ST7735_DrawDigitTight(x_pos, y, buf[i], color);
    if (w == 0U){
      w = 8U;
    }
    x_pos = (uint16_t)(x_pos + w + 2U); // 紧凑间隔 2 像素
    i++;
  }
}

void ST7735_ShowSensorData(uint8_t t_int,
                           uint8_t h_int,
                           uint8_t soil_pct,
                           uint16_t lux){
  // 流程：清屏 -> 绘制中文标题 -> 绘制数字值（整数）
  uint16_t x_num = 56U; // 数值起始 X
  ST7735_FillScreen(ST7735_COLOR_BLACK);

  // 温度
  ST7735_DrawChinese48(0U, 0U, ST7735_CHAR_TEMPERATURE, ST7735_COLOR_WHITE);
  ST7735_DrawNumber(x_num, 0U, (uint32_t)t_int, ST7735_COLOR_WHITE);

  // 湿度
  ST7735_DrawChinese48(0U, 40U, ST7735_CHAR_HUMIDITY, ST7735_COLOR_WHITE);
  ST7735_DrawNumber(x_num, 40U, (uint32_t)h_int, ST7735_COLOR_WHITE);

  // 土壤
  ST7735_DrawChinese48(0U, 80U, ST7735_CHAR_SOIL, ST7735_COLOR_WHITE);
  ST7735_DrawNumber(x_num, 80U, (uint32_t)soil_pct, ST7735_COLOR_WHITE);

  // 光照
  ST7735_DrawChinese48(0U, 120U, ST7735_CHAR_LIGHT, ST7735_COLOR_WHITE);
  ST7735_DrawNumber(x_num, 120U, (uint32_t)lux, ST7735_COLOR_WHITE);
}
