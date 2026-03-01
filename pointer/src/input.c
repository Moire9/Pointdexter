#include "../include/input.h"

#include <BOARD.h>

void input_init() {
	// Enable pins PC4, PC5, PC12, PD2, and PC13 as respective inputs for buttons 1, 2,
	// 3, 4, and the user button (button 0).
	GPIO_InitTypeDef GPIO_InitStruct = {
		.Pin = GPIO_PIN_4 | GPIO_PIN_5 | GPIO_PIN_12 | GPIO_PIN_13,
		.Mode = GPIO_MODE_INPUT,
		.Pull = GPIO_NOPULL,
		.Speed = GPIO_SPEED_FREQ_LOW,
		.Alternate = 0 // unused
	};
	HAL_GPIO_Init(GPIOC, &GPIO_InitStruct);

	GPIO_InitStruct.Pin = GPIO_PIN_2;
	HAL_GPIO_Init(GPIOD, &GPIO_InitStruct);

	// Enable switches 1 and 2 on GPIO A 6 and 7, respectively
	GPIO_InitStruct.Pin = GPIO_PIN_6 | GPIO_PIN_7;
	HAL_GPIO_Init(GPIOA, &GPIO_InitStruct);
}
