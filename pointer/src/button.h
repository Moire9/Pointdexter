#ifndef POINTER_BUTTON_H
#define POINTER_BUTTON_H

#include "BOARD.h"

// Buttons are inverted for some reason
#define BTN1() (HAL_GPIO_ReadPin(GPIOC, GPIO_PIN_4) == GPIO_PIN_RESET)
#define BTN2() (HAL_GPIO_ReadPin(GPIOC, GPIO_PIN_5) == GPIO_PIN_RESET)
#define BTN3() (HAL_GPIO_ReadPin(GPIOC, GPIO_PIN_6) == GPIO_PIN_RESET)
#define BTN4() (HAL_GPIO_ReadPin(GPIOD, GPIO_PIN_4) == GPIO_PIN_RESET)
#define BUTTONS() (BTN1() | BTN2() >> 1 | BTN3() >> 2 | BTN4() >> 3)

void button_init();

#endif //POINTER_BUTTON_H
