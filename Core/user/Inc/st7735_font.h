/* USER CODE BEGIN Header */
/**
  ******************************************************************************
  * @file    st7735_font.h
  * @brief   ST7735 字库定义（16x16 点阵）。
  ******************************************************************************
  */
/* USER CODE END Header */
#ifndef __ST7735_FONT_H
#define __ST7735_FONT_H

#include <stdint.h>

// 汉字点阵（16x16，每行 6 字节）
extern const uint8_t ST7735_CHAR_TEMPERATURE[16][6]; // 温度
extern const uint8_t ST7735_CHAR_HUMIDITY[16][6];    // 湿度
extern const uint8_t ST7735_CHAR_SOIL[16][6];        // 土壤
extern const uint8_t ST7735_CHAR_LIGHT[16][6];       // 光照

// 数字与小数点点阵（16x16，每行 2 字节）
extern const uint8_t ST7735_CHAR_DIGIT_0[16][2];
extern const uint8_t ST7735_CHAR_DIGIT_1[16][2];
extern const uint8_t ST7735_CHAR_DIGIT_2[16][2];
extern const uint8_t ST7735_CHAR_DIGIT_3[16][2];
extern const uint8_t ST7735_CHAR_DIGIT_4[16][2];
extern const uint8_t ST7735_CHAR_DIGIT_5[16][2];
extern const uint8_t ST7735_CHAR_DIGIT_6[16][2];
extern const uint8_t ST7735_CHAR_DIGIT_7[16][2];
extern const uint8_t ST7735_CHAR_DIGIT_8[16][2];
extern const uint8_t ST7735_CHAR_DIGIT_9[16][2];
extern const uint8_t ST7735_CHAR_DOT[16][2];

#endif /* __ST7735_FONT_H */
