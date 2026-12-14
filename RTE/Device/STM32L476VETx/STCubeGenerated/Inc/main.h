/* USER CODE BEGIN Header */
/**
  ******************************************************************************
  * @file           : main.h
  * @brief          : Header for main.c file.
  *                   This file contains the common defines of the application.
  ******************************************************************************
  * @attention
  *
  * <h2><center>&copy; Copyright (c) 2021 STMicroelectronics.
  * All rights reserved.</center></h2>
  *
  * This software component is licensed by ST under BSD 3-Clause license,
  * the "License"; You may not use this file except in compliance with the
  * License. You may obtain a copy of the License at:
  *                        opensource.org/licenses/BSD-3-Clause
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
#include "stm32l4xx_hal.h"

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

void HAL_TIM_MspPostInit(TIM_HandleTypeDef *htim);

/* Exported functions prototypes ---------------------------------------------*/
void Error_Handler(void);

/* USER CODE BEGIN EFP */

/* USER CODE END EFP */

/* Private defines -----------------------------------------------------------*/
#define IRTRACKING1_Pin GPIO_PIN_2
#define IRTRACKING1_GPIO_Port GPIOC
#define MOTOR_BIN1_Pin GPIO_PIN_4
#define MOTOR_BIN1_GPIO_Port GPIOA
#define BUZZER_Pin GPIO_PIN_2
#define BUZZER_GPIO_Port GPIOB
#define MOTOR_BIN2_Pin GPIO_PIN_10
#define MOTOR_BIN2_GPIO_Port GPIOB
#define MOTOR_AIN1_Pin GPIO_PIN_12
#define MOTOR_AIN1_GPIO_Port GPIOB
#define MOTOR_AIN2_Pin GPIO_PIN_13
#define MOTOR_AIN2_GPIO_Port GPIOB
#define PWMA_Pin GPIO_PIN_14
#define PWMA_GPIO_Port GPIOB
#define PWMB_Pin GPIO_PIN_15
#define PWMB_GPIO_Port GPIOB
#define KEY0_Pin GPIO_PIN_10
#define KEY0_GPIO_Port GPIOD
#define IRTRACKING2_Pin GPIO_PIN_12
#define IRTRACKING2_GPIO_Port GPIOD
#define IRTRACKING3_Pin GPIO_PIN_13
#define IRTRACKING3_GPIO_Port GPIOD
#define IRTRACKING4_Pin GPIO_PIN_14
#define IRTRACKING4_GPIO_Port GPIOD
#define IRTRACKING5_Pin GPIO_PIN_15
#define IRTRACKING5_GPIO_Port GPIOD
#define IRTRACKING7_Pin GPIO_PIN_6
#define IRTRACKING7_GPIO_Port GPIOC
#define IRTRACKING8_Pin GPIO_PIN_7
#define IRTRACKING8_GPIO_Port GPIOC
#define IRTRACKING6_Pin GPIO_PIN_8
#define IRTRACKING6_GPIO_Port GPIOA

/* USER CODE BEGIN Private defines */

/* USER CODE END Private defines */

#ifdef __cplusplus
}
#endif

#endif /* __MAIN_H */
