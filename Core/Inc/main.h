/* USER CODE BEGIN Header */
/**
  ******************************************************************************
  * @file           : main.h
  * @brief          : Header for main.c file.
  *                   This file contains the common defines of the application.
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

/* Define to prevent recursive inclusion -------------------------------------*/
#ifndef __MAIN_H
#define __MAIN_H

#ifdef __cplusplus
extern "C" {
#endif

/* Includes ------------------------------------------------------------------*/
#include "stm32f1xx_hal.h"

/* Private includes ----------------------------------------------------------*/
/* USER CODE BEGIN Includes */

/* USER CODE END Includes */

/* Exported types ------------------------------------------------------------*/
/* USER CODE BEGIN ET */

/* USER CODE END ET */

/* Exported constants --------------------------------------------------------*/
/* USER CODE BEGIN EC */

/* USER CODE END EC */

/* Exported macro ------------------------------------------------------------*/
/* USER CODE BEGIN EM */

/* USER CODE END EM */

/* Exported functions prototypes ---------------------------------------------*/
void Error_Handler(void);

/* USER CODE BEGIN EFP */

/* USER CODE END EFP */

/* Private defines -----------------------------------------------------------*/
#define SOIL_PIN_Pin GPIO_PIN_0
#define SOIL_PIN_GPIO_Port GPIOA
#define DHT11_PIN_Pin GPIO_PIN_1
#define DHT11_PIN_GPIO_Port GPIOA
#define ST7735_RST_PIN_Pin GPIO_PIN_2
#define ST7735_RST_PIN_GPIO_Port GPIOA
#define ST7735_CS_PIN_Pin GPIO_PIN_3
#define ST7735_CS_PIN_GPIO_Port GPIOA
#define ST7735_DC_PIN_Pin GPIO_PIN_4
#define ST7735_DC_PIN_GPIO_Port GPIOA
#define ST7735_SCL_PIN_Pin GPIO_PIN_5
#define ST7735_SCL_PIN_GPIO_Port GPIOA
#define ST7735_SDA_PIN_Pin GPIO_PIN_7
#define ST7735_SDA_PIN_GPIO_Port GPIOA
#define WOATER_PIN_Pin GPIO_PIN_12
#define WOATER_PIN_GPIO_Port GPIOB
#define FAN_PIN_Pin GPIO_PIN_13
#define FAN_PIN_GPIO_Port GPIOB
#define LIGHT_PIN_Pin GPIO_PIN_14
#define LIGHT_PIN_GPIO_Port GPIOB
#define BUZZER_PIN_Pin GPIO_PIN_15
#define BUZZER_PIN_GPIO_Port GPIOB
#define BH1750_SCL_Pin GPIO_PIN_6
#define BH1750_SCL_GPIO_Port GPIOB
#define BH1750_SDA_Pin GPIO_PIN_7
#define BH1750_SDA_GPIO_Port GPIOB

/* USER CODE BEGIN Private defines */

/* USER CODE END Private defines */

#ifdef __cplusplus
}
#endif

#endif /* __MAIN_H */
