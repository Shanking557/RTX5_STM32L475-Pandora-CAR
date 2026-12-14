#ifndef __LED_H
#define __LED_H

#include <stdint.h>
#include "stm32l4xx_hal.h"

#define LED_A   0
#define LED_B   1
#define LED_C   2
#define LED_D 	3

void LED_Initialize (void);
void LED_On (int num); 
void LED_Off (int num); 
void LED_Toggle (int num);
int LED_GetCount (void); 

#define Key0Press (HAL_GPIO_ReadPin(GPIOD,GPIO_PIN_10)==0)
#define Key1Press (HAL_GPIO_ReadPin(GPIOD,GPIO_PIN_9)==0)
#define Key2Press (HAL_GPIO_ReadPin(GPIOD,GPIO_PIN_8)==0)

#endif  /* __LED_H */
